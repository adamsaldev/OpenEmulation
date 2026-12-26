// One graphics card job for OpenCL and Metal. Shared by the host code and the kernels: 32-bit numbers only, same layout on both sides.
struct OeJob {
  int w, h, is16, srcRow, dstRow;                 // rows are counted in single numbers, not bytes
  int input, output, bottomUp;
  float ev, range, contrast, depth, punch, warmth, tint, fade, halation, bloom, grain, strength, um, cell, seed;
  float look[24];
  int halAt, halW, halH, blmAt, blmW, blmH;       // where each glow sits in the scratch buffer, in pixels; width 0 means off
  int gw, gh, d, inAt, outAt, radius, horizontal; // the shrink or blur pass being run
  float sigma, norm;
};
