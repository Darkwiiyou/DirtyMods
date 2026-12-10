@echo off
setlocal
cd /d "%~dp0.."
if not exist build\obj\keys.obj call build.bat || exit /b 1
call tools\vsenv.bat || exit /b 1
cl /nologo /MT /EHsc /std:c++20 /DNOMINMAX /Ithird_party\imgui tests\hud_layout_test.cpp /Fobuild\hud_layout_test.obj /Fe:build\hud_layout_test.exe build\obj\ui.obj build\obj\keys.obj build\obj\imgui.obj build\obj\imgui_draw.obj build\obj\imgui_tables.obj build\obj\imgui_widgets.obj /link user32.lib imm32.lib || exit /b 1
build\hud_layout_test.exe || exit /b 1
cl /nologo /O2 /MT /EHsc /std:c++20 /DNOMINMAX /Ithird_party\imgui tests\freelook_test.cpp /Fobuild\freelook_test.obj /Fe:build\freelook_test.exe build\obj\paths.obj build\obj\ui.obj build\obj\imgui.obj build\obj\imgui_draw.obj build\obj\imgui_tables.obj build\obj\imgui_widgets.obj /link /OPT:REF user32.lib imm32.lib || exit /b 1
build\freelook_test.exe
exit /b %errorlevel%
