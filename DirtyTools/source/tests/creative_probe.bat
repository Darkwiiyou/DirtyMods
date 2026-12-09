@echo off
setlocal
cd /d "%~dp0.."
call tools\vsenv.bat || exit /b 1
if not exist build mkdir build
cl /nologo /O2 /MT /EHsc /std:c++20 /DNOMINMAX /LD tests\creative_probe.cpp /Fobuild\creative_probe.obj /Fe:build\creative_probe.dll
exit /b %errorlevel%
