#define NOMINMAX
#include <windows.h>
#include "oe_gpu.h"
#include "oe_gpu_params.h"
#include "oe_gpu_ptx.generated.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>

typedef unsigned long long DevPtr;
struct Driver {
  int (*load)(void**, const void*); int (*unload)(void*); int (*func)(void**, void*, const char*);
  int (*launch)(void*, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, void*, void**, void**);
  int (*push)(void*); int (*pop)(void**); int (*wait)(void*);
  bool ok = false;
  Driver() {
    HMODULE m = LoadLibraryExA("nvcuda.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); if (!m) return;
    load = (decltype(load))GetProcAddress(m, "cuModuleLoadData"); unload = (decltype(unload))GetProcAddress(m, "cuModuleUnload");
    func = (decltype(func))GetProcAddress(m, "cuModuleGetFunction"); launch = (decltype(launch))GetProcAddress(m, "cuLaunchKernel");
    push = (decltype(push))GetProcAddress(m, "cuCtxPushCurrent_v2"); pop = (decltype(pop))GetProcAddress(m, "cuCtxPopCurrent_v2"); wait = (decltype(wait))GetProcAddress(m, "cuStreamSynchronize");
    ok = load && unload && func && launch && push && pop && wait;
  }
};
static const Driver& driver() { static Driver d; return d; }
OeGpuContext::OeGpuContext(void* c) : ok(c && driver().ok && driver().push(c) == 0) {}
OeGpuContext::~OeGpuContext() { void* c; if (ok) driver().pop(&c); }
bool oeGpuWait(void* stream) { return driver().ok && driver().wait(stream) == 0; }
struct OeGpu { void *module, *shrink, *blur, *film; };

OeGpu* oeGpuCreate() {
  const Driver& d = driver(); if (!d.ok) return nullptr;
  OeGpu* g = new (std::nothrow) OeGpu{}; if (!g) return nullptr;
  if (d.load(&g->module, OE_GPU_PTX)) { delete g; return nullptr; }
  if (d.func(&g->shrink, g->module, "oeShrink") || d.func(&g->blur, g->module, "oeBlur") || d.func(&g->film, g->module, "oeFilm")) { oeGpuDestroy(g); return nullptr; }
  return g;
}
void oeGpuDestroy(OeGpu* g) { if (g) { driver().unload(g->module); delete g; } }

// Same reduction and kernel width as blurred() in oe_core.cpp
struct GlowPlan { int d, w, h, r; float sigma; size_t bytes() const { return (size_t)w * h * 16; } };
static GlowPlan plan(int w, int h, float sigma) {
  GlowPlan g; g.d = std::max(1, std::min(8, (int)std::floor(sigma / 2))); g.w = (w + g.d - 1) / g.d; g.h = (h + g.d - 1) / g.d;
  g.sigma = std::max(sigma / g.d, 0.4f); g.r = std::min((int)std::ceil(g.sigma * 3), (int)OE_MAX_RADIUS); return g;
}
static float micronsPerPixel(int w, const OeParams& p) { return p.gateMm * 1000.0f / w; }
static GlowPlan halPlan(int w, int h, const OeParams& p) { return plan(w, h, 130.0f / micronsPerPixel(w, p)); }
static GlowPlan bloomPlan(int w, int h, const OeParams& p) { return plan(w, h, 0.014f * w); }

size_t oeGpuScratchBytes(int w, int h, const OeParams& p) {  // each glow keeps its result; one shared buffer for the pass in between
  if (w < 1 || h < 1) return 0;
  size_t a = p.halation > 0 ? halPlan(w, h, p).bytes() : 0, b = p.bloom > 0 ? bloomPlan(w, h, p).bytes() : 0;
  return a + b + std::max(a, b);
}

static bool launch(void* stream, void* fn, int w, int h, void** args) { return driver().launch(fn, (w + 15) / 16, (h + 15) / 16, 1, 16, 16, 1, 0, stream, args, nullptr) == 0; }
static bool glow(void* st, OeGpu* g, OeGpuFrame& f, OeGpuSettings& s, const GlowPlan& pl, DevPtr out, DevPtr temp, OeGpuGlow& result) {
  result = {out, pl.w, pl.h}; int d = pl.d;
  void* a[] = {&f, &s, &result, &d}; if (!launch(st, g->shrink, pl.w, pl.h, a)) return false;
  OeGpuBlur b{}; b.w = pl.w; b.h = pl.h; b.radius = pl.r; float sum = 0;
  for (int i = 0; i <= pl.r; i++) { b.weight[i] = expf(-0.5f * i * i / (pl.sigma * pl.sigma)); sum += i ? 2 * b.weight[i] : b.weight[i]; }
  for (int i = 0; i <= pl.r; i++) b.weight[i] /= sum;
  void* ba[] = {&b};
  b.in = out; b.out = temp; b.horizontal = 1; if (!launch(st, g->blur, pl.w, pl.h, ba)) return false;
  b.in = temp; b.out = out; b.horizontal = 0; return launch(st, g->blur, pl.w, pl.h, ba);
}

bool oeGpuRender(OeGpu* g, DevPtr src, long long ss, DevPtr dst, long long ds, int w, int h, bool half, const OeParams& p, DevPtr scratch, void* stream) {
  if (!g || w < 1 || h < 1 || (!scratch && oeGpuScratchBytes(w, h, p))) return false;
  OeGpuFrame f{src, dst, ss, ds, w, h, half};
  OeGpuSettings s{}; const float um = micronsPerPixel(w, p);
  s.input = p.input; s.output = p.output; s.bottomUp = p.bottomUp; s.ev = p.ev; s.range = p.range; s.contrast = p.contrast; s.depth = p.depth; s.punch = p.punch;
  s.warmth = p.warmth; s.tint = p.tint; s.fade = p.fade; s.halation = p.halation; s.bloom = p.bloom; s.grain = p.grain; s.strength = p.strength;
  s.um = um; s.cell = std::max(9.0f / um, 1.0f); s.seed = (float)(((p.frame % 997) + 997) % 997);
  oeLookValues(p.look, s.look, 24);
  OeGpuGlow hal{}, blm{}; DevPtr at = scratch;
  const size_t a = p.halation > 0 ? halPlan(w, h, p).bytes() : 0, b = p.bloom > 0 ? bloomPlan(w, h, p).bytes() : 0; const DevPtr temp = at + a + b;
  if (a && !glow(stream, g, f, s, halPlan(w, h, p), at, temp, hal)) return false;
  if (b && !glow(stream, g, f, s, bloomPlan(w, h, p), at + a, temp, blm)) return false;
  void* args[] = {&f, &s, &hal, &blm};
  return launch(stream, g->film, w, h, args);
}
