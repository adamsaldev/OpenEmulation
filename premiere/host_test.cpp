// Loads the finished .aex the way Premiere does and renders one frame. host_test plugin.aex in.raw w h out.raw
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include "AEConfig.h"
#include "entry.h"
#include "AEFX_SuiteHelper.h"
#include "PrSDKAESupport.h"
#include "AE_Effect.h"
#include "AE_EffectCB.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
static std::vector<PF_ParamDef> defs; static std::vector<int> formats; static PrPixelFormat current = PrPixelFormat_BGRA_4444_32f; static int acquired = 0;
static PF_Err addParam(PF_ProgPtr, PF_ParamIndex, PF_ParamDefPtr d) { defs.push_back(*d); return 0; }
static PF_Err addFmt(PF_ProgPtr, PrPixelFormat f) { formats.push_back((int)f); return 0; }
static PF_Err clrFmt(PF_ProgPtr) { formats.clear(); return 0; }
static PF_Err getFmt(PF_EffectWorld*, PrPixelFormat* f) { *f = current; return 0; }
static PF_PixelFormatSuite1 suite;
static SPErr acquire(const char* n, int32 v, const void** s) { if (strcmp(n, kPFPixelFormatSuite) || v != 1) { printf("unexpected suite %s\n", n); return 1; } *s = &suite; acquired++; return 0; }
static SPErr release(const char*, int32) { acquired--; return 0; }
static A_long reg(PF_PluginDataPtr, const A_u_char* name, const A_u_char* match, const A_u_char* cat, const A_u_char* entry, A_long kind, A_long maj, A_long min, A_long, const A_u_char*) {
  printf("registers: name '%s' match '%s' category '%s' entry '%s' api %ld.%ld\n", name, match, cat, entry, (long)maj, (long)min); return 0; }
