// Stress test (autotest {"stress": seconds}): every core the app may use runs a NEON
// multiply-add loop, and the GPU draws a full-screen shader heavy enough that it is never idle.
// For thermal and power checks only; not reachable from the menus.
#include "stress.h"
#include <switch.h>
#include <arm_neon.h>
#include <atomic>
#include <EGL/egl.h>
#include <GLES3/gl3.h>

namespace stress {

static std::atomic<bool> stop{false};
static Thread threads[8];
static int threadCount = 0;
static Result lastThreadRc = 0;
static volatile float sink;
static std::atomic<u64> runTicks[8];  // each thread's own run time (kernel ticks), for its share of its core

static void burn(void* arg) {
  const int slot = (int)(uintptr_t)arg;
  float32x4_t a[8], b = vdupq_n_f32(0.99991f), c = vdupq_n_f32(0.00007f);
  for (int i = 0; i < 8; i++) a[i] = vdupq_n_f32(1.0f + i * 0.001f);
  while (!stop.load(std::memory_order_relaxed)) {
    for (int n = 0; n < 200000; n++)  // 8 independent chains keep the FMA units full
      for (int i = 0; i < 8; i++) a[i] = vfmaq_f32(c, a[i], b);
    float32x4_t s = a[0];
    for (int i = 1; i < 8; i++) s = vaddq_f32(s, a[i]);
    sink = vgetq_lane_f32(s, 0);
    u64 t = 0; if (R_SUCCEEDED(svcGetInfo(&t, InfoType_ThreadTickCount, CUR_THREAD_HANDLE, (u64)-1))) runTicks[slot] = t;
  }
}

static GLuint prog = 0;
static GLint itersLoc = -1, timeLoc = -1;
static const char* VS = "#version 300 es\n"
  "out vec2 uv;\n"
  "void main() { vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2)); uv = p; gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0); }\n";
static const char* FS = "#version 300 es\n"
  "precision highp float;\n"
  "uniform int iters; uniform float t;\n"
  "in vec2 uv; out vec4 o;\n"
  "void main() {\n"  // mostly multiply-adds in 4 independent chains (the ALUs' heaviest work), one sin a round
  "  float k = 0.9999 - t * 1e-9, m = 0.0001 + t * 1e-9;\n"
  "  vec4 a = vec4(uv, t, 1.0), b = a.yzwx, c = a.zwxy, d = a.wxyz;\n"
  "  for (int i = 0; i < iters; i++) {\n"
  "    for (int j = 0; j < 8; j++) { a = a * k + b * m; b = b * k + c * m; c = c * k + d * m; d = d * k + a * m; }\n"
  "    a = sin(a);\n"
  "  }\n"
  "  o = vec4(fract(abs(a.xyz + b.xyz + c.xyz + d.xyz)) * 0.25, 1.0);\n"
  "}\n";

static GLuint compile(GLenum type, const char* src, std::string& err) {
  GLuint s = glCreateShader(type);
  glShaderSource(s, 1, &src, nullptr);
  glCompileShader(s);
  GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) { char log[512] = {}; glGetShaderInfoLog(s, sizeof log, nullptr, log); err += log; }
  return s;
}

bool start(std::string& err) {
  stop = false;
  std::string e;
  prog = glCreateProgram();
  GLuint vs = compile(GL_VERTEX_SHADER, VS, e), fs = compile(GL_FRAGMENT_SHADER, FS, e);
  glAttachShader(prog, vs); glAttachShader(prog, fs);
  glLinkProgram(prog);
  glDeleteShader(vs); glDeleteShader(fs);
  GLint ok = 0; glGetProgramiv(prog, GL_LINK_STATUS, &ok);
  if (!ok || !e.empty()) { err = "shader: " + e; glDeleteProgram(prog); prog = 0; return false; }
  itersLoc = glGetUniformLocation(prog, "iters"); timeLoc = glGetUniformLocation(prog, "t");
  return true;
}

bool startCpu() {
  stop = false;
  u64 mask = 0; svcGetInfo(&mask, InfoType_CoreMask, CUR_PROCESS_HANDLE, 0);
  threadCount = 0;
  for (int core = 0; core < 8; core++) {
    if (!(mask & (1ull << core))) continue;
    // low priority: the main thread (input, drawing) still runs when it needs its core
    // (0x3B: the lowest an application may normally ask for; 0x3F was refused)
    runTicks[threadCount] = 0;
    Result rc = threadCreate(&threads[threadCount], burn, (void*)(uintptr_t)threadCount, nullptr, 0x10000, 0x3B, core);
    if (R_SUCCEEDED(rc)) {
      rc = threadStart(&threads[threadCount]);
      if (R_SUCCEEDED(rc)) threadCount++;
      else threadClose(&threads[threadCount]);
    }
    if (R_FAILED(rc)) lastThreadRc = rc;
  }
  return threadCount > 0;
}

void draw(int iters, float t) {
  if (!prog) return;
  glUseProgram(prog);
  glUniform1i(itersLoc, iters);
  glUniform1f(timeLoc, t);
  glDisable(GL_BLEND);
  glDrawArrays(GL_TRIANGLES, 0, 3);  // (attributes unused: the UI's vertex array stays bound)
  glEnable(GL_BLEND);
}

int cpuThreads() { return threadCount; }
// The threads' average share of their cores since the last call, in per cent.
double cpuShare() {
  static u64 lastTick = 0, lastRun[8] = {};
  const u64 now = armGetSystemTick();
  double sum = 0;
  for (int i = 0; i < threadCount; i++) { const u64 r = runTicks[i]; if (lastTick) sum += double(r - lastRun[i]); lastRun[i] = r; }
  const double span = lastTick ? double(now - lastTick) : 0;
  lastTick = now;
  return span > 0 && threadCount ? 100.0 * sum / (span * threadCount) : -1;
}
unsigned threadError() { return lastThreadRc; }

void finish() {
  stop = true;
  for (int i = 0; i < threadCount; i++) { threadWaitForExit(&threads[i]); threadClose(&threads[i]); }
  threadCount = 0;
  if (prog) { glDeleteProgram(prog); prog = 0; }
}

}  // namespace stress
