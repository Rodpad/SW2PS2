// Stress test for thermal and power checks (autotest {"stress": seconds}); see stress.cpp.
#pragma once
#include <string>

namespace stress {
bool start(std::string& err);    // the GPU shader (ready to draw)
bool startCpu();                 // CPU threads on every core of the app
void draw(int iters, float t);   // one full-screen pass of the GPU shader (iters: its cost)
int cpuThreads();
unsigned threadError();          // the last thread that failed to start: its result code
double cpuShare();               // the threads' average share of their cores since the last call (%)
void finish();
}
