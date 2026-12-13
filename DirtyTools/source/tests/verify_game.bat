@echo off
setlocal
if "%~1"=="" (
    echo Usage: verify_game.bat "path to dirttown.exe"
    exit /b 2
)
set "game_image=%~f1"
cd /d "%~dp0.."
call tools\vsenv.bat || exit /b 2
if not exist build\verify mkdir build\verify
cl /nologo /O2 /EHsc /std:c++20 /DDIRTYTOOLS_OFFLINE_CHECK /DDT_PREVIEW /DNOMINMAX src\build.cpp src\game.cpp tests\verify_game.cpp /Fobuild\verify\ /Fe:build\verify\verify_game.exe || exit /b 2
build\verify\verify_game.exe "%game_image%"
exit /b %errorlevel%
