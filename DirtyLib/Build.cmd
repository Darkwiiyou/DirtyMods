@echo off
setlocal
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
for /f "usebackq tokens=*" %%p in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "DIRTY_VS=%%p"
if not defined DIRTY_VS exit /b 1
call "%DIRTY_VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
pushd "%~dp0"
if not exist build mkdir build
rem Source paths otherwise change anonymous symbols when the ZIP is rebuilt elsewhere.
set "DIRTY_GAME_SRC=shared"
set "DIRTY_CORE=core_27427751"
if not defined DIRTYLIB_STAGING_BUILD if exist compatibility-27700264.json set "DIRTYLIB_STAGING_BUILD=27700264"
if "%DIRTYLIB_STAGING_BUILD%"=="27700264" (
    set "DIRTY_CORE=core_27700264"
    set "CL=%CL% /DDIRTYLIB_27700264"
)
if not defined DIRTYLIB_STAGING_BUILD if exist compatibility-27678834.json set "DIRTYLIB_STAGING_BUILD=27678834"
if "%DIRTYLIB_STAGING_BUILD%"=="27678834" (
    set "DIRTY_CORE=core_27678834"
    set "CL=%CL% /DDIRTYLIB_27678834"
)
if not defined DIRTYLIB_STAGING_BUILD if exist compatibility-27634278.json set "DIRTYLIB_STAGING_BUILD=27634278"
if "%DIRTYLIB_STAGING_BUILD%"=="27634278" (
    set "DIRTY_CORE=core_27634278"
    set "CL=%CL% /DDIRTYLIB_27634278"
)
if not defined DIRTYLIB_STAGING_BUILD if exist compatibility-27601761.json set "DIRTYLIB_STAGING_BUILD=27601761"
if "%DIRTYLIB_STAGING_BUILD%"=="27601761" (
    set "DIRTY_CORE=core_27601761"
    set "CL=%CL% /DDIRTYLIB_27601761"
)
if not defined DIRTYLIB_STAGING_BUILD if exist compatibility-27535554.json set "DIRTYLIB_STAGING_BUILD=27535554"
if "%DIRTYLIB_STAGING_BUILD%"=="27535554" (
    set "DIRTY_CORE=core_27535554"
    set "CL=%CL% /DDIRTYLIB_27535554"
)
if not defined DIRTYLIB_STAGING_BUILD if not exist compatibility-27427751.json if exist compatibility-27397682.json set "DIRTYLIB_STAGING_BUILD=27397682"
if "%DIRTYLIB_STAGING_BUILD%"=="27397682" (
    set "DIRTY_CORE=core_27397682"
    set "CL=%CL% /DDIRTYLIB_27397682"
)
set "INCLUDE=%DIRTY_GAME_SRC%;%INCLUDE%"
cl /nologo /experimental:deterministic /pathmap:"%CD%=DirtyLib" /O2 /MT /EHsc /std:c++17 /DNOMINMAX /c "%DIRTY_GAME_SRC%\game.cpp" "%DIRTY_GAME_SRC%\build.cpp" /Fobuild\ || exit /b 1
set "DIRTY_ENGINE=build\game.obj build\build.obj"
cl /nologo /experimental:deterministic /pathmap:"%CD%=DirtyLib" /O2 /MT /EHsc /std:c++17 /DNOMINMAX /LD src\station.cpp /Fobuild\DirtyLib.obj /Febuild\DirtyLib.dll %DIRTY_ENGINE% /link /Brepro /INCREMENTAL:NO user32.lib advapi32.lib || exit /b 1
dumpbin /nologo /exports build\DirtyLib.dll >build\exports.txt || exit /b 1
if /i "%~1"=="--dll-only" goto built
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\controller.cpp /Fobuild\controller.obj /Febuild\controller.exe /link user32.lib || exit /b 1
build\controller.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX /LD sdk\controller_example.cpp /Fobuild\controller_example.obj /Febuild\ControllerExample.dll /link user32.lib || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX /DDIRTYTOOLS_OFFLINE_CHECK /c "%DIRTY_GAME_SRC%\build.cpp" /Fobuild\core_build.obj || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\%DIRTY_CORE%.cpp /Fobuild\core_profile.obj /Febuild\core_profile.exe build\game.obj build\core_build.obj /link user32.lib advapi32.lib || exit /b 1
if /i "%~1"=="--check-core" (
    build\core_profile.exe "%~2" || exit /b 1
    goto built
)
build\core_profile.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\adapter.cpp /Fobuild\adapter.obj /Febuild\adapter.exe %DIRTY_ENGINE% /link user32.lib advapi32.lib || exit /b 1
build\adapter.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\hooklift.cpp /Fobuild\hooklift.obj /Febuild\hooklift.exe || exit /b 1
build\hooklift.exe || exit /b 1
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
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\runtime_events.cpp /Fobuild\runtime_events.obj /Febuild\runtime_events.exe /link user32.lib || exit /b 1
build\runtime_events.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\machinery.cpp /Fobuild\machinery.obj /Febuild\machinery.exe /link user32.lib || exit /b 1
build\machinery.exe || exit /b 1
call tests\run-terrain.cmd || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\materials.cpp /Fobuild\materials.obj /Febuild\materials.exe || exit /b 1
build\materials.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\material_api.cpp /Fobuild\material_api.obj /Febuild\material_api.exe || exit /b 1
build\material_api.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\diagnostics.cpp /Fobuild\diagnostics.obj /Febuild\diagnostics.exe || exit /b 1
build\diagnostics.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\discharge.cpp /Fobuild\discharge.obj /Febuild\discharge.exe || exit /b 1
build\discharge.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\family_dispatch.cpp /Fobuild\family_dispatch.obj /Febuild\family_dispatch.exe || exit /b 1
build\family_dispatch.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\machine_offers.cpp /Fobuild\machine_offers.obj /Febuild\machine_offers.exe %DIRTY_ENGINE% /link user32.lib advapi32.lib || exit /b 1
build\machine_offers.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\simulation.cpp /Fobuild\simulation.obj /Febuild\simulation.exe %DIRTY_ENGINE% /link user32.lib advapi32.lib || exit /b 1
build\simulation.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\simulation_controller.cpp /Fobuild\simulation_controller.obj /Febuild\simulation_controller.exe || exit /b 1
build\simulation_controller.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX /c sdk\simulation_example.cpp /Fobuild\simulation_example.obj || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++17 /DNOMINMAX tests\reconcile.cpp /Fobuild\reconcile.obj /Febuild\reconcile.exe %DIRTY_ENGINE% /link user32.lib advapi32.lib || exit /b 1
build\reconcile.exe || exit /b 1
:built
popd


