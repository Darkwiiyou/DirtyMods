@echo off
setlocal
call "%~dp0..\DirtyTools\source\tools\vsenv.bat" || exit /b 1
set "out=%TEMP%\DirtyMods-session-scan"
if not exist "%out%" mkdir "%out%" || exit /b 1
for %%M in (lib tools) do (
    call :check %%M || exit /b 1
)
exit /b 0

:check
set "flags="
if "%1"=="lib" set "flags=/DTEST_LIB"
cl.exe /nologo /O2 /EHsc /std:c++20 /DNOMINMAX %flags% "%~dp0session_scan.cpp" /Fo"%out%\%1.obj" /Fe"%out%\%1.exe" /link user32.lib || exit /b 1
"%out%\%1.exe"
exit /b %errorlevel%
