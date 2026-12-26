// Renderer for cards without CUDA: OpenCL on Windows (AMD, Intel, also NVIDIA), Metal on macOS. Nothing to install, both come with the system.
#pragma once
#include "oe_core.h"
#include <string>
struct OeCl;  // kernels compiled for one device
OeCl* oeClCreate(void* context, void* device, std::string& error);  // null on failure. Metal needs no context.
void oeClDestroy(OeCl*);
// src, dst and scratch are cl_mem or id<MTLBuffer>, rows top to bottom, B G R A, 32-bit or 16-bit float. Waits until the picture is finished.
// scratch needs oeGpuScratchBytes() bytes, null if that is 0.
bool oeClRender(OeCl*, void* queue, void* src, int srcStride, void* dst, int dstStride, int w, int h, bool half, const OeParams& p, void* scratch);
