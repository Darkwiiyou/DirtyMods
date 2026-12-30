@echo off
setlocal
set "ground_fixture=%~f1"
cd /d "%~dp0.."
call tools\vsenv.bat || exit /b 1
if not exist build mkdir build
cl /nologo /O2 /EHsc /std:c++20 /DNOMINMAX tests\settings_test.cpp src\settings.cpp /Fobuild\ /Fe:build\settings_test.exe || exit /b 1
build\settings_test.exe || exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /DNOMINMAX tests\multiplayer_test.cpp /Fobuild\multiplayer_test.obj /Fe:build\multiplayer_test.exe || exit /b 1
build\multiplayer_test.exe || exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Ithird_party\imgui tests\player_test.cpp /Fobuild\player_test.obj /Fe:build\player_test.exe || exit /b 1
build\player_test.exe || exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Ithird_party\imgui tests\earthworks_test.cpp third_party\puff\puff.c /Fobuild\ /Fe:build\earthworks_test.exe || exit /b 1
if defined ground_fixture (
    build\earthworks_test.exe "%ground_fixture%"
) else (
    build\earthworks_test.exe
)
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /DNOMINMAX tests\rock_test.cpp /Fobuild\rock_test.obj /Fe:build\rock_test.exe || exit /b 1
build\rock_test.exe || exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /DNOMINMAX tests\creative_test.cpp /Fobuild\creative_test.obj /Fe:build\creative_test.exe || exit /b 1
build\creative_test.exe || exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Ithird_party\imgui tests\fly_test.cpp /Fobuild\fly_test.obj /Fe:build\fly_test.exe || exit /b 1
build\fly_test.exe || exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Ithird_party\imgui tests\vehicle_test.cpp /Fobuild\vehicle_test.obj /Fe:build\vehicle_test.exe || exit /b 1
build\vehicle_test.exe || exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Ithird_party\imgui tests\loadout_test.cpp /Fobuild\loadout_test.obj /Fe:build\loadout_test.exe || exit /b 1
build\loadout_test.exe
exit /b %errorlevel%
