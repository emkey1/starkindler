// Colours and small helpers shared by everything that draws interface.
#pragma once
#include <cstdarg>
#include <cstdio>
#include <string>
#include "math.h"

static const vec4 INK(0.94f, 0.93f, 0.89f, 1), DIM(0.63f, 0.66f, 0.71f, 1), AMB(1.0f, 0.74f, 0.36f, 1), CYA(0.52f, 0.90f, 1.0f, 1), RED(1.0f, 0.42f, 0.36f, 1), GRN(0.60f, 0.95f, 0.62f, 1), PAN(0.045f, 0.055f, 0.085f, 0.90f), PUR(0.72f, 0.50f, 0.95f, 1), ROSE(1.0f, 0.62f, 0.80f, 1); // ROSE marks the Deep Ruins
static inline vec4 al(vec4 c, float a) { c.w *= a; return c; }
static inline std::string fmt(const char* f, ...) { char b[320]; va_list v; va_start(v, f); vsnprintf(b, sizeof b, f, v); va_end(v); return b; }
static inline std::string clock(float s) { int t = std::max(0, (int)ceilf(s)); return fmt("%d:%02d", t / 60, t % 60); }
static inline uint8_t u8(float v) { return (uint8_t)(sat(v) * 255); }
