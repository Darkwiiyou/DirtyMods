@echo off
setlocal
pushd "%~dp0.."
if not exist build mkdir build
set "INCLUDE=%CD%\shared;%INCLUDE%"
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\terrain.cpp /Fobuild\terrain.obj /Febuild\terrain.exe || exit /b 1
if exist tests\valley-ground-32x32.bin (
    build\terrain.exe tests\valley-ground-32x32.bin
) else (
    build\terrain.exe
)
if errorlevel 1 exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\terrain_api.cpp /Fobuild\terrain_api.obj /Febuild\terrain_api.exe || exit /b 1
build\terrain_api.exe || exit /b 1
popd
