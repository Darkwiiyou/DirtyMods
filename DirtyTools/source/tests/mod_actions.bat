@echo off
setlocal
cd /d "%~dp0.."
call tools\vsenv.bat || exit /b 1
set "fixture=build\mod-actions"
if not exist "%fixture%" mkdir "%fixture%" || exit /b 1
copy /y ..\..\DirtyLib\build\DirtyLib.dll "%fixture%\" >nul || exit /b 1
set "LOCALAPPDATA=%CD%\%fixture%"
cl /nologo /MT /EHsc /std:c++20 /DNOMINMAX /Ithird_party\imgui tests\mod_actions.cpp /Fo"%fixture%\test.obj" /Fe:"%fixture%\test.exe" ^
 build\obj\ui.obj build\obj\keys.obj build\obj\settings.obj build\obj\paths.obj ^
 build\obj\imgui.obj build\obj\imgui_draw.obj build\obj\imgui_tables.obj build\obj\imgui_widgets.obj ^
 /link user32.lib imm32.lib || exit /b 1
"%fixture%\test.exe"
exit /b %errorlevel%
