#include "oe_core.h"
#ifdef __AVX2__
#include <immintrin.h>
#endif
#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <thread>
#include <vector>
#define __DEVICE__ static inline
#ifdef __AVX2__
static inline int nearest(float x) { return _mm_cvtss_si32(_mm_set_ss(x)); }
#else
static inline int nearest(float x) { return (int)__builtin_roundevenf(x); }
#endif
// Fast inline math. Relative error is around 1e-6, far below one step of 10-bit video.
static inline float _exp2f(float x) {
  x = x < -126.0f ? -126.0f : x > 127.0f ? 127.0f : x;
  int i = nearest(x); float f = (x - (float)i) * 0.69314718f;
  float p = 1.0f + f * (1.0f + f * (0.5f + f * (0.16666667f + f * (0.041666667f + f * (0.0083333333f + f * 0.0013888889f)))));
  union { int i; float f; } u; u.i = (i + 127) << 23; return p * u.f;
}
static inline float _log2f(float x) {
  union { float f; int i; } u; u.f = x; int e = (u.i - 0x3f3504f3) >> 23; u.i -= e << 23;
  float s = (u.f - 1.0f) / (u.f + 1.0f), z = s * s;
  return (float)e + s * (2.8853901f + z * (0.96179669f + z * (0.57707802f + z * (0.41219859f + z * 0.32059890f))));
}
static inline float _expf(float x) { return _exp2f(x * 1.44269504f); }
static inline float _logf(float x) { return _log2f(x) * 0.69314718f; }
static inline float _powf(float a, float b) { return a <= 0.0f ? 0.0f : _exp2f(b * _log2f(a)); }
#define _sqrtf sqrtf
#define _floorf floorf
#define _fabs fabsf
static inline float _fmaxf(float a, float b) { return a > b ? a : b; }
static inline float _fminf(float a, float b) { return a < b ? a : b; }
static inline float _clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
#define make_float3(a, b, c) float3{(a), (b), (c)}
#ifdef __AVX2__
static inline __m256 exp2x8(__m256 x) {
  x = _mm256_max_ps(x, _mm256_set1_ps(-126.0f));
  __m256i i = _mm256_cvtps_epi32(x); __m256 f = _mm256_mul_ps(_mm256_sub_ps(x, _mm256_cvtepi32_ps(i)), _mm256_set1_ps(0.69314718f));
  __m256 p = _mm256_set1_ps(0.0013888889f);
  for (float c : {0.0083333333f, 0.041666667f, 0.16666667f, 0.5f, 1.0f, 1.0f}) p = _mm256_fmadd_ps(p, f, _mm256_set1_ps(c));
  return _mm256_mul_ps(p, _mm256_castsi256_ps(_mm256_slli_epi32(_mm256_add_epi32(i, _mm256_set1_epi32(127)), 23)));
}
static inline float sum8(__m256 v) { __m128 a = _mm_add_ps(_mm256_castps256_ps128(v), _mm256_extractf128_ps(v, 1)); a = _mm_hadd_ps(a, a); return _mm_cvtss_f32(_mm_hadd_ps(a, a)); }
#define SPECTRAL16_DEF static inline void spectral16(float c, float m, float y, float& r, float& g, float& b) { \
  const float k = -3.32192809f; __m256 C = _mm256_set1_ps(c * k), M = _mm256_set1_ps(m * k), Y = _mm256_set1_ps(y * k), t[2]; \
  for (int j = 0; j < 2; j++) t[j] = exp2x8(_mm256_fmadd_ps(C, _mm256_load_ps(DYE_C + j * 8), _mm256_fmadd_ps(M, _mm256_load_ps(DYE_M + j * 8), _mm256_mul_ps(Y, _mm256_load_ps(DYE_Y + j * 8))))); \
  auto dot = [&](const float* w) { return sum8(_mm256_fmadd_ps(t[0], _mm256_load_ps(w), _mm256_mul_ps(t[1], _mm256_load_ps(w + 8)))); }; \
  r = dot(VIEW_R); g = dot(VIEW_G); b = dot(VIEW_B); }
