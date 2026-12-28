@echo off
setlocal
call "%~dp0..\DirtyTools\source\tools\vsenv.bat" || exit /b 1
set "out=%TEMP%\DirtyMods-session-scan"
if not exist "%out%" mkdir "%out%" || exit /b 1
for %%B in (27535554 27700264) do (
    call :check DirtyTools %%B || exit /b 1
    call :check DirtyLib %%B || exit /b 1
)
exit /b 0

:check
echo Checking %1 on build %2
set "flags=/DTEST_BUILD=%2"
if "%1"=="DirtyLib" set "flags=%flags% /DTEST_LIB /DDIRTYLIB_%2"
cl.exe /nologo /O2 /EHsc /std:c++20 /DNOMINMAX %flags% "%~dp0session_scan.cpp" /Fo"%out%\%1-%2.obj" /Fe"%out%\%1-%2.exe" /link user32.lib || exit /b 1
"%out%\%1-%2.exe"
exit /b %errorlevel%
