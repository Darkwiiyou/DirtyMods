// Exercise menu::Tick and the visible hint with a loaded site and flight off.
#include <windows.h>
#include <cassert>
#include <string>
static int heldKey;
static bool focused=true;
static uintptr_t site=1;
static SHORT sampledKey(int vk) { return vk==heldKey ? SHORT(0x8000) : 0; }
static DWORD focusOwner(HWND,DWORD* pid) { *pid=focused ? GetCurrentProcessId() : 0; return 1; }
static BOOL testClip(const RECT*) { return TRUE; }
#define GetAsyncKeyState sampledKey
#define GetWindowThreadProcessId focusOwner
#define ClipCursor testClip
#include "../src/keys.cpp"
#include "../src/menu.cpp"
#include "imgui_internal.h"

namespace creative { bool CanvasActive() { return false; } bool DrawCanvas() { return false; } }
namespace rocks { bool CanvasActive() { return false; } bool DrawCanvas() { return false; } }
namespace earth { bool BrushCanvasActive() { return false; } bool DrawBrushCanvas() { return false; } }
void Log(const char*,...) {}
namespace game {
    bool CopyIn(uintptr_t,void*,size_t) { return false; }
    bool Ready() { return true; }
    bool PreviewMode() { return false; }
    const char* Status() { return "Test site"; }
    const char* BuildName() { return "Test build"; }
    const Build& B() { static Build profile{}; return profile; }
    void Update() {}
    uintptr_t Session() { return site; }
}
namespace settings {
    float F(const char*,float def) { return def; }
    bool B(const char*,bool def) { return def; }
    void Set(const char*,bool) {}
    void Set(const char*,float) {}
    void Flush() {}
}
using Mode=menu::MouseMode;
static void tick(int vk,Mode expected) {
    heldKey=vk;
    menu::Tick();
    assert(menu::Mouse()==expected);
}
static void hint(const char* expected) {
    ImGui::NewFrame();
    ImGui::LogToBuffer();
    menu::Draw();
    const char* text=ImGui::GetCurrentContext()->LogBuffer.c_str();
    assert(std::string(text).find(expected)!=std::string::npos);
    ImGui::LogFinish();
    ImGui::Render();
}
int main() {
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr; io.DisplaySize={960,540};
    unsigned char* pixels; int w,h;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    tick(VK_OEM_3,Mode::Closed);
    menu::Toggle();
    tick(VK_OEM_3,Mode::Cursor);  // opening the menu while already holding it
    hint("Press for freelook");
    tick(0,Mode::Cursor);
    tick(VK_OEM_3,Mode::Camera);
    tick(VK_OEM_3,Mode::Camera);
    hint("Freelook on - return to cursor");
    tick(0,Mode::Camera);
    tick(VK_OEM_3,Mode::Cursor);
    keys::Set(keys::FlyMouse,VK_F7);
    tick(0,Mode::Cursor);
    tick(VK_OEM_3,Mode::Cursor);
    tick(VK_F7,Mode::Camera);
    focused=false; tick(0,Mode::Cursor);
    focused=true; io.WantTextInput=true; tick(VK_F7,Mode::Cursor);
    io.WantTextInput=false; tick(0,Mode::Cursor);
    keys::Capture(keys::FlyMouse); tick(VK_F7,Mode::Cursor);
    focused=false; keys::CaptureTick(); focused=true;
    tick(0,Mode::Cursor);
    tick(VK_F7,Mode::Camera);
    site=0; tick(0,Mode::Cursor);
    tick(VK_F7,Mode::Cursor);
    site=1; tick(0,Mode::Cursor);
    keys::SetOn(false); tick(VK_F7,Mode::Cursor);
    hint("Enable hotkeys");
    keys::SetOn(true); keys::Set(keys::FlyMouse,0);
    hint("Choose one in Hotkeys");
    menu::Close(); tick(0,Mode::Closed);
    ImGui::DestroyContext();
    puts("On-foot freelook, held/rebound keys, focus, text entry, key capture, site exit and visible mode hints passed.");
}