#else  // Apple silicon and Macs without AVX2: the same steps, and the compiler picks the instructions
typedef float V8 __attribute__((vector_size(32))); typedef int I8 __attribute__((vector_size(32)));
static inline V8 exp2x8(V8 x) {
  x = __builtin_elementwise_max(x, (V8){} - 126.0f);
  V8 n = __builtin_elementwise_roundeven(x), f = (x - n) * 0.69314718f, p = (V8){} + 0.0013888889f;
  for (float c : {0.0083333333f, 0.041666667f, 0.16666667f, 0.5f, 1.0f, 1.0f}) p = p * f + c;
  return p * (V8)((__builtin_convertvector(n, I8) + 127) << 23);
}
#define SPECTRAL16_DEF static inline void spectral16(float c, float m, float y, float& r, float& g, float& b) { \
  const float k = -3.32192809f; V8 t[2]; auto at = [](const float* p, int j) { return ((const V8*)p)[j]; }; \
  for (int j = 0; j < 2; j++) t[j] = exp2x8(at(DYE_C, j) * (c * k) + at(DYE_M, j) * (m * k) + at(DYE_Y, j) * (y * k)); \
  auto dot = [&](const float* w) { V8 v = t[0] * at(w, 0) + t[1] * at(w, 1); return (v[0] + v[1] + v[2] + v[3]) + (v[4] + v[5] + v[6] + v[7]); }; \
  r = dot(VIEW_R); g = dot(VIEW_G); b = dot(VIEW_B); }
#endif
#include "engine.generated.h"

static void parallelRows(int h, const std::function<void(int, int)>& fn) {
  int n = std::max(1, std::min<int>(std::thread::hardware_concurrency(), h / 8 + 1));
  std::atomic<int> next{0};
  auto work = [&] { for (int y; (y = next.fetch_add(8)) < h;) fn(y, std::min(h, y + 8)); };
  std::vector<std::thread> t;
  try { for (int i = 1; i < n; i++) t.emplace_back(work); } catch (...) {}  // fewer threads is fine, crashing the host is not
  work();
  for (auto& x : t) x.join();
}

struct Plane { int w = 0, h = 0; std::vector<float3> px; void size(int W, int H) { w = W; h = H; px.resize((size_t)W * H); } };

