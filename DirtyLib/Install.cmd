@echo off
setlocal
set "PSModulePath=%SystemRoot%\System32\WindowsPowerShell\v1.0\Modules;%PSModulePath%"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install-DirtyLib.ps1" %*
set "installResult=%errorlevel%"
if not "%installResult%"=="0" pause
exit /b %installResult%
