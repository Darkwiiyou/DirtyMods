@echo off
setlocal
if "%~1"=="" exit /b 2
set "game_image=%~f1"
cd /d "%~dp0.."
call tools\vsenv.bat || exit /b 2
if not exist build\scene mkdir build\scene
cl /nologo /O2 /EHsc /std:c++20 /DDIRTYTOOLS_OFFLINE_CHECK /DDT_PREVIEW src\build.cpp src\game.cpp tests\scene_test.cpp /Fobuild\scene\ /Fe:build\scene\scene_test.exe || exit /b 2
build\scene\scene_test.exe "%game_image%"
exit /b %errorlevel%
