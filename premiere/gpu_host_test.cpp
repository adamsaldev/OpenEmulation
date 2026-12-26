// Stands in for Premiere's GPU side: loads the finished .aex, feeds it frames on the graphics card and compares with the processor renderer.
// gpu_host_test plugin.aex in.raw w h
#include <windows.h>
#include "PrSDKTypes.h"
#include "PrSDKGPUDeviceSuite.h"
#include "PrSDKGPUFilter.h"
#include "PrSDKPPixSuite.h"
#include "PrSDKVideoSegmentSuite.h"
#include "oe_controls.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef unsigned long long D;
struct Pix { D data; int w, h, stride; PrPixelFormat f; };
static HMODULE cu = LoadLibraryA("nvcuda.dll");
#define FN(n, sym, ...) static int (*n)(__VA_ARGS__) = (int (*)(__VA_ARGS__))GetProcAddress(cu, sym)
FN(cuInit_, "cuInit", unsigned); FN(ctxNew, "cuCtxCreate_v2", void**, unsigned, int); FN(ctxPop, "cuCtxPopCurrent_v2", void**); FN(ctxPush, "cuCtxPushCurrent_v2", void*); FN(ctxGet, "cuCtxGetCurrent", void**);
FN(mAlloc, "cuMemAlloc_v2", D*, size_t); FN(mFree, "cuMemFree_v2", D); FN(up, "cuMemcpyHtoD_v2", D, const void*, size_t); FN(down, "cuMemcpyDtoH_v2", void*, D, size_t); FN(strNew, "cuStreamCreate", void**, unsigned);
static void *ctx, *stream; static PrGPUDeviceFramework framework = PrGPUDeviceFramework_CUDA; static int live = 0, held = 0, maxSeg = 9, maxGpu = 2, paramCount = P_COUNT - 1; static bool noMemory = false, wrongTypes = false, f32 = false; static double val[P_COUNT];
static prSuiteError devInfo(csSDK_uint32, csSDK_uint32, PrGPUDeviceInfo* o) { *o = {}; o->outDeviceFramework = framework; o->outContextHandle = ctx; o->outCommandQueueHandle = stream; o->outMeetsMinimumRequirementsForAcceleration = kPrTrue; return 0; }
static prSuiteError dAlloc(csSDK_uint32, size_t n, void** o) { if (noMemory) return suiteError_Fail; D d; if (mAlloc(&d, n)) return suiteError_Fail; *o = (void*)d; live++; return 0; }
static prSuiteError dFree(csSDK_uint32, void* p) { live--; return mFree((D)p); }
static prSuiteError data(PPixHand h, void** o) { *o = (void*)((Pix*)h)->data; return 0; }
static prSuiteError bounds(PPixHand h, prRect* r) { *r = {}; r->right = (decltype(r->right))((Pix*)h)->w; r->bottom = (decltype(r->bottom))((Pix*)h)->h; return 0; }
static prSuiteError rowBytes(PPixHand h, csSDK_int32* o) { *o = ((Pix*)h)->stride; return 0; }
static prSuiteError fmt(PPixHand h, PrPixelFormat* o) { *o = ((Pix*)h)->f; return 0; }
static prSuiteError nParams(csSDK_int32, csSDK_int32* o) { *o = paramCount; return 0; }
static prSuiteError param(csSDK_int32, csSDK_int32 i, PrTime, PrParam* o) {
  if (i < 0 || i >= paramCount) return suiteError_Fail; int k = 0; if (paramCount == P_COUNT - 1) k = i + 1; else for (int n = -1; n < i;) if (!oeIsGroup(++k)) n++;
  *o = {}; if (oeIsGroup(k)) { o->mType = kPrParamType_Bool; return 0; }
  if (oeIsMenu(k)) { o->mType = wrongTypes ? kPrParamType_Bool : kPrParamType_Int32; o->mInt32 = (int)val[k]; } else if (f32) { o->mType = kPrParamType_Float32; o->mFloat32 = (float)val[k]; } else { o->mType = kPrParamType_Float64; o->mFloat64 = val[k]; } return 0; }
