// CUDA renderer. Needs only the NVIDIA driver at run time (nvcuda.dll is loaded on demand).
#pragma once
#include "oe_core.h"
#include <cstddef>
struct OeGpu;  // kernels loaded into one CUDA context
// Call these with the target CUDA context current. All return null / false on failure, never throw.
OeGpu* oeGpuCreate();
void oeGpuDestroy(OeGpu*);
size_t oeGpuScratchBytes(int w, int h, const OeParams& p);  // device memory the render needs, 0 if none
// src/dst are device pointers, B G R A, 32-bit or 16-bit float. Queues the work without waiting for it.
bool oeGpuRender(OeGpu*, unsigned long long src, long long srcStride, unsigned long long dst, long long dstStride, int w, int h, bool half, const OeParams& p, unsigned long long scratch, void* stream = nullptr);
bool oeGpuWait(void* stream);  // waits for queued work, false if any of it failed
struct OeGpuContext {  // makes a CUDA context current for as long as this lives
  bool ok; explicit OeGpuContext(void* context); ~OeGpuContext(); OeGpuContext(const OeGpuContext&) = delete;
};
