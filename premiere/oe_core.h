// OpenEmulation native renderer. No Adobe code in here, so it can be tested on its own.
#pragma once
struct OeParams {
  int input = 0, output = 0, look = 1;
  float ev = 0, range = 1, contrast = 1, depth = 1, punch = 0.7f, warmth = 0, tint = 0, fade = 0;
  float halation = 0.2f, bloom = 0, grain = 0.35f, gateMm = 24.9f, strength = 1;
  int frame = 0;
  bool bottomUp = false;
};
int oeLookCount();
void oeLookValues(int look, float* out, int n);  // raw numbers of one look, for the GPU
const char* oeLookNames();  // "Cinema|Crimson|..."
// 32-bit float pixels, 4 channels, order B G R A (Premiere's native format). Row strides in bytes, may be negative.
// src and dst may be the same buffer. Alpha is copied.
void oeRender(const void* src, long long srcStride, void* dst, long long dstStride, int w, int h, const OeParams& p);