static PrSDKGPUDeviceSuite dev; static PrSDKPPixSuite pix; static PrSDKVideoSegmentSuite seg;
static SPErr acquire(const char* n, int v, const void** o) { *o = nullptr; if (!strcmp(n, kPrSDKGPUDeviceSuite) && v <= maxGpu) *o = &dev; if (!strcmp(n, kPrSDKPPixSuite) && v == 1) *o = &pix; if (!strcmp(n, kPrSDKVideoSegmentSuite) && v <= maxSeg) *o = &seg; if (!*o) return 1; held++; return 0; }
static SPErr release(const char*, int) { held--; return 0; }
static SPBasicSuite sp; static SPBasicSuite* getSP() { return &sp; }
static float half2f(unsigned short v) { int e = v >> 10 & 31, m = v & 1023; float f = e ? ldexpf(1.0f + m / 1024.0f, e - 15) : ldexpf((float)m, -24); return v & 32768 ? -f : f; }
static unsigned short f2half(float f) { if (f <= 0) return 0; int e; float m = frexpf(f, &e); return (unsigned short)(e + 14 <= 0 ? lrintf(ldexpf(f, 24)) : ((e + 14) << 10) + lrintf((m * 2 - 1) * 1024)); }
int main(int c, char** v) {
  if (c < 5) return 2; int w = atoi(v[3]), h = atoi(v[4]), bad = 0; auto check = [&](const char* n, bool ok) { printf("%-86s %s\n", n, ok ? "ok" : "FAIL"); bad += !ok; };
  if (cuInit_(0) || ctxNew(&ctx, 0, 0) || strNew(&stream, 0)) return 3;
  std::vector<float> a((size_t)w * h * 4); FILE* f = fopen(v[2], "rb"); if (!f || fread(a.data(), 4, a.size(), f) != a.size()) return 4; fclose(f);
  HMODULE m = LoadLibraryA(v[1]); auto entry = m ? (PrGPUFilterEntry)GetProcAddress(m, PrGPUFilterEntryPointName) : nullptr; if (!entry) return 5;
  dev.GetDeviceInfo = devInfo; dev.AllocateDeviceMemory = dAlloc; dev.FreeDeviceMemory = dFree; dev.GetGPUPPixData = data; pix.GetBounds = bounds; pix.GetRowBytes = rowBytes; pix.GetPixelFormat = fmt; seg.GetParamCount = nParams; seg.GetParam = param; sp.AcquireSuite = acquire; sp.ReleaseSuite = release;
  PlugUtilFuncs util = {}; util.getSPBasicSuite = (plugGetSPBasicSuiteFunc)getSP; piSuites ps = {}; ps.utilFuncs = &util; PrGPUFilter flt = {}; PrGPUFilterInfo info = {}; csSDK_int32 idx = 0;
  check("registers with Premiere", entry(PrSDKGPUFilterInterfaceVersion, &idx, kPrTrue, &ps, &flt, &info) == 0 && flt.CreateInstance && flt.Render && info.outInterfaceVersion == PrSDKGPUFilterInterfaceVersion);
  auto defaults = [&] { double d[P_COUNT] = {0, 0, 0, 1, 100, 0, 0, 100, 100, 70, 0, 0, 0, 100, 0, 0, 2, 20, 0, 35, 0}; memcpy(val, d, sizeof d); }; defaults();
  void* junk; ctxPop(&junk);  // Premiere may call us with no context current
  auto one = [&](const char* name, bool half, bool inPlace, double limit, int frame = 42) {
    PrGPUFilterInstance in = {}; in.piSuites = &ps; if (flt.CreateInstance(&in)) { check(name, false); return; }
    ctxPush(ctx); const int bpp = half ? 8 : 16, st = w * bpp + 128; const size_t n = (size_t)st * h; std::vector<char> hs(n); std::vector<float> cin = a, ref(a.size());
    for (int y = 0; y < h; y++) for (int x = 0; x < w * 4; x++) { size_t i = (size_t)y * w * 4 + x; if (half) { auto q = f2half(a[i]); ((unsigned short*)&hs[(size_t)st * y])[x] = q; cin[i] = half2f(q); } else ((float*)&hs[(size_t)st * y])[x] = a[i]; }
    D s, d; mAlloc(&s, n); mAlloc(&d, n); up(s, hs.data(), n); up(d, hs.data(), n); ctxPop(&junk);
    PrPixelFormat pf = half ? PrPixelFormat_GPU_BGRA_4444_16f : PrPixelFormat_GPU_BGRA_4444_32f; Pix A{s, w, h, st, pf}, B{d, w, h, st, pf}; PPixHand ih = (PPixHand)&A, oh = inPlace ? ih : (PPixHand)&B;
    PrGPUFilterRenderParams r = {}; r.inRenderTicksPerFrame = 10594584000LL; r.inClipTime = r.inRenderTicksPerFrame * frame; r.inRenderWidth = w; r.inRenderHeight = h;
    int e = flt.Render(&in, &r, &ih, 1, &oh); void* cur = (void*)1; ctxGet(&cur); ctxPush(ctx); down(hs.data(), inPlace ? s : d, n); mFree(s); mFree(d); ctxPop(&junk);
    oeRender(cin.data(), w * 16, ref.data(), w * 16, w, h, oeFromControls(val, frame)); double mx = 0; std::vector<float> out(a.size());
    for (int y = 0; y < h; y++) for (int x = 0; x < w * 4; x++) { float o = half ? half2f(((unsigned short*)&hs[(size_t)st * y])[x]) : ((float*)&hs[(size_t)st * y])[x]; double k = fabs(o - ref[(size_t)y * w * 4 + x]) * 255; if (!(k <= mx)) mx = k; out[(size_t)y * w * 4 + x] = o; }
    flt.DisposeInstance(&in); char t[200]; bool good = !e && cur == nullptr && !in.ioPrivatePluginData;
    if (val[P_GRAIN] > 0) {  // grain is random: the last digit of a rounding can pick another value for a speck, so compare its strength and brightness instead
      OeParams q = oeFromControls(val, frame); q.grain = 0; std::vector<float> clean(a.size()); oeRender(cin.data(), w * 16, clean.data(), w * 16, w, h, q); double g = 0, r2 = 0, shift = 0; size_t differ = 0;
      for (size_t i = 0; i < a.size(); i++) if (i % 4 != 3) { double x = out[i] - clean[i], y = ref[i] - clean[i]; g += x * x; r2 += y * y; shift += x - y; differ += fabs(x - y) * 255 > .5; }
      const double n3 = a.size() * .75, ratio = sqrt(g / r2); shift = shift / n3 * 255; sprintf(t, "%s: grain strength x%.4f, shift %.4f, specks %.1f%%", name, ratio, shift, 100 * differ / n3); good &= fabs(ratio - 1) < .005 && fabs(shift) < .01 && differ / n3 < .20;  // a wrong frame number changes about 70%
    } else { sprintf(t, "%s: max %.4f of 255", name, mx); good &= mx < limit; }
    check(t, good); };
  val[P_GRAIN] = 0;  // colour first, held to a strict limit
  one("defaults, 32-bit, in place", false, true, .02); one("defaults, 32-bit, separate output", false, false, .02); one("defaults, 16-bit, in place", true, true, .2);
  paramCount = P_COUNT - 1 - 4; one("groups not counted", false, true, .02); f32 = true; one("sliders as 32-bit numbers", false, true, .02); f32 = false; paramCount = P_COUNT - 1;
  { double z[P_COUNT] = {0, 2, 1, 5, 80, 0, .5, 120, 130, 40, 30, -20, 25, 110, 0, 0, 0, 60, 40, 0, 0}; memcpy(val, z, sizeof z); one("every control moved", false, true, .05); defaults(); val[P_GRAIN] = 0; }
  for (int l = 0; l < oeLookCount(); l++) { val[P_LOOK] = l; val[P_GRAIN] = 0; char t[32]; sprintf(t, "look %d", l); one(t, false, true, .02); } defaults();
  for (int k : {0, 1, 42, 996}) { char t[32]; sprintf(t, "grain, frame %d", k); one(t, false, true, 0, k); } one("grain, 16-bit", true, true, 0); val[P_FORMAT] = 0; val[P_GRAIN] = 150; one("grain, Super 8 at maximum", false, true, 0); defaults();
  val[P_GRAIN] = 0; const int ids[] = {0, 9, 10, 8, 6, 0, 0}, outs[] = {0, 1, 2, 3, 4, 0, 0}, at[] = {0, 1, 2, 3, 4, 5, 20};  // the last two are leftovers from 0.4 projects
  for (int i = 0; i < 7; i++) { val[P_INPUT] = at[i]; OeParams o = oeFromControls(val, 0); char t[64]; sprintf(t, "input menu %d means engine input %d, output %d", at[i], ids[i], outs[i]); check(t, o.input == ids[i] && o.output == outs[i]); sprintf(t, "input menu %d", at[i]); one(t, false, true, .02); } defaults();
  maxSeg = 4; maxGpu = 1; one("older Premiere interfaces", false, true, .02); maxSeg = 9; maxGpu = 2;
  auto declines = [&](const char* n) { PrGPUFilterInstance in = {}; in.piSuites = &ps; check(n, flt.CreateInstance(&in) != 0 && !in.ioPrivatePluginData); };
  framework = PrGPUDeviceFramework_OpenCL; declines("falls back: OpenCL renderer"); framework = PrGPUDeviceFramework_DirectX; declines("falls back: DirectX renderer"); framework = PrGPUDeviceFramework_CUDA;
  paramCount = 7; declines("falls back: unexpected number of controls"); paramCount = P_COUNT - 1; wrongTypes = true; declines("falls back: unexpected control types"); wrongTypes = false; maxSeg = 0; declines("falls back: missing interface"); maxSeg = 9;
  { PrGPUFilterInstance in = {}; in.piSuites = &ps; flt.CreateInstance(&in); ctxPush(ctx); D s; mAlloc(&s, (size_t)w * h * 16); ctxPop(&junk); Pix A{s, w, h, w * 16, PrPixelFormat_GPU_BGRA_4444_32f}; PPixHand ih = (PPixHand)&A, oh = ih; PrGPUFilterRenderParams r = {}; noMemory = true; check("graphics memory full: reports an error, no crash", flt.Render(&in, &r, &ih, 1, &oh) != 0); noMemory = false; flt.DisposeInstance(&in); }
  check("nothing left allocated or held", live == 0 && held == 0); entry(PrSDKGPUFilterInterfaceVersion, &idx, kPrFalse, &ps, &flt, &info);
  printf(bad ? "%d FAILED\n" : "all passed\n", bad); return bad != 0;
}
