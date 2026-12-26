// Build tool: compiles oe_gpu.cu to PTX with NVIDIA's NVRTC and writes it as a C header. gpu_compile nvrtc.dll in.cu out.h
#include <windows.h>
#include <cstdio>
#include <string>
#include <vector>
int main(int c, char** v) {
  if (c < 4) return 2;
  std::string dir(v[1]); dir.resize(dir.find_last_of("\\/") + 1); SetDllDirectoryA(dir.c_str());  // NVRTC loads its builtins DLL from here
  HMODULE m = LoadLibraryExA(v[1], nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS); if (!m) { printf("cannot load NVRTC (%lu)\n", GetLastError()); return 3; }
  auto create = (int (*)(void**, const char*, const char*, int, const char* const*, const char* const*))GetProcAddress(m, "nvrtcCreateProgram");
  auto compile = (int (*)(void*, int, const char* const*))GetProcAddress(m, "nvrtcCompileProgram");
  auto logSize = (int (*)(void*, size_t*))GetProcAddress(m, "nvrtcGetProgramLogSize"); auto log = (int (*)(void*, char*))GetProcAddress(m, "nvrtcGetProgramLog");
  auto ptxSize = (int (*)(void*, size_t*))GetProcAddress(m, "nvrtcGetPTXSize"); auto ptx = (int (*)(void*, char*))GetProcAddress(m, "nvrtcGetPTX");
  if (!create || !compile || !logSize || !log || !ptxSize || !ptx) return 4;
  FILE* f = fopen(v[2], "rb"); if (!f) return 5; std::string s; char b[4096]; for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) s.append(b, n); fclose(f);
  void* p = nullptr; const char* o[] = {"--gpu-architecture=compute_52", "--use_fast_math", "-I."};
  int e = create(&p, s.c_str(), "oe_gpu.cu", 0, nullptr, nullptr); if (!e) e = compile(p, 3, o);
  size_t n = 0; logSize(p, &n); std::vector<char> t(n + 1); log(p, t.data()); if (n > 1) printf("%s\n", t.data());
  if (e) { printf("NVRTC error %d\n", e); return 6; }
  ptxSize(p, &n); t.assign(n + 1, 0); ptx(p, t.data());
  f = fopen(v[3], "wb"); if (!f) return 7; fprintf(f, "// Generated from oe_gpu.cu by gpu_compile. Do not edit.\n#pragma once\nstatic const unsigned char OE_GPU_PTX[] = {");
  for (size_t i = 0; i <= n; i++) fprintf(f, "%s%d,", i % 40 ? "" : "\n", (unsigned char)t[i]); fprintf(f, "\n};\n"); fclose(f); printf("PTX %zu bytes\n", n);
}
