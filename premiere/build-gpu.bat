@echo off
setlocal
rem Compiles the CUDA kernels and tests them. Set NVRTC to nvrtc64_120_0.dll from NVIDIA's CUDA 12.8 toolkit or its standalone cuda_nvrtc archive.
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || exit /b 1
cd /d "%~dp0"
if not defined NVRTC echo Set NVRTC first. & exit /b 1
if not exist build mkdir build
cl /nologo /std:c++17 /O2 /EHsc /MT /W3 /D_CRT_SECURE_NO_WARNINGS gpu_compile.cpp /Fobuild\ /Febuild\gpu_compile.exe || exit /b 1
build\gpu_compile.exe "%NVRTC%" oe_gpu.cu oe_gpu_ptx.generated.h || exit /b 1
cl /nologo /std:c++17 /O2 /fp:fast /arch:AVX2 /EHsc /MT /W3 /D_CRT_SECURE_NO_WARNINGS /c oe_core.cpp /Fobuild\ || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /W3 /D_CRT_SECURE_NO_WARNINGS gpu_test.cpp oe_gpu.cpp oe_cl.cpp build\oe_core.obj /Fobuild\ /Febuild\gpu_test.exe || exit /b 1
echo Built build\gpu_test.exe
