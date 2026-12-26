// OpenEmulation kernels for OpenCL and Metal. Same steps as oe_gpu.cu and oe_core.cpp.
// build.mjs puts oe_gpu_job.h and the film engine from src/engine.c where the marker is, and embeds the result in the plugin.
#ifdef __METAL_VERSION__
#include <metal_stdlib>
using namespace metal;
#define __DEVICE__ static inline
#define GLOBAL device
#define PRIVATE thread
#define __constant constant
#define BITS(x) as_type<uint>(x)
#define make_float3(a, b, c) float3((a), (b), (c))
#define make_float4(a, b, c, d) float4((a), (b), (c), (d))
#define BEGIN OeJob job = arg; PRIVATE const OeJob* j = &job; const int x = (int)at.x, y = (int)at.y;
#define ARGS , constant OeJob& arg [[buffer(3)]], uint2 at [[thread_position_in_grid]]
#define KERNEL(name) kernel void name(device const uchar* src [[buffer(0)]], device uchar* dst [[buffer(1)]], device float4* glow [[buffer(2)]] ARGS)
#else
#define __DEVICE__ static
#define GLOBAL __global
#define PRIVATE
#define BITS(x) as_uint(x)
#define make_float3(a, b, c) ((float3)((a), (b), (c)))
#define make_float4(a, b, c, d) ((float4)((a), (b), (c), (d)))
#define BEGIN const OeJob* j = &job; const int x = (int)get_global_id(0), y = (int)get_global_id(1);
#define KERNEL(name) __kernel void name(__global const uchar* src, __global uchar* dst, __global float4* glow, OeJob job)
typedef struct OeJob OeJob;
typedef struct Look Look;
#endif
#define _expf exp
#define _logf log
#define _exp2f exp2
#define _log2f log2
#define _sqrtf sqrt
#define _floorf floor
#define _fmaxf fmax
#define _fminf fmin
__DEVICE__ float _powf(float a, float b) { return a <= 0.0f ? 0.0f : exp2(b * log2(a)); }
__DEVICE__ float _clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
/*ENGINE*/

#ifdef __METAL_VERSION__
__DEVICE__ float4 load(GLOBAL const uchar* src, int i, int is16) {
  if (is16) { device const half* p = (device const half*)src + i; return float4(p[0], p[1], p[2], p[3]); }
  device const float* p = (device const float*)src + i; return float4(p[0], p[1], p[2], p[3]);
}
__DEVICE__ void store(GLOBAL uchar* dst, int i, int is16, float4 v) {
  if (is16) { device half* p = (device half*)dst + i; p[0] = half(v.x); p[1] = half(v.y); p[2] = half(v.z); p[3] = half(v.w); }
  else { device float* p = (device float*)dst + i; p[0] = v.x; p[1] = v.y; p[2] = v.z; p[3] = v.w; }
}
#else
__DEVICE__ float4 load(GLOBAL const uchar* src, int i, int is16) { return is16 ? vload_half4(0, (__global const half*)src + i) : vload4(0, (__global const float*)src + i); }
__DEVICE__ void store(GLOBAL uchar* dst, int i, int is16, float4 v) { if (is16) vstore_half4_rte(v, 0, (__global half*)dst + i); else vstore4(v, 0, (__global float*)dst + i); }
#endif
__DEVICE__ int broken(float v) { return (BITS(v) & 0x7f800000u) == 0x7f800000u; }  // infinity or not a number, whatever the compiler assumes about them
__DEVICE__ float3 linearAt(PRIVATE const OeJob* j, float4 p) {  // p is B G R A
  float3 c = make_float3(p.z, p.y, p.x);
  if (broken(c.x) || broken(c.y) || broken(c.z)) c = make_float3(0.0f, 0.0f, 0.0f);
  return sceneLinear(c, j->input, j->ev, j->range);
}

KERNEL(oeShrink) {
  BEGIN if (x >= j->gw || y >= j->gh) return;
  float3 a = make_float3(0.0f, 0.0f, 0.0f); const int d = j->d;
  for (int v = 0; v < d; v++) for (int u = 0; u < d; u++) {
    float3 q = glowSource(linearAt(j, load(src, min(y * d + v, j->h - 1) * j->srcRow + min(x * d + u, j->w - 1) * 4, j->is16)));
    a.x += q.x; a.y += q.y; a.z += q.z;
  }
  float k = 1.0f / (float)(d * d);
  glow[j->outAt + y * j->gw + x] = make_float4(a.x * k, a.y * k, a.z * k, 0.0f);
}

KERNEL(oeBlur) {
  BEGIN if (x >= j->gw || y >= j->gh) return;
  float3 a = make_float3(0.0f, 0.0f, 0.0f);
  for (int i = -j->radius; i <= j->radius; i++) {
    int u = j->horizontal ? min(max(x + i, 0), j->gw - 1) : x, v = j->horizontal ? y : min(max(y + i, 0), j->gh - 1);
    float4 q = glow[j->inAt + v * j->gw + u]; float k = exp(-0.5f * (float)(i * i) / (j->sigma * j->sigma)) * j->norm;
    a.x += q.x * k; a.y += q.y * k; a.z += q.z * k;
  }
  glow[j->outAt + y * j->gw + x] = make_float4(a.x, a.y, a.z, 0.0f);
}

__DEVICE__ float3 sampleGlow(GLOBAL const float4* p, int w, int h, float u, float v) {
  float x = u * (float)w - 0.5f, y = v * (float)h - 0.5f; int ix = (int)floor(x), iy = (int)floor(y); float fx = x - (float)ix, fy = y - (float)iy;
  int x0 = min(max(ix, 0), w - 1), x1 = min(max(ix + 1, 0), w - 1), y0 = min(max(iy, 0), h - 1), y1 = min(max(iy + 1, 0), h - 1);
  float4 a = p[y0 * w + x0], b = p[y0 * w + x1], c = p[y1 * w + x0], d = p[y1 * w + x1];
#define OE_MIX(m) ((a.m + (b.m - a.m) * fx) * (1.0f - fy) + (c.m + (d.m - c.m) * fx) * fy)
  return make_float3(OE_MIX(x), OE_MIX(y), OE_MIX(z));
}

KERNEL(oeFilm) {
  BEGIN if (x >= j->w || y >= j->h) return;
  float4 px = load(src, y * j->srcRow + x * 4, j->is16);
  float3 plain = linearAt(j, px), l = restore(plain, j->input);
  if (j->halW > 0 || j->blmW > 0) {
    float u = ((float)x + 0.5f) / (float)j->w, v = ((float)y + 0.5f) / (float)j->h; float3 hal = plain, blm = plain;
    if (j->halW > 0) hal = sampleGlow(glow + j->halAt, j->halW, j->halH, u, v);
    if (j->blmW > 0) blm = sampleGlow(glow + j->blmAt, j->blmW, j->blmH, u, v);
    l = addGlow(l, hal, blm, j->halation, j->bloom);
  }
  float3 n = make_float3(0.0f, 0.0f, 0.0f);
  if (j->grain > 0.0f) n = grainNoise((float)x + 0.5f, (float)(j->bottomUp ? y : j->h - 1 - y) + 0.5f, j->cell, j->seed);
  Look k; OE_LOOK(k, j->look)
  float3 c = toOutput(film(l, plain, n, j->cell * j->um, k, j->contrast, j->depth, j->punch, j->warmth, j->tint, j->fade, j->grain, j->strength), j->output);
  store(dst, y * j->dstRow + x * 4, j->is16, make_float4(c.z, c.y, c.x, px.w));
}
