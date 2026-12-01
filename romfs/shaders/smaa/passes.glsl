// SMAA's three passes for the picture (Picture -> Anti-aliasing -> SMAA), after SMAA.hlsl.
// The app puts in front: the GLSL version and precision, SMAA_GLSL_3, SMAA_PRESET_HIGH, the render-target
// metrics (uniform rtMetrics: 1/width, 1/height, width, height of the frame), SMAA_INCLUDE_VS / _PS,
// SMAA_STAGE_VS or nothing (fragment), and SMAA_PASS: 1 edge detection, 2 blending weights,
// 3 neighbourhood blending. Every texture here is the frame's size, top row first, as the picture's.
#ifdef SMAA_STAGE_VS
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
uniform vec2 screen;
out vec2 vTex;
#if SMAA_PASS == 2
out vec2 vPix;
#endif
out vec4 vOff0;
#if SMAA_PASS != 3
out vec4 vOff1, vOff2;
#endif
void main() {
  vTex = uv;
  gl_Position = vec4(pos / screen * 2.0 - 1.0, 0.0, 1.0);  // row 0 of the target = texture row 0
#if SMAA_PASS == 1
  vec4 o[3]; SMAAEdgeDetectionVS(uv, o); vOff0 = o[0]; vOff1 = o[1]; vOff2 = o[2];
#elif SMAA_PASS == 2
  vec4 o[3]; SMAABlendingWeightCalculationVS(uv, vPix, o); vOff0 = o[0]; vOff1 = o[1]; vOff2 = o[2];
#else
  SMAANeighborhoodBlendingVS(uv, vOff0);
#endif
}
#else
in vec2 vTex;
#if SMAA_PASS == 2
in vec2 vPix;
#endif
in vec4 vOff0;
#if SMAA_PASS != 3
in vec4 vOff1, vOff2;
#endif
uniform sampler2D tex0, tex1, tex2;
out vec4 fragColor;
void main() {
#if SMAA_PASS == 1
  vec4 o[3]; o[0] = vOff0; o[1] = vOff1; o[2] = vOff2;
  fragColor = vec4(SMAALumaEdgeDetectionPS(vTex, o, tex0), 0.0, 0.0);  // tex0: the frame
#elif SMAA_PASS == 2
  vec4 o[3]; o[0] = vOff0; o[1] = vOff1; o[2] = vOff2;
  fragColor = SMAABlendingWeightCalculationPS(vTex, vPix, o, tex0, tex1, tex2, vec4(0.0));  // edges, area, search
#else
  fragColor = SMAANeighborhoodBlendingPS(vTex, vOff0, tex0, tex1);  // the frame, blending weights
#endif
}
#endif
