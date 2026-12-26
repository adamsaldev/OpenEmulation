// How each glow is reduced and blurred. Same reduction and kernel width as blurred() in oe_core.cpp, shared by every graphics card renderer.
#pragma once
#include "oe_core.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
enum { OE_MAX_BLUR = 255 };  // same as OE_MAX_RADIUS in oe_gpu_params.h
struct GlowPlan { int d, w, h, r; float sigma; size_t bytes() const { return (size_t)w * h * 16; } };
inline GlowPlan plan(int w, int h, float sigma) {
  GlowPlan g; g.d = std::max(1, std::min(8, (int)std::floor(sigma / 2))); g.w = (w + g.d - 1) / g.d; g.h = (h + g.d - 1) / g.d;
  g.sigma = std::max(sigma / g.d, 0.4f); g.r = std::min((int)std::ceil(g.sigma * 3), (int)OE_MAX_BLUR); return g;
}
inline float micronsPerPixel(int w, const OeParams& p) { return p.gateMm * 1000.0f / w; }
inline GlowPlan halPlan(int w, int h, const OeParams& p) { return plan(w, h, 130.0f / micronsPerPixel(w, p)); }
inline GlowPlan bloomPlan(int w, int h, const OeParams& p) { return plan(w, h, 0.014f * w); }
inline size_t oeGpuScratchBytes(int w, int h, const OeParams& p) {  // device memory a render needs: each glow keeps its result, one shared buffer for the pass in between
  if (w < 1 || h < 1) return 0;
  size_t a = p.halation > 0 ? halPlan(w, h, p).bytes() : 0, b = p.bloom > 0 ? bloomPlan(w, h, p).bytes() : 0;
  return a + b + std::max(a, b);
}
// Fills the settings every renderer needs. S is OeGpuSettings or OeJob.
template <class S> void fillSettings(S& s, int w, const OeParams& p) {
  const float um = micronsPerPixel(w, p);
  s.input = p.input; s.output = p.output; s.bottomUp = p.bottomUp; s.ev = p.ev; s.range = p.range; s.contrast = p.contrast; s.depth = p.depth; s.punch = p.punch;
  s.warmth = p.warmth; s.tint = p.tint; s.fade = p.fade; s.halation = p.halation; s.bloom = p.bloom; s.grain = p.grain; s.strength = p.strength;
  s.um = um; s.cell = std::max(9.0f / um, 1.0f); s.seed = (float)(((p.frame % 997) + 997) % 997);
  oeLookValues(p.look, s.look, 24);
}
