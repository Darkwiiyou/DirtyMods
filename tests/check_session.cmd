@echo off
setlocal
call "%~dp0..\DirtyTools\source\tools\vsenv.bat" || exit /b 1
set "out=%TEMP%\DirtyMods-session-scan"
if not exist "%out%" mkdir "%out%" || exit /b 1
for %%M in (lib tools counted libcounted preview libpreview dec23 libdec23 staging5 libstaging5 dec26 libdec26) do (
    call :check %%M || exit /b 1
)
exit /b 0

:check
set "flags="
if "%1"=="counted" set "flags=/DTEST_COUNTED"
if "%1"=="lib" set "flags=/DTEST_LIB"
if "%1"=="preview" set "flags=/DTEST_COUNTED /DTEST_PREVIEW"
if "%1"=="libpreview" set "flags=/DTEST_LIB /DTEST_COUNTED /DDIRTYLIB_27601761"
if "%1"=="dec23" set "flags=/DTEST_COUNTED /DTEST_DEC23"
if "%1"=="libdec23" set "flags=/DTEST_LIB /DTEST_COUNTED /DDIRTYLIB_27634278"
if "%1"=="staging5" set "flags=/DTEST_COUNTED /DTEST_STAGING5"
if "%1"=="libstaging5" set "flags=/DTEST_LIB /DTEST_COUNTED /DDIRTYLIB_27678834"
if "%1"=="dec26" set "flags=/DTEST_COUNTED /DTEST_DEC26"
if "%1"=="libdec26" set "flags=/DTEST_LIB /DTEST_COUNTED /DDIRTYLIB_27700264"
if "%1"=="libcounted" set "flags=/DTEST_LIB /DTEST_COUNTED /DDIRTYLIB_27535554"
cl.exe /nologo /O2 /EHsc /std:c++20 /DNOMINMAX %flags% "%~dp0session_scan.cpp" /Fo"%out%\%1.obj" /Fe"%out%\%1.exe" /link user32.lib || exit /b 1
"%out%\%1.exe"
exit /b %errorlevel%
