@echo off
setlocal
set "PSModulePath=%SystemRoot%\System32\WindowsPowerShell\v1.0\Modules;%PSModulePath%"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install-DirtyTools.ps1" %*
set "result=%errorlevel%"
if not "%result%"=="0" pause
exit /b %result%
