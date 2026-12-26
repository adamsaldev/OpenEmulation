// Test helper: opens a graphics card the way Premiere would hand it to the plugin, through CUDA, OpenCL or Metal.
#pragma once
#include <cstddef>
#include <cstdio>
#include <cstring>
enum DevKind { DEV_CUDA, DEV_OPENCL, DEV_METAL };  // same numbers as PrGPUDeviceFramework
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
struct Dev {
  DevKind kind; void *context = nullptr, *device = nullptr, *queue = nullptr; char name[200] = "";
  template <class F> static F get(const char* dll, const char* f) { static HMODULE cu = LoadLibraryA("nvcuda.dll"), cl = LoadLibraryA("OpenCL.dll"); return (F)GetProcAddress(*dll == 'n' ? cu : cl, f); }
#define CU(sym, ...) (get<int (*)(__VA_ARGS__)>("n", sym))
#define CL(ret, sym, ...) (get<ret(__stdcall*)(__VA_ARGS__)>("o", sym))
  typedef unsigned long long D;
  struct Current { bool on; explicit Current(const Dev& d) : on(d.kind == DEV_CUDA) { if (on) CU("cuCtxPushCurrent_v2", void*)(d.context); } ~Current() { void* c; if (on) CU("cuCtxPopCurrent_v2", void**)(&c); } };
  bool open(DevKind k) {
    kind = k; void* junk;
    if (k == DEV_CUDA) { auto init = CU("cuInit", unsigned); strcpy(name, "CUDA"); return init && !init(0) && !CU("cuCtxCreate_v2", void**, unsigned, int)(&context, 0, 0) && !CU("cuStreamCreate", void**, unsigned)(&queue, 0) && !CU("cuCtxPopCurrent_v2", void**)(&junk); }
    auto platforms = CL(int, "clGetPlatformIDs", unsigned, void**, unsigned*); void* p[8]; unsigned n = 0; int e = 0; if (k != DEV_OPENCL || !platforms || platforms(8, p, &n)) return false;
    for (unsigned i = 0; i < n && !device; i++) if (CL(int, "clGetDeviceIDs", void*, unsigned long long, unsigned, void**, unsigned*)(p[i], 4, 1, &device, nullptr)) device = nullptr;
    if (!device) return false; CL(int, "clGetDeviceInfo", void*, unsigned, size_t, void*, size_t*)(device, 0x102B, sizeof name, name, nullptr);
    context = CL(void*, "clCreateContext", const void*, unsigned, void**, void*, void*, int*)(nullptr, 1, &device, nullptr, nullptr, &e); queue = context ? CL(void*, "clCreateCommandQueue", void*, void*, unsigned long long, int*)(context, device, 0, &e) : nullptr; return queue != nullptr;
  }
  void* alloc(size_t n) { Current c(*this); if (kind == DEV_CUDA) { D d = 0; return CU("cuMemAlloc_v2", D*, size_t)(&d, n) ? nullptr : (void*)d; } int e; return CL(void*, "clCreateBuffer", void*, unsigned long long, size_t, void*, int*)(context, 1, n, nullptr, &e); }
  void free(void* m) { Current c(*this); if (!m) return; if (kind == DEV_CUDA) CU("cuMemFree_v2", D)((D)m); else CL(int, "clReleaseMemObject", void*)(m); }
  void up(void* m, const void* s, size_t n) { Current c(*this); if (kind == DEV_CUDA) CU("cuMemcpyHtoD_v2", D, const void*, size_t)((D)m, s, n); else CL(int, "clEnqueueWriteBuffer", void*, void*, unsigned, size_t, size_t, const void*, unsigned, const void*, void*)(queue, m, 1, 0, n, s, 0, nullptr, nullptr); }
  void down(void* t, void* m, size_t n) { Current c(*this); if (kind == DEV_CUDA) CU("cuMemcpyDtoH_v2", void*, D, size_t)(t, (D)m, n); else CL(int, "clEnqueueReadBuffer", void*, void*, unsigned, size_t, size_t, void*, unsigned, const void*, void*)(queue, m, 1, 0, n, t, 0, nullptr, nullptr); }
  bool clean() { void* c = nullptr; auto g = CU("cuCtxGetCurrent", void**); if (kind == DEV_CUDA && g) g(&c); return !c; }  // the plugin must not leave its context behind
};
#else
#include <dlfcn.h>
struct Dev {
  DevKind kind; void *context = nullptr, *device = nullptr, *queue = nullptr; char name[200] = "Metal";
  template <class R = void*, class... A> static R msg(void* to, const char* s, A... a) {
    static void* m = dlopen("/usr/lib/libobjc.A.dylib", RTLD_LAZY); static void* send = dlsym(m, "objc_msgSend"); static auto sel = (void* (*)(const char*))dlsym(m, "sel_registerName");
    return ((R(*)(void*, void*, A...))send)(to, sel(s), a...); }
  bool open(DevKind k) {
    kind = k; void* m = dlopen("/System/Library/Frameworks/Metal.framework/Metal", RTLD_LAZY); auto make = m ? (void* (*)())dlsym(m, "MTLCreateSystemDefaultDevice") : nullptr;
    if (k != DEV_METAL || !make || !(device = make())) return false; snprintf(name, sizeof name, "%s", msg<const char*>(msg(device, "name"), "UTF8String")); return (queue = msg(device, "newCommandQueue")) != nullptr; }
  void* alloc(size_t n) { return msg(device, "newBufferWithLength:options:", (unsigned long)n, 0ul); }
  void free(void* b) { if (b) msg<void>(b, "release"); }
  void up(void* b, const void* s, size_t n) { memcpy(msg(b, "contents"), s, n); }
  void down(void* t, void* b, size_t n) { memcpy(t, msg(b, "contents"), n); }
  bool clean() { return true; }
};
#endif
