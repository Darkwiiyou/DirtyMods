#pragma once
#include "imgui.h"
namespace menu {
    enum class MouseMode { Closed, Cursor, Camera };
    MouseMode Mouse();
    void ReleaseCameraMouse();
    void FreelookHint();
    bool Visible();
    void Toggle();
    void Close();
    void Back();          // Escape: leave the tool, or close the main menu
    bool DeselectTools();
    bool ToolPointer();   // world input is clear of menu windows and menu drags
    ImVec2 ToolMouse();    // fixed screen point during freelook
    void Style();
    void Tick();          // every frame
    void Shutdown();      // on unload: every feature restores what it changed
    bool WantsOverlay();  // HUD, labels, crosshair or a pop-up need drawing while the menu is hidden
    void Draw();          // between ImGui::NewFrame and ImGui::Render: overlays, then the window if visible
    void ResetAll();      // every cheat off, every multiplier back to x1 (display settings are kept)
    float Scale();        // menu and HUD size, 0.8 .. 2 (setting "menu.scale")
    void SetTab(int tab); // which tab is showing
    int PageCount(int tab);            // the features of a tab: each is one page
    void SetPage(int tab, int page);   // which of them is showing
    const char* PageName(int tab, int page);
}
