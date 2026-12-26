// Shared by the host code and the CUDA kernels: plain numbers only, same layout on both sides.
#pragma once
enum { OE_MAX_RADIUS = 255 };
struct OeGpuFrame { unsigned long long src, dst; long long srcStride, dstStride; int w, h, half; };
struct OeGpuGlow { unsigned long long px; int w, h; };
struct OeGpuSettings {
  int input, output, bottomUp; float ev, range, contrast, depth, punch, warmth, tint, fade, halation, bloom, grain, strength, um, cell, seed;
  float look[24];
};
struct OeGpuBlur { unsigned long long in, out; int w, h, radius, horizontal; float weight[OE_MAX_RADIUS + 1]; };
