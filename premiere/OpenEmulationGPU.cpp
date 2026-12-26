// Premiere's graphics card entry point. Premiere pairs it with the normal effect through the PiPL match name.
// Whenever anything here is not as expected, CreateInstance declines and Premiere uses the processor version.
#include "PrSDKTypes.h"
#include "PrSDKGPUDeviceSuite.h"
#include "PrSDKGPUFilter.h"
#include "PrSDKPPixSuite.h"
#include "PrSDKVideoSegmentSuite.h"
#include "oe_controls.h"
#include "oe_gpu.h"
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <new>

// A short technical log for troubleshooting: %TEMP%\OpenEmulation.log, at most 60 lines per Premiere session.
static void note(const char* fmt, ...) {
  static std::atomic<int> lines{0}; static std::mutex m; const int n = lines++; if (n >= 60) return;
  const char* t = getenv("TEMP"); if (!t) return; char path[600]; snprintf(path, sizeof path, "%s\\OpenEmulation.log", t);
  std::lock_guard<std::mutex> l(m); FILE* f = fopen(path, n ? "a" : "w"); if (!f) return;
  va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a); fputc('\n', f); fclose(f);
}

struct Suites { const PrSDKGPUDeviceSuite* gpu = nullptr; const PrSDKPPixSuite* pix = nullptr; const PrSDKVideoSegmentSuite* seg = nullptr; int gpuVersion = 0; };
// Oldest version first, so Premiere releases before the SDK's own still work. Later versions only add functions at the end.
template <class T> static int acquire(SPBasicSuite* sp, const char* name, int from, int to, const T*& out) {
  for (int v = from; v <= to; v++) { const void* s = nullptr; if (sp->AcquireSuite(name, v, &s) == 0 && s) { out = (const T*)s; return v; } }
  return 0;
}
struct Lease {  // gives suites back when an instance goes away
  SPBasicSuite* sp = nullptr; Suites s; int pixV = 0, segV = 0;
  bool open(piSuitesPtr p) {
    if (!p || !p->utilFuncs || !p->utilFuncs->getSPBasicSuite || !(sp = p->utilFuncs->getSPBasicSuite())) return false;
    s.gpuVersion = acquire(sp, kPrSDKGPUDeviceSuite, 2, 2, s.gpu); if (!s.gpuVersion) s.gpuVersion = acquire(sp, kPrSDKGPUDeviceSuite, 1, 1, s.gpu);  // 2 knows about DirectX
    pixV = acquire(sp, kPrSDKPPixSuite, 1, kPrSDKPPixSuiteVersion, s.pix); segV = acquire(sp, kPrSDKVideoSegmentSuite, 4, kPrSDKVideoSegmentSuiteVersion, s.seg);
    return s.gpu && s.pix && s.seg;
  }
  ~Lease() { if (!sp) return; if (s.gpu) sp->ReleaseSuite(kPrSDKGPUDeviceSuite, s.gpuVersion); if (s.pix) sp->ReleaseSuite(kPrSDKPPixSuite, pixV); if (s.seg) sp->ReleaseSuite(kPrSDKVideoSegmentSuite, segV); }
};

// Kernels are loaded once per CUDA context and kept until Premiere quits, when the driver frees them with the context.
static OeGpu* kernelsFor(void* context) {
  static std::mutex m; static std::map<void*, OeGpu*> all; std::lock_guard<std::mutex> l(m);
  auto i = all.find(context); if (i != all.end()) return i->second;
  OeGpu* g = oeGpuCreate(); if (g) all[context] = g; return g;
}

struct Instance {
  Lease lease; PrGPUDeviceInfo device = {}; csSDK_uint32 deviceIndex = 0; csSDK_int32 node = 0; OeGpu* gpu = nullptr; bool groupsCounted = true;

