// Compares a graphics card renderer with the processor renderer on a real picture and times both. gpu_test in.raw w h [cuda|opencl|metal] [control]
#include "test_device.h"
#include "oe_cl.h"
#include "oe_gpu_plan.h"
#ifdef _WIN32
#include "oe_gpu.h"
#endif
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
static float half2f(unsigned short v) { int e = v >> 10 & 31, m = v & 1023; float f = e == 31 ? INFINITY : e ? ldexpf(1.0f + m / 1024.0f, e - 15) : ldexpf((float)m, -24); return v & 32768 ? -f : f; }
static unsigned short f2half(float f) { if (f <= 0) return 0; int e; float m = frexpf(f, &e); int h = (e + 14) << 10; return (unsigned short)(e + 14 <= 0 ? lrintf(ldexpf(f, 24)) : h + lrintf((m * 2 - 1) * 1024)); }
int main(int c, char** v) {
  if (c < 4) return 2; int w = atoi(v[2]), h = atoi(v[3]);
  const std::string want = c > 4 ? v[4] : "cuda"; Dev dev; if (!dev.open(want == "metal" ? DEV_METAL : want == "opencl" ? DEV_OPENCL : DEV_CUDA)) { printf("no %s device\n", want.c_str()); return 4; } printf("device: %s\n", dev.name);
#ifdef _WIN32
  OeGpuContext current(dev.kind == DEV_CUDA ? dev.context : nullptr); OeGpu* cg = nullptr;
#endif
  OeCl* pg = nullptr;
  auto now = [] { return std::chrono::steady_clock::now(); }; auto ms = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
  auto t0 = now(); std::string why;
#ifdef _WIN32
  if (dev.kind == DEV_CUDA) cg = oeGpuCreate(); else
#endif
  pg = oeClCreate(dev.context, dev.device, why);
#ifdef _WIN32
  const bool loaded = cg || pg;
  auto render = [&](void* s, long long ss, void* d, long long ds, int w, int h, bool half, const OeParams& p, void* t) { typedef unsigned long long D; return cg ? oeGpuRender(cg, (D)s, ss, (D)d, ds, w, h, half, p, (D)t) && oeGpuWait(nullptr) : oeClRender(pg, dev.queue, s, (int)ss, d, (int)ds, w, h, half, p, t); };
#else
  const bool loaded = pg != nullptr;
  auto render = [&](void* s, long long ss, void* d, long long ds, int w, int h, bool half, const OeParams& p, void* t) { return oeClRender(pg, dev.queue, s, (int)ss, d, (int)ds, w, h, half, p, t); };
#endif
  if (!loaded) { printf("kernels failed to load: %s\n", why.c_str()); return 5; } printf("kernels loaded in %.0f ms\n", ms(t0, now()));
  std::vector<float> a((size_t)w * h * 4); FILE* f = fopen(v[1], "rb"); if (!f || fread(a.data(), 4, a.size(), f) != a.size()) return 6; fclose(f);
  int bad = 0;
  auto run = [&](const char* name, const std::vector<float>& in, int W, int H, OeParams p, bool half, bool flip, int cpuReps, int reps, int sabotage = 0) {
    const int bpp = half ? 8 : 16; const long long pitch = (long long)W * bpp + 256; const size_t n = (size_t)pitch * H; std::vector<char> hs(n, 0x5a), hd(n, 0x5a); std::vector<float> ref(in.size()), cin = in;
    for (int y = 0; y < H; y++) for (int x = 0; x < W * 4; x++) { size_t i = (size_t)y * W * 4 + x; char* r = &hs[(size_t)pitch * y]; if (half) { auto q = f2half(in[i]); ((unsigned short*)r)[x] = q; cin[i] = half2f(q); } else ((float*)r)[x] = in[i]; }
    size_t sb = oeGpuScratchBytes(W, H, p); void *s = dev.alloc(n), *d = dev.alloc(n), *t = sb ? dev.alloc(sb) : nullptr; if (!s || !d || (sb && !t)) { printf("%s: out of GPU memory\n", name); bad++; return; }
    dev.up(s, hs.data(), n); dev.up(d, hd.data(), n); char *s0 = (char*)s, *d0 = (char*)d; long long st = pitch; if (flip) { s0 += pitch * (H - 1); d0 += pitch * (H - 1); st = -pitch; p.bottomUp = true; }
    bool ok = render(s0, st, d0, st, W, H, half, p, t); auto q = now(); for (int i = 0; i < reps; i++) ok &= render(s0, st, d0, st, W, H, half, p, t); double gm = reps ? ms(q, now()) / reps : 0;
    dev.down(hd.data(), d, n); q = now(); const char* cs = (const char*)cin.data(); char* cd = (char*)ref.data(); long long cp = W * 16LL; if (flip) { cs += cp * (H - 1); cd += cp * (H - 1); cp = -cp; }
    OeParams pc = p; if (sabotage == 1) pc.ev += 0.01f; if (sabotage == 2) pc.frame++; if (sabotage == 3) pc.halation += 0.02f;
    for (int i = 0; i < cpuReps; i++) oeRender(cs, cp, cd, cp, W, H, pc); double cm = ms(q, now()) / cpuReps;
    double mx = 0, sum = 0, var = 0; size_t over = 0, guard = 0, alpha = 0, nan = 0;
    for (int y = 0; y < H; y++) { const char* r = &hd[(size_t)pitch * y]; for (int x = W * bpp; x < pitch; x++) guard += r[x] != 0x5a;
      for (int x = 0; x < W * 4; x++) { float o = half ? half2f(((unsigned short*)r)[x]) : ((float*)r)[x], z = ref[(size_t)y * W * 4 + x]; if (!std::isfinite(o)) nan++; if (x % 4 == 3) { alpha += o != z; continue; } double k = fabs(o - z) * 255; mx = mx > k ? mx : k; sum += k; var += o - z; over += k > 1; } }
    double N = (double)W * H * 3; bool fail = !ok || guard || alpha || nan || sum / N > (p.grain > 0 ? 0.6 : 0.05) || fabs(var / N) > 0.0005 || over / N > (p.grain > 0 ? 0.20 : 0.001);  // rounding can pick another random value for a few grain specks; gpu_host_test checks grain strength
    bad += fail;
    printf("%-34s mean %.4f max %6.3f  >1 level %.4f%%  bias %.4f%s", name, sum / N, mx, 100 * over / N, 255 * var / N, fail ? "  FAIL" : "  ok"); if (reps) printf("   GPU %.2f ms, processor %.0f ms, extra memory %.0f MB", gm, cm, sb / 1e6);
    if (fail) printf(" (ok %d guard %zu alpha %zu nan %zu)", ok, guard, alpha, nan); printf("\n"); dev.free(s); dev.free(d); dev.free(t); };
  if (c > 5) {
    OeParams p, nog; nog.grain = 0; run("control: same", a, w, h, p, false, false, 1, 0, 0); run("control: exposure +0.01", a, w, h, nog, false, false, 1, 0, 1); run("control: grain next frame", a, w, h, p, false, false, 1, 0, 2); run("control: halation +0.02", a, w, h, nog, false, false, 1, 0, 3);
    for (int k : {0, 1, 41, 42, 43, 137, 500, 996}) { p.frame = k; char q[32]; sprintf(q, "frame %d", k); run(q, a, w, h, p, false, false, 1, 0); } p.frame = 0;
    return 0; }
  char nm[64]; OeParams clean; clean.halation = 0; clean.grain = 0;
  for (int l = 0; l < oeLookCount(); l++) { OeParams p = clean; p.look = l; sprintf(nm, "look %d", l); run(nm, a, w, h, p, false, false, 1, 0); }
  for (int i = 1; i <= 20; i++) { OeParams p = clean; p.input = i; sprintf(nm, "input %d", i); run(nm, a, w, h, p, false, false, 1, 0); }
  for (int i = 1; i <= 4; i++) { OeParams p = clean; p.output = i; sprintf(nm, "output %d", i); run(nm, a, w, h, p, false, false, 1, 0); }
  { OeParams p = clean; p.halation = 1; p.bloom = 1; run("halation + bloom full", a, w, h, p, false, false, 1, 0); p.gateMm = 5.8f; run("same, Super 8", a, w, h, p, false, false, 1, 0); }
  { OeParams p = clean; p.grain = 1; p.frame = 137; run("grain full, 35mm", a, w, h, p, false, false, 1, 0); p.gateMm = 5.8f; run("grain full, Super 8", a, w, h, p, false, false, 1, 0); }
  { OeParams p; p.ev = -1; p.contrast = 1.3f; p.depth = 1.6f; p.punch = 1; p.warmth = .5f; p.tint = -.4f; p.fade = .5f; p.strength = .6f; run("every slider moved", a, w, h, p, false, false, 1, 0); }
  { OeParams p; run("defaults, 16-bit float", a, w, h, p, true, false, 1, 0); if (dev.kind == DEV_CUDA) run("defaults, upside-down rows", a, w, h, p, false, true, 1, 0); }
  { auto z = a; for (size_t i = 0; i < 4000; i++) z[i * 97] = i % 3 ? NAN : i % 2 ? INFINITY : -5.0f; for (size_t i = 3; i < z.size(); i += 4) z[i] = 1; OeParams p; run("broken pixels", z, w, h, p, false, false, 1, 0); }
  { OeParams p; run("1x1", std::vector<float>(4, .5f), 1, 1, p, false, false, 1, 0); std::vector<float> t(17 * 3 * 4, .4f); run("17x3", t, 17, 3, p, false, false, 1, 0); }
  OeParams p; const bool cuda = dev.kind == DEV_CUDA; run("SPEED 1080p defaults", a, w, h, p, false, false, 3, cuda ? 200 : 50);
  std::vector<float> b((size_t)w * h * 16); for (int y = 0; y < 2 * h; y++) for (int x = 0; x < 2 * w; x++) memcpy(&b[((size_t)y * 2 * w + x) * 4], &a[((size_t)(y / 2) * w + x / 2) * 4], 16);
  run("SPEED 4K defaults", b, 2 * w, 2 * h, p, false, false, 2, cuda ? 100 : 25); p.bloom = .5f; run("SPEED 4K with bloom too", b, 2 * w, 2 * h, p, false, false, 2, cuda ? 100 : 25);
#ifdef _WIN32
  oeGpuDestroy(cg);
#endif
  oeClDestroy(pg); printf(bad ? "%d FAILED\n" : "all passed\n", bad); return bad != 0;
}
