// OpenEmulation CUDA kernels. Same steps as oe_core.cpp; the film maths itself is generated from src/engine.c.
#include "oe_gpu_params.h"
#define __DEVICE__ static __device__ __forceinline__
#define _expf expf
#define _logf logf
#define _exp2f exp2f
#define _log2f log2f
#define _sqrtf sqrtf
#define _floorf floorf
#define _fmaxf fmaxf
#define _fminf fminf
__DEVICE__ float _powf(float a, float b) { return a <= 0.0f ? 0.0f : exp2f(b * log2f(a)); }
__DEVICE__ float _clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
#include "engine.cuda.generated.h"

__DEVICE__ float fromHalf(unsigned short v) { float f; asm("cvt.f32.f16 %0, %1;" : "=f"(f) : "h"(v)); return f; }
__DEVICE__ unsigned short toHalf(float f) { unsigned short v; asm("cvt.rn.f16.f32 %0, %1;" : "=h"(v) : "f"(f)); return v; }
__DEVICE__ float4 load(const OeGpuFrame& f, int x, int y) {
  const char* row = (const char*)f.src + f.srcStride * y;
  if (!f.half) return ((const float4*)row)[x];
  ushort4 v = ((const ushort4*)row)[x]; return make_float4(fromHalf(v.x), fromHalf(v.y), fromHalf(v.z), fromHalf(v.w));
}
__DEVICE__ float3 linearAt(const OeGpuFrame& f, const OeGpuSettings& s, float4 p) {  // p is B G R A
  float3 c = make_float3(p.z, p.y, p.x);
  if (!isfinite(c.x) || !isfinite(c.y) || !isfinite(c.z)) c = make_float3(0.0f, 0.0f, 0.0f);
  return sceneLinear(c, s.input, s.ev, s.range);
}

extern "C" __global__ void oeShrink(OeGpuFrame f, OeGpuSettings s, OeGpuGlow g, int d) {
  int x = blockIdx.x * blockDim.x + threadIdx.x, y = blockIdx.y * blockDim.y + threadIdx.y;
  if (x >= g.w || y >= g.h) return;
  float3 a = make_float3(0.0f, 0.0f, 0.0f);
  for (int j = 0; j < d; j++) for (int i = 0; i < d; i++) {
    float3 q = glowSource(linearAt(f, s, load(f, min(x * d + i, f.w - 1), min(y * d + j, f.h - 1))));
    a.x += q.x; a.y += q.y; a.z += q.z;
  }
  float k = 1.0f / (float)(d * d);
  ((float4*)g.px)[(size_t)y * g.w + x] = make_float4(a.x * k, a.y * k, a.z * k, 0.0f);
}

extern "C" __global__ void oeBlur(OeGpuBlur b) {
  int x = blockIdx.x * blockDim.x + threadIdx.x, y = blockIdx.y * blockDim.y + threadIdx.y;
  if (x >= b.w || y >= b.h) return;
  const float4* in = (const float4*)b.in; float3 a = make_float3(0.0f, 0.0f, 0.0f);
  for (int i = -b.radius; i <= b.radius; i++) {
    int u = b.horizontal ? min(max(x + i, 0), b.w - 1) : x, v = b.horizontal ? y : min(max(y + i, 0), b.h - 1);
    float4 q = in[(size_t)v * b.w + u]; float k = b.weight[abs(i)];
    a.x += q.x * k; a.y += q.y * k; a.z += q.z * k;
  }
  ((float4*)b.out)[(size_t)y * b.w + x] = make_float4(a.x, a.y, a.z, 0.0f);
}

__DEVICE__ float3 sampleGlow(const OeGpuGlow& g, float u, float v) {
  float x = u * g.w - 0.5f, y = v * g.h - 0.5f; int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy;
  const float4* p = (const float4*)g.px;
  int x0 = min(max(ix, 0), g.w - 1), x1 = min(max(ix + 1, 0), g.w - 1), y0 = min(max(iy, 0), g.h - 1), y1 = min(max(iy + 1, 0), g.h - 1);
  float4 a = p[(size_t)y0 * g.w + x0], b = p[(size_t)y0 * g.w + x1], c = p[(size_t)y1 * g.w + x0], d = p[(size_t)y1 * g.w + x1];
#define OE_MIX(m) ((a.m + (b.m - a.m) * fx) * (1.0f - fy) + (c.m + (d.m - c.m) * fx) * fy)
  return make_float3(OE_MIX(x), OE_MIX(y), OE_MIX(z));
}

extern "C" __global__ void oeFilm(OeGpuFrame f, OeGpuSettings s, OeGpuGlow hal, OeGpuGlow blm) {
  int x = blockIdx.x * blockDim.x + threadIdx.x, y = blockIdx.y * blockDim.y + threadIdx.y;
  if (x >= f.w || y >= f.h) return;
  float4 px = load(f, x, y);
  float3 plain = linearAt(f, s, px), l = restore(plain, s.input);
  if (hal.px || blm.px) {
    float u = (x + 0.5f) / f.w, v = (y + 0.5f) / f.h;
    l = addGlow(l, hal.px ? sampleGlow(hal, u, v) : plain, blm.px ? sampleGlow(blm, u, v) : plain, s.halation, s.bloom);
  }
  float3 n = make_float3(0.0f, 0.0f, 0.0f);
  if (s.grain > 0.0f) n = grainNoise(x + 0.5f, (s.bottomUp ? y : f.h - 1 - y) + 0.5f, s.cell, s.seed);
  float3 c = toOutput(film(l, plain, n, s.cell * s.um, *(const Look*)s.look, s.contrast, s.depth, s.punch, s.warmth, s.tint, s.fade, s.grain, s.strength), s.output);
  char* row = (char*)f.dst + f.dstStride * y;
  if (f.half) ((ushort4*)row)[x] = make_ushort4(toHalf(c.z), toHalf(c.y), toHalf(c.x), toHalf(px.w));
  else ((float4*)row)[x] = make_float4(c.z, c.y, c.x, px.w);
}
