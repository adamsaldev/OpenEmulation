// oe_test in.raw w h out.raw look input output ev range warm tint hal grain [repeat]
#include "oe_core.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>
int main(int c, char** v) {
  if (c < 14) return 2;
  int w = atoi(v[2]), h = atoi(v[3]); std::vector<float> a((size_t)w * h * 4), b(a.size());
  FILE* f = fopen(v[1], "rb"); if (!f || fread(a.data(), 4, a.size(), f) != a.size()) return 3; fclose(f);
  OeParams p; p.look = atoi(v[5]); p.input = atoi(v[6]); p.output = atoi(v[7]); p.ev = (float)atof(v[8]); p.range = (float)atof(v[9]); p.warmth = (float)atof(v[10]); p.tint = (float)atof(v[11]); p.halation = (float)atof(v[12]); p.grain = (float)atof(v[13]);
  int n = c > 14 ? atoi(v[14]) : 1; auto t = std::chrono::steady_clock::now();
  for (int i = 0; i < n; i++) oeRender(a.data(), w * 16, b.data(), w * 16, w, h, p);
  printf("%.1f ms/frame\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count() / n);
  f = fopen(v[4], "wb"); fwrite(b.data(), 4, b.size(), f); fclose(f);
}