static Plane blurred(const Plane& src, float sigma) {
  int d = std::max(1, std::min(8, (int)std::floor(sigma / 2)));
  Plane a, b;
  a.size((src.w + d - 1) / d, (src.h + d - 1) / d); b.size(a.w, a.h);
  parallelRows(a.h, [&](int y0, int y1) { for (int y = y0; y < y1; y++) for (int x = 0; x < a.w; x++) {
    float3 s{0, 0, 0};
    for (int j = 0; j < d; j++) for (int i = 0; i < d; i++) {
      float3 g = glowSource(src.px[(size_t)std::min(y * d + j, src.h - 1) * src.w + std::min(x * d + i, src.w - 1)]);
      s.x += g.x; s.y += g.y; s.z += g.z; }
    float k = 1.0f / (d * d); a.px[(size_t)y * a.w + x] = {s.x * k, s.y * k, s.z * k}; } });
  float sg = std::max(sigma / d, 0.4f); int r = (int)std::ceil(sg * 3);
  std::vector<float> w(2 * r + 1); float sum = 0;
  for (int i = -r; i <= r; i++) sum += w[i + r] = expf(-0.5f * i * i / (sg * sg));
  for (float& v : w) v /= sum;
  auto pass = [&](const Plane& in, Plane& out, bool horiz) { parallelRows(in.h, [&](int y0, int y1) { for (int y = y0; y < y1; y++) for (int x = 0; x < in.w; x++) {
    float3 s{0, 0, 0};
    for (int i = -r; i <= r; i++) { const float3& q = horiz ? in.px[(size_t)y * in.w + std::clamp(x + i, 0, in.w - 1)] : in.px[(size_t)std::clamp(y + i, 0, in.h - 1) * in.w + x];
      s.x += q.x * w[i + r]; s.y += q.y * w[i + r]; s.z += q.z * w[i + r]; }
    out.px[(size_t)y * in.w + x] = s; } }); };
  pass(a, b, true); pass(b, a, false);
  return a;
}
static float3 sample(const Plane& p, float u, float v) {
  float x = u * p.w - 0.5f, y = v * p.h - 0.5f; int ix = (int)std::floor(x), iy = (int)std::floor(y); float fx = x - ix, fy = y - iy;
  auto at = [&](int i, int j) -> const float3& { return p.px[(size_t)std::clamp(j, 0, p.h - 1) * p.w + std::clamp(i, 0, p.w - 1)]; };
  const float3 &a = at(ix, iy), &b = at(ix + 1, iy), &c = at(ix, iy + 1), &d = at(ix + 1, iy + 1);
  auto m = [&](float a, float b, float c, float d) { return (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy; };
  return {m(a.x, b.x, c.x, d.x), m(a.y, b.y, c.y, d.y), m(a.z, b.z, c.z, d.z)};
}

int oeLookCount() { return LOOK_COUNT; }
void oeLookValues(int look, float* out, int n) {
  static_assert(sizeof(Look) <= 24 * sizeof(float), "OeGpuSettings::look is too small");
  const float* v = (const float*)&LOOKS[std::clamp(look, 0, LOOK_COUNT - 1)];
  for (int i = 0; i < n; i++) out[i] = i < (int)(sizeof(Look) / sizeof(float)) ? v[i] : 0.0f;
}
const char* oeLookNames() { return LOOK_NAMES; }

void oeRender(const void* src, long long ss, void* dst, long long ds, int w, int h, const OeParams& p) {
  if (w < 1 || h < 1) return;
  const Look k = LOOKS[std::clamp(p.look, 0, LOOK_COUNT - 1)];
  const float um = p.gateMm * 1000.0f / w, cell = _fmaxf(9.0f / um, 1.0f);
  Plane lin; lin.size(w, h);
  parallelRows(h, [&](int y0, int y1) { for (int y = y0; y < y1; y++) { auto s = (const float*)((const char*)src + ss * y); float3* o = &lin.px[(size_t)y * w];
    for (int x = 0; x < w; x++, s += 4) {
      float3 c{s[2], s[1], s[0]};
      if (!std::isfinite(c.x) || !std::isfinite(c.y) || !std::isfinite(c.z)) c = {0, 0, 0};
      o[x] = sceneLinear(c, p.input, p.ev, p.range); } } });
  Plane hal, blm;
  if (p.halation > 0) hal = blurred(lin, 130.0f / um);
  if (p.bloom > 0) blm = blurred(lin, 0.014f * w);
  const bool glow = p.halation > 0 || p.bloom > 0; const float seed = (float)(((p.frame % 997) + 997) % 997);
  parallelRows(h, [&](int y0, int y1) { for (int y = y0; y < y1; y++) {
    auto s = (const float*)((const char*)src + ss * y); auto o = (float*)((char*)dst + ds * y);
    for (int x = 0; x < w; x++, s += 4, o += 4) {
      float3 plain = lin.px[(size_t)y * w + x], l = restore(plain, p.input);
      if (glow) { float u = (x + 0.5f) / w, v = (y + 0.5f) / h; l = addGlow(l, p.halation > 0 ? sample(hal, u, v) : plain, p.bloom > 0 ? sample(blm, u, v) : plain, p.halation, p.bloom); }
      float3 n{0, 0, 0};
      if (p.grain > 0) n = grainNoise(x + 0.5f, (p.bottomUp ? y : h - 1 - y) + 0.5f, cell, seed);
      float3 c = toOutput(film(l, plain, n, cell * um, k, p.contrast, p.depth, p.punch, p.warmth, p.tint, p.fade, p.grain, p.strength), p.output);
      float a = s[3]; o[0] = c.z; o[1] = c.y; o[2] = c.x; o[3] = a; } } });
}
