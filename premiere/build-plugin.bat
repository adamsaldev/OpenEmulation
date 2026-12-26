@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || exit /b 1
cd /d "%~dp0"
rem Long folder paths break the compiler (260 character limit): set AESDK to a copy of the SDK Examples folder somewhere short.
if defined AESDK (set "SDK=%AESDK%") else (set "SDK=%~dp0sdk\AfterEffectsSDK\Examples")
if not exist "%SDK%\Headers\AE_Effect.h" echo Put the After Effects SDK in premiere\sdk first. & exit /b 1
if not defined PRSDK echo Set PRSDK to the Examples folder of the Premiere Pro C++ SDK. & exit /b 1
if not exist oe_gpu_ptx.generated.h echo Run build-gpu.bat first. & exit /b 1
if not exist build mkdir build
set INC=/I "%SDK%\Headers" /I "%SDK%\Headers\SP" /I "%SDK%\Headers\Win" /I "%SDK%\Resources" /I "%SDK%\Util"
set DEF=/DMSWindows /DWIN32 /D_WINDOWS /D_CRT_SECURE_NO_WARNINGS
cl /nologo /I "%SDK%\Headers" /EP OpenEmulationPiPL.r > build\pipl.rr || exit /b 1
"%SDK%\Resources\PiPLtool.exe" build\pipl.rr build\pipl.rrc || exit /b 1
cl /nologo /DMSWindows /EP build\pipl.rrc > build\pipl.rc || exit /b 1
rc /nologo /fo build\pipl.res build\pipl.rc || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /W3 /D_CRT_SECURE_NO_WARNINGS /DPRWIN_ENV /DMSWindows /I "%PRSDK%\Headers" /I "%SDK%\Headers\SP" /I "%SDK%\Headers" /c OpenEmulationGPU.cpp oe_gpu.cpp oe_cl.cpp /Fobuild\ || exit /b 1
cl /nologo /std:c++17 /O2 /fp:fast /arch:AVX2 /EHsc /MT /W3 /LD %DEF% %INC% OpenEmulation.cpp oe_core.cpp build\OpenEmulationGPU.obj build\oe_gpu.obj build\oe_cl.obj "%SDK%\Util\AEFX_SuiteHelper.c" build\pipl.res /Fobuild\ /Febuild\OpenEmulation.aex /link /IMPLIB:build\OpenEmulation.lib || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /W3 %DEF% %INC% host_test.cpp /Fobuild\ /Febuild\host_test.exe || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /W3 /D_CRT_SECURE_NO_WARNINGS /DPRWIN_ENV /DMSWindows /I "%PRSDK%\Headers" /I "%SDK%\Headers\SP" /I "%SDK%\Headers" gpu_host_test.cpp build\oe_core.obj /Fobuild\ /Febuild\gpu_host_test.exe || exit /b 1
echo Built build\OpenEmulation.aex
