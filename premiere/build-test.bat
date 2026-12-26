@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist "%~dp0build" mkdir "%~dp0build"
cl /nologo /std:c++17 /O2 /fp:fast /arch:AVX2 /EHsc /MT /W3 /D_CRT_SECURE_NO_WARNINGS "%~dp0oe_core.cpp" "%~dp0test.cpp" /Fo"%~dp0build\\" /Fe"%~dp0build\oe_test.exe"
cl /nologo /std:c++17 /O2 /fp:fast /arch:AVX2 /EHsc /MT /W3 /D_CRT_SECURE_NO_WARNINGS "%~dp0camera_test.cpp" /Fo"%~dp0build\\" /Fe"%~dp0build\camera_test.exe"