int main(int c, char** v) {
  if (c < 6) return 2;
#ifdef _WIN32
  HMODULE m = LoadLibraryA(v[1]); if (!m) { printf("load failed %lu\n", GetLastError()); return 3; }
  HRSRC r = FindResourceA(m, MAKEINTRESOURCEA(16000), "PiPL"); printf("PiPL resource: %lu bytes\n", r ? SizeofResource(m, r) : 0);
#define OE_SYM(n) GetProcAddress(m, n)
#else  // the program inside the bundle; the PiPL is a separate file there
  void* m = dlopen(v[1], RTLD_NOW | RTLD_LOCAL); if (!m) { printf("load failed: %s\n", dlerror()); return 3; }
#define OE_SYM(n) dlsym(m, n)
#endif
  auto entry = (PF_Err(*)(PF_PluginDataPtr, PF_PluginDataCB2, SPBasicSuite*, const char*, const char*))OE_SYM("PluginDataEntryFunction2");
  auto fx = (PF_Err(*)(PF_Cmd, PF_InData*, PF_OutData*, PF_ParamDef**, PF_LayerDef*, void*))OE_SYM("EffectMain"); if (!entry || !fx) return 4;
  printf("entry err %d\n", (int)entry(nullptr, (PF_PluginDataCB2)reg, nullptr, "Adobe Premiere Pro", "26.0"));
  suite.AddSupportedPixelFormat = addFmt; suite.ClearSupportedPixelFormats = clrFmt; suite.GetPixelFormat = getFmt;
  SPBasicSuite sp{}; sp.AcquireSuite = acquire; sp.ReleaseSuite = release;
  PF_InData in{}; PF_OutData out{}; in.inter.add_param = addParam; in.pica_basicP = &sp; in.appl_id = kAppID_Premiere; in.time_step = 1; in.time_scale = 24;
  const int g = fx(PF_Cmd_GLOBAL_SETUP, &in, &out, nullptr, nullptr, nullptr);
  printf("global err %d version %ld flags %lx %lx formats %zu bgra32f %d\n", g, (long)out.my_version, (long)out.out_flags, (long)out.out_flags2, formats.size(), formats.size() == 1 && formats[0] == (int)PrPixelFormat_BGRA_4444_32f);
  int e = fx(PF_Cmd_PARAMS_SETUP, &in, &out, nullptr, nullptr, nullptr); printf("params err %d declared %ld added %zu\n", e, (long)out.num_params, defs.size());
  int w = atoi(v[3]), h = atoi(v[4]); std::vector<PF_ParamDef> ps(1); memset(&ps[0], 0, sizeof(PF_ParamDef)); ps.insert(ps.end(), defs.begin(), defs.end());
  for (size_t i = 1; i < ps.size(); i++) { auto& p = ps[i]; if (p.param_type == PF_Param_POPUP) { p.u.pd.value = p.u.pd.dephault; int n = 1; for (const char* s = p.u.pd.u.PF_DEF_NAMESPTR; *s; s++) n += *s == '|'; printf("  menu   %-20s default %d of %d%s\n", p.PF_DEF_NAME, p.u.pd.dephault, p.u.pd.num_choices, n == p.u.pd.num_choices ? "" : "  <-- COUNT MISMATCH"); }
    else if (p.param_type == PF_Param_FLOAT_SLIDER) { p.u.fs_d.value = p.u.fs_d.dephault; printf("  slider %-20s %g to %g default %g\n", p.PF_DEF_NAME, p.u.fs_d.valid_min, p.u.fs_d.valid_max, (double)p.u.fs_d.dephault); } }
  std::vector<PF_ParamDef*> pp; for (auto& p : ps) pp.push_back(&p);
  std::vector<float> a((size_t)w * h * 4); FILE* f = fopen(v[2], "rb"); if (!f || fread(a.data(), 4, a.size(), f) != a.size()) return 5; fclose(f);
  // padded rows with guard values catch stride mistakes and overruns
  const int stride = w * 16 + 64; std::vector<char> s((size_t)stride * h, 0x5a), d((size_t)stride * (h + 2), 0x5a); for (int y = 0; y < h; y++) memcpy(&s[(size_t)stride * y], &a[(size_t)w * 4 * y], w * 16);
  PF_LayerDef L{}, O{}; L.width = O.width = w; L.height = O.height = h; L.rowbytes = O.rowbytes = stride; L.data = (PF_PixelPtr)s.data(); O.data = (PF_PixelPtr)(d.data() + stride);
  ps[0].u.ld = L; in.width = w; in.height = h; in.num_params = (A_long)ps.size();
  e = fx(PF_Cmd_RENDER, &in, &out, pp.data(), &O, nullptr); size_t bad = 0;
  for (int y = 0; y < h + 2; y++) for (int x = (y == 0 || y == h + 1) ? 0 : w * 16; x < stride; x++) bad += d[(size_t)stride * y + x] != 0x5a;
  printf("render 32f err %d, bytes written outside the picture: %zu\n", e, bad);
  f = fopen(v[5], "wb"); for (int y = 0; y < h; y++) fwrite(&d[(size_t)stride * (y + 1)], 1, w * 16, f); fclose(f);
  auto L8 = [&](bool draw) { std::vector<PF_Pixel8> s8((size_t)w * h), d8(s8.size()); for (size_t i = 0; i < s8.size(); i++) s8[i] = {128, (A_u_char)(a[i * 4 + 2] * 255 + .5f), (A_u_char)(a[i * 4 + 1] * 255 + .5f), (A_u_char)(a[i * 4] * 255 + .5f)};
    current = PrPixelFormat_ARGB_4444_8u; ps[0].u.ld.rowbytes = O.rowbytes = w * 4; ps[0].u.ld.data = s8.data(); O.data = d8.data(); int e = fx(PF_Cmd_RENDER, &in, &out, pp.data(), &O, nullptr); double mx = 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { auto o = (float*)&d[(size_t)stride * (y + 1) + x * 16]; double q = fabs(o[2] * 255 - d8[(size_t)y * w + x].red); if (q > mx) mx = q; } printf("render 8-bit err %d, max difference from 32f %.2f/255\n", e, mx); }; L8(true);
  PF_LayerDef Z = O; Z.width = Z.height = 0; printf("empty frame err %d\n", (int)fx(PF_Cmd_RENDER, &in, &out, pp.data(), &Z, nullptr));
  printf("suites left open: %d\n", acquired); 
#ifdef _WIN32
  FreeLibrary(m);
#endif
}