  bool readControls(PrTime time, double (&v)[P_COUNT]) const {
    int at = 0;
    for (int i = 1; i < P_COUNT; i++) {
      v[i] = 0;
      if (oeIsGroup(i)) { at += groupsCounted; continue; }
      PrParam p = {}; if (lease.s.seg->GetParam(node, at++, time, &p) != 0) return false;
      if (oeIsMenu(i)) { if (p.mType != kPrParamType_Int32) return false; v[i] = p.mInt32; }  // Premiere counts menus from 0 here, but from 1 in PF_Cmd_RENDER
      else if (p.mType == kPrParamType_Float64) v[i] = p.mFloat64;
      else if (p.mType == kPrParamType_Float32) v[i] = p.mFloat32;
      else return false;
    }
    return true;
  }

  bool start(const PrGPUFilterInstance* in) {
    if (!lease.open(in->piSuites)) { note("declined: suites missing"); return false; }
    deviceIndex = in->inDeviceIndex; node = in->inNodeID;
    if (lease.s.gpu->GetDeviceInfo(lease.s.gpuVersion, deviceIndex, &device) != 0) { note("declined: no device info"); return false; }
    if (device.outDeviceFramework != PrGPUDeviceFramework_CUDA) { note("declined: renderer %d is not CUDA", (int)device.outDeviceFramework); return false; }
    csSDK_int32 n = 0; if (lease.s.seg->GetParamCount(node, &n) != 0) { note("declined: no control count"); return false; }
    // How groups are counted is not documented, so work it out from the total.
    if (n == P_COUNT - 1) groupsCounted = true; else if (n == P_COUNT - 1 - 4) groupsCounted = false; else { note("declined: %d controls", (int)n); return false; }
    double v[P_COUNT]; if (!readControls(0, v)) { note("declined: controls not as expected (%d, groups %d)", (int)n, groupsCounted); return false; }
    OeGpuContext c(device.outContextHandle); gpu = c.ok ? kernelsFor(device.outContextHandle) : nullptr;
    if (!gpu) { note("declined: kernels did not load"); return false; }
    note("ready: node %d, %d controls, input %g output %g look %g strength %g halation %g grain %g", (int)node, (int)n, v[P_INPUT], v[P_OUTPUT], v[P_LOOK], v[P_STRENGTH], v[P_HALATION], v[P_GRAIN]);
    return true;
  }

  prSuiteError render(const PrGPUFilterRenderParams* r, const PPixHand* in, csSDK_size_t count, PPixHand* out) const {
    if (count < 1 || !in || !in[0] || !out) return suiteError_InvalidParms;
    const Suites& s = lease.s; PrPixelFormat format = PrPixelFormat_Invalid; prRect b = {};
    if (s.pix->GetPixelFormat(in[0], &format) != 0 || s.pix->GetBounds(in[0], &b) != 0) return suiteError_Fail;
    const bool half = format == PrPixelFormat_GPU_BGRA_4444_16f; if (!half && format != PrPixelFormat_GPU_BGRA_4444_32f) { note("render: unknown pixel format"); return suiteError_Fail; }
    const int w = b.right - b.left, h = b.bottom - b.top; if (w < 1 || h < 1) return suiteError_NoError;
    if (!*out) {  // normally Premiere already points outFrame at a frame to work on
      if (s.gpu->CreateGPUPPix(deviceIndex, format, w, h, r->inRenderPARNum, r->inRenderPARDen, r->inRenderFieldType, out) != 0 || !*out) return suiteError_Fail;
    }
    void *src = nullptr, *dst = nullptr; csSDK_int32 ss = 0, ds = 0; prRect ob = {}; PrPixelFormat of = PrPixelFormat_Invalid;
    if (s.gpu->GetGPUPPixData(in[0], &src) != 0 || s.gpu->GetGPUPPixData(*out, &dst) != 0 || s.pix->GetRowBytes(in[0], &ss) != 0 || s.pix->GetRowBytes(*out, &ds) != 0
        || s.pix->GetBounds(*out, &ob) != 0 || s.pix->GetPixelFormat(*out, &of) != 0 || !src || !dst || of != format || ob.right - ob.left != w || ob.bottom - ob.top != h) { note("render: frames do not match"); return suiteError_Fail; }
    double v[P_COUNT]; if (!readControls(r->inClipTime, v)) { note("render: controls not readable"); return suiteError_Fail; }
    const OeParams p = oeFromControls(v, (int)(r->inRenderTicksPerFrame > 0 ? r->inClipTime / r->inRenderTicksPerFrame % 1000000 : 0));
    OeGpuContext c(device.outContextHandle); if (!c.ok) return suiteError_Fail;
    void* scratch = nullptr; const size_t bytes = oeGpuScratchBytes(w, h, p);
    if (bytes && (s.gpu->AllocateDeviceMemory(deviceIndex, bytes, &scratch) != 0 || !scratch)) { note("render: out of graphics memory"); return suiteError_Fail; }
    bool ok = oeGpuRender(gpu, (unsigned long long)src, ss, (unsigned long long)dst, ds, w, h, half, p, (unsigned long long)scratch, device.outCommandQueueHandle);
    ok = oeGpuWait(device.outCommandQueueHandle) && ok;  // scratch memory must not be freed while the card still uses it
    if (scratch) s.gpu->FreeDeviceMemory(deviceIndex, scratch);
    static std::atomic<int> shown{0}; if (!ok || shown++ < 5) note("render: %dx%d %s, frame %d, %s", w, h, half ? "16f" : "32f", p.frame, ok ? "ok" : "FAILED");
    return ok ? suiteError_NoError : suiteError_Fail;
  }
};

