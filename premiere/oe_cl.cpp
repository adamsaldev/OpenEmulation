#include "oe_cl.h"
#include "oe_gpu_plan.h"
#include "oe_gpu_job.h"
#include "oe_gpu_source.generated.h"
#include <cstring>
#include <mutex>
#include <new>

static const char* const KERNELS[] = {"oeShrink", "oeBlur", "oeFilm"};
enum { SHRINK, BLUR, FILM };

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#define OE_CL __stdcall
struct ClDriver {  // OpenCL.dll comes with the graphics driver
  void* (OE_CL* program)(void*, unsigned, const char**, const size_t*, int*); int (OE_CL* build)(void*, unsigned, void* const*, const char*, void*, void*);
  int (OE_CL* buildInfo)(void*, void*, unsigned, size_t, void*, size_t*); void* (OE_CL* kernel)(void*, const char*, int*); int (OE_CL* arg)(void*, unsigned, size_t, const void*);
  int (OE_CL* run)(void*, void*, unsigned, const size_t*, const size_t*, const size_t*, unsigned, const void*, void*); int (OE_CL* finish)(void*);
  int (OE_CL* freeKernel)(void*); int (OE_CL* freeProgram)(void*); bool ok = false;
  ClDriver() {
    HMODULE m = LoadLibraryExA("OpenCL.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); if (!m) return;
#define OE_GET(f, name) f = (decltype(f))GetProcAddress(m, name)
    OE_GET(program, "clCreateProgramWithSource"); OE_GET(build, "clBuildProgram"); OE_GET(buildInfo, "clGetProgramBuildInfo"); OE_GET(kernel, "clCreateKernel"); OE_GET(arg, "clSetKernelArg");
    OE_GET(run, "clEnqueueNDRangeKernel"); OE_GET(finish, "clFinish"); OE_GET(freeKernel, "clReleaseKernel"); OE_GET(freeProgram, "clReleaseProgram");
    ok = program && build && buildInfo && kernel && arg && run && finish && freeKernel && freeProgram;
  }
};
static const ClDriver& cl() { static ClDriver d; return d; }
struct OeCl { void* program = nullptr; void* k[3] = {}; std::mutex m; };

OeCl* oeClCreate(void* context, void* device, std::string& error) {
  if (!cl().ok || !context || !device) { error = "no OpenCL driver"; return nullptr; }
  OeCl* g = new (std::nothrow) OeCl; if (!g) return nullptr;
  const char* text = (const char*)OE_GPU_SOURCE; const size_t n = sizeof OE_GPU_SOURCE - 1; int e = 0;
  g->program = cl().program(context, 1, &text, &n, &e);
  if (g->program && cl().build(g->program, 1, &device, "-cl-mad-enable", nullptr, nullptr) != 0) {
    char log[600] = {}; size_t got = 0; std::string all; if (cl().buildInfo(g->program, device, 0x1183, 0, nullptr, &got) == 0 && got) { all.resize(got); cl().buildInfo(g->program, device, 0x1183, got, &all[0], nullptr); }
    strncpy(log, all.c_str(), sizeof log - 1); error = log; oeClDestroy(g); return nullptr;
  }
  for (int i = 0; i < 3; i++) if (!g->program || !(g->k[i] = cl().kernel(g->program, KERNELS[i], &e))) { error = "OpenCL kernels missing"; oeClDestroy(g); return nullptr; }
  return g;
}
void oeClDestroy(OeCl* g) { if (!g) return; for (void* k : g->k) if (k) cl().freeKernel(k); if (g->program) cl().freeProgram(g->program); delete g; }

struct Pass {  // queues kernels in order, then waits
  OeCl* g; void* queue; void* mem[3]; std::unique_lock<std::mutex> lock;
  Pass(OeCl* g, void* queue, void* src, void* dst, void* scratch) : g(g), queue(queue), mem{src, dst, scratch}, lock(g->m) {}  // a kernel's arguments are shared, so one frame at a time
  bool run(int k, int w, int h, const OeJob& j) {
    for (unsigned i = 0; i < 3; i++) if (cl().arg(g->k[k], i, sizeof(void*), &mem[i])) return false;
    const size_t size[2] = {(size_t)w, (size_t)h};
    return cl().arg(g->k[k], 3, sizeof j, &j) == 0 && cl().run(queue, g->k[k], 2, nullptr, size, nullptr, 0, nullptr, nullptr) == 0;
  }
  bool finish() { return cl().finish(queue) == 0; }
};

#else  // macOS. Metal is reached through the Objective-C runtime, so this stays plain C++ and links against no frameworks.
#include <dlfcn.h>
typedef void* Id;
struct ObjC {
  void* send; Id (*cls)(const char*); void* (*sel)(const char*); void* (*push)(); void (*pop)(void*); bool ok;
  ObjC() {
    void* m = dlopen("/usr/lib/libobjc.A.dylib", RTLD_LAZY);
    send = m ? dlsym(m, "objc_msgSend") : nullptr; cls = m ? (decltype(cls))dlsym(m, "objc_getClass") : nullptr; sel = m ? (decltype(sel))dlsym(m, "sel_registerName") : nullptr;
    push = m ? (decltype(push))dlsym(m, "objc_autoreleasePoolPush") : nullptr; pop = m ? (decltype(pop))dlsym(m, "objc_autoreleasePoolPop") : nullptr;
    ok = send && cls && sel && push && pop;
  }
};
static const ObjC& oc() { static ObjC o; return o; }
template <class R = Id, class... A> static R msg(Id to, const char* name, A... a) { return ((R(*)(Id, void*, A...))oc().send)(to, oc().sel(name), a...); }
struct Pool { void* p = oc().push(); ~Pool() { oc().pop(p); } };
static Id text(const char* s) { return msg(oc().cls("NSString"), "stringWithUTF8String:", s); }
struct Size3 { unsigned long w, h, d; };  // MTLSize
struct OeCl { Id k[3] = {}; };

OeCl* oeClCreate(void*, void* device, std::string& error) {
  if (!oc().ok || !device) { error = "no Metal device"; return nullptr; }
  Pool pool; OeCl* g = new (std::nothrow) OeCl; if (!g) return nullptr;
  Id err = nullptr, options = msg(msg(oc().cls("MTLCompileOptions"), "alloc"), "init");
  msg<void>(options, "setFastMathEnabled:", (signed char)0);  // exact maths, so the picture matches the other renderers
  Id lib = msg(device, "newLibraryWithSource:options:error:", text((const char*)OE_GPU_SOURCE), options, &err); if (options) msg<void>(options, "release");
  auto why = [&] { const char* s = err ? msg<const char*>(msg(err, "localizedDescription"), "UTF8String") : nullptr; error = std::string(s ? s : "Metal kernels missing").substr(0, 600); };
  if (!lib) { why(); delete g; return nullptr; }
  for (int i = 0; i < 3; i++) {
    Id fn = msg(lib, "newFunctionWithName:", text(KERNELS[i])); err = nullptr;
    if (fn) { g->k[i] = msg(device, "newComputePipelineStateWithFunction:error:", fn, &err); msg<void>(fn, "release"); }
    if (!g->k[i]) { why(); msg<void>(lib, "release"); oeClDestroy(g); return nullptr; }
  }
  msg<void>(lib, "release"); return g;
}
void oeClDestroy(OeCl* g) { if (!g) return; for (Id k : g->k) if (k) msg<void>(k, "release"); delete g; }

struct Pass {
  Pool pool; OeCl* g; Id commands, encoder;
  Pass(OeCl* g, void* queue, void* src, void* dst, void* scratch) : g(g), commands(msg(queue, "commandBuffer")), encoder(commands ? msg(commands, "computeCommandEncoder") : nullptr) {
    Id mem[] = {src, dst, scratch}; if (encoder) for (unsigned long i = 0; i < 3; i++) msg<void>(encoder, "setBuffer:offset:atIndex:", mem[i], 0ul, i);
  }
  bool run(int k, int w, int h, const OeJob& j) {  // each pass in one encoder waits for the one before it
    if (!encoder) return false;
    msg<void>(encoder, "setComputePipelineState:", g->k[k]); msg<void>(encoder, "setBytes:length:atIndex:", (const void*)&j, (unsigned long)sizeof j, 3ul);
    const unsigned long tw = msg<unsigned long>(g->k[k], "threadExecutionWidth"), most = msg<unsigned long>(g->k[k], "maxTotalThreadsPerThreadgroup"), th = std::max(1ul, std::min(8ul, most / tw));
    msg<void>(encoder, "dispatchThreadgroups:threadsPerThreadgroup:", Size3{(w + tw - 1) / tw, (h + th - 1) / th, 1}, Size3{tw, th, 1}); return true;
  }
  bool finish() {
    if (!encoder) return false;
    msg<void>(encoder, "endEncoding"); encoder = nullptr; msg<void>(commands, "commit"); msg<void>(commands, "waitUntilCompleted");
    return msg<unsigned long>(commands, "status") == 4;  // MTLCommandBufferStatusCompleted
  }
  ~Pass() { if (encoder) msg<void>(encoder, "endEncoding"); }  // Metal insists on this before an encoder goes away
};
#endif

static bool glow(Pass& pass, OeJob j, const GlowPlan& pl, int at, int temp) {
  j.gw = pl.w; j.gh = pl.h; j.d = pl.d; j.outAt = at; if (!pass.run(SHRINK, pl.w, pl.h, j)) return false;
  j.radius = pl.r; j.sigma = pl.sigma; float sum = 0; for (int i = 0; i <= pl.r; i++) { float k = expf(-0.5f * i * i / (pl.sigma * pl.sigma)); sum += i ? 2 * k : k; } j.norm = 1 / sum;
  j.inAt = at; j.outAt = temp; j.horizontal = 1; if (!pass.run(BLUR, pl.w, pl.h, j)) return false;
  j.inAt = temp; j.outAt = at; j.horizontal = 0; return pass.run(BLUR, pl.w, pl.h, j);
}

bool oeClRender(OeCl* g, void* queue, void* src, int ss, void* dst, int ds, int w, int h, bool half, const OeParams& p, void* scratch) {
  if (!g || !queue || !src || !dst || w < 1 || h < 1 || ss < 1 || ds < 1) return false;
  const GlowPlan hp = halPlan(w, h, p), bp = bloomPlan(w, h, p); const int a = p.halation > 0 ? hp.w * hp.h : 0, b = p.bloom > 0 ? bp.w * bp.h : 0;
  if ((a || b) && !scratch) return false;
  OeJob j{}; j.w = w; j.h = h; j.is16 = half; j.srcRow = ss / (half ? 2 : 4); j.dstRow = ds / (half ? 2 : 4); fillSettings(j, w, p);
  Pass pass(g, queue, src, dst, scratch ? scratch : src);  // an unused slot still wants a buffer
  if (a && !glow(pass, j, hp, 0, a + b)) return false;
  if (b && !glow(pass, j, bp, a, a + b)) return false;
  if (a) { j.halAt = 0; j.halW = hp.w; j.halH = hp.h; }
  if (b) { j.blmAt = a; j.blmW = bp.w; j.blmH = bp.h; }
  return pass.run(FILM, w, h, j) && pass.finish();
}
