@echo off
setlocal
set "PSModulePath=%SystemRoot%\System32\WindowsPowerShell\v1.0\Modules;%PSModulePath%"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Releases\Install-Both.ps1" %*
set "result=%errorlevel%"
if "%~1"=="" pause
exit /b %result%
