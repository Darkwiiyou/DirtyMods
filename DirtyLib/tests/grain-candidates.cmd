@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
pushd "%~dp0.."
if not exist build mkdir build
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX /arch:AVX2 tests\grain_candidates.cpp /Fobuild\grain_candidates.obj /Febuild\grain_candidates.exe || exit /b 1
build\grain_candidates.exe || exit /b 1
popd