static prSuiteError createInstance(PrGPUFilterInstance* io) {
  try { Instance* i = new (std::nothrow) Instance; if (!i) return suiteError_Fail;
    if (!i->start(io)) { delete i; return suiteError_Fail; }
    io->ioPrivatePluginData = i; io->outIsRealtime = kPrTrue; return suiteError_NoError; } catch (...) { return suiteError_Fail; }
}
static prSuiteError disposeInstance(PrGPUFilterInstance* io) { delete (Instance*)io->ioPrivatePluginData; io->ioPrivatePluginData = nullptr; return suiteError_NoError; }
static prSuiteError frameDependencies(PrGPUFilterInstance*, const PrGPUFilterRenderParams*, csSDK_int32*, PrGPUFilterFrameDependency*) { return suiteError_NotImplemented; }  // only needs the current frame
static prSuiteError precompute(PrGPUFilterInstance*, const PrGPUFilterRenderParams*, csSDK_int32, PPixHand) { return suiteError_NotImplemented; }
static prSuiteError render(PrGPUFilterInstance* i, const PrGPUFilterRenderParams* r, const PPixHand* in, csSDK_size_t n, PPixHand* out) {
  try { return i->ioPrivatePluginData ? ((Instance*)i->ioPrivatePluginData)->render(r, in, n, out) : suiteError_Fail; } catch (...) { return suiteError_Fail; }
}

extern "C" __declspec(dllexport) prSuiteError xGPUFilterEntry(csSDK_uint32, csSDK_int32* ioIndex, prBool startup, piSuitesPtr, PrGPUFilter* filter, PrGPUFilterInfo* info) {
  if (!startup) return suiteError_NoError;
  if (*ioIndex != 0) return suiteError_InvalidParms;
  if (getenv("OPENEMULATION_NO_GPU")) { note("switched off by OPENEMULATION_NO_GPU"); return suiteError_Fail; }
  info->outInterfaceVersion = PrSDKGPUFilterInterfaceVersion; info->outMatchName = PrSDKString();  // empty: use the PiPL match name
  filter->CreateInstance = createInstance; filter->DisposeInstance = disposeInstance; filter->GetFrameDependencies = frameDependencies; filter->Precompute = precompute; filter->Render = render;
  note("OpenEmulation 0.5 graphics card support registered"); return suiteError_NoError;
}
