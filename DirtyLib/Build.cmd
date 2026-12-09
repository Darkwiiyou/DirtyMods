@echo off
setlocal
for /f "usebackq tokens=*" %%p in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "DIRTY_VS=%%p"
if not defined DIRTY_VS exit /b 1
call "%DIRTY_VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
pushd "%~dp0"
if not exist build mkdir build
set "DIRTY_GAME_SRC=shared"
set "INCLUDE=%DIRTY_GAME_SRC%;%INCLUDE%"
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX /c "%DIRTY_GAME_SRC%\game.cpp" "%DIRTY_GAME_SRC%\build.cpp" /Fobuild\ || exit /b 1
set "DIRTY_ENGINE=build\game.obj build\build.obj"
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX /LD src\station.cpp /Fobuild\DirtyLib.obj /Febuild\DirtyLib.dll %DIRTY_ENGINE% /link user32.lib advapi32.lib || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\adapter.cpp /Fobuild\adapter.obj /Febuild\adapter.exe %DIRTY_ENGINE% /link user32.lib advapi32.lib || exit /b 1
build\adapter.exe || exit /b 1
(
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\grade.cpp /Fobuild\grade.obj /Febuild\grade.exe %DIRTY_ENGINE% /link user32.lib advapi32.lib || exit /b 1
build\grade.exe || exit /b 1
)
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\dt10_tracks.cpp /Fobuild\dt10_tracks.obj /Febuild\dt10_tracks.exe %DIRTY_ENGINE% /link user32.lib advapi32.lib || exit /b 1
build\dt10_tracks.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 tests\clients.cpp /Fobuild\clients.obj /Febuild\clients.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /LD /DDIRTYLIB_NATIVE_CLIENT_TEST tests\clients.cpp /Fobuild\native_clients.obj /Febuild\native_clients.dll || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\vehicle_instances.cpp /Fobuild\vehicle_instances.obj /Febuild\vehicle_instances.exe /link user32.lib advapi32.lib || exit /b 1
build\vehicle_instances.exe || exit /b 1
call tests\run-terrain.cmd || exit /b 1
popd


