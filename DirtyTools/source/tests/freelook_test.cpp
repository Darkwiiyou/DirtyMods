// Exercise menu::Tick and the visible hint with a loaded site and flight off.
#include <windows.h>
#include <cassert>
#include <string>
static int heldKey, secondKey;
static bool focused=true;
static uintptr_t site=1;
static float testScale=1;
static bool longPage=false;
static int activeBadges=0;
static float badgeY=0;
static float pageBottom=0;
static SHORT sampledKey(int vk) { return vk==heldKey || vk==secondKey ? SHORT(0x8000) : 0; }
static DWORD focusOwner(HWND,DWORD* pid) { *pid=focused ? GetCurrentProcessId() : 0; return 1; }
static BOOL testClip(const RECT*) { return TRUE; }
#define GetAsyncKeyState sampledKey
#define GetWindowThreadProcessId focusOwner
#define ClipCursor testClip
#include "../src/keys.cpp"
#include "../src/menu.cpp"
#include "../src/overlay_input.h"
#include "imgui_internal.h"

static ImVec2 testButtonPoint;
static int canvas;
namespace creative {
    void SetCategory(int) {}
    bool CanvasActive() { return canvas==1; }
    bool BackFromCanvas() { if (!CanvasActive()) return false; canvas=0; return true; }
    bool DrawCanvas() { return CanvasActive(); }
    void DrawToolControls() {}
}
namespace rocks {
    bool CanvasActive() { return canvas==2; }
    bool BackFromCanvas() { if (!CanvasActive()) return false; canvas=0; return true; }
    bool DrawCanvas() { return CanvasActive(); }
    void DrawToolControls() {}
}
namespace earth {
    bool BrushCanvasActive() { return canvas==3; }
    bool BackFromCanvas() { if (!BrushCanvasActive()) return false; canvas=0; return true; }
    bool DrawBrushCanvas() { return BrushCanvasActive(); }
    void DrawToolControls() {}
}
void Log(const char*,...) {}
namespace game {
    bool CopyIn(uintptr_t,void*,size_t) { return false; }
    bool Known() { return true; }
    bool Ready() { return true; }
    bool PreviewMode() { return false; }
    const char* Status() { return "Test site"; }
    const char* BuildName() { return "Test build"; }
    const Build& B() { static Build profile{}; return profile; }
    void Update() {}
    uintptr_t Session() { return site; }
}
namespace mp {
    void update() {}
    const char* status() { return "Test site"; }
}
namespace settings {
    int I(const char*,int def) { return def; }
    float F(const char* key,float def) { return !std::strcmp(key,"menu.scale") ? testScale : def; }
    bool B(const char*,bool def) { return def; }
    void Set(const char*,bool) {}
    void Set(const char*,float) {}
    void Flush() {}
}
struct TestPage : Feature {
    const char* Name() override { return "Test page"; }
    const char* Tab() override { return "Earthworks"; }
    void Draw() override {
        pageBottom=ImGui::GetWindowPos().y+ImGui::GetWindowSize().y;
        ImGui::TextUnformatted("Page content");
        ImGui::Button("Test control");
        const auto a=ImGui::GetItemRectMin(), b=ImGui::GetItemRectMax();
        testButtonPoint={std::floor((a.x+b.x)*0.5f),std::floor((a.y+b.y)*0.5f)};
        if (longPage) ImGui::Dummy({1,2000});
    }
};
REGISTER_FEATURE(TestPage);
struct TestBadge : Feature {
    int index=0;
    const char* Name() override { return "Status test"; }
    bool HasPage() override { return false; }
    void Draw() override {}
    bool Badge(char* out,size_t size) override {
        const char* names[]={"FLY","TIME x4","TRUCKS+","SHOP+ FREE","LOCK $","HYDRAULICS+","CHAINS+",
                             "WEATHER","SKY","BLASTING+","BIKE+","PLAYER+","ENGINE+","ECONOMY+"};
        if (index>=activeBadges) return false;
        badgeY=ImGui::GetCursorScreenPos().y;
        std::snprintf(out,size,"%s",names[index]);
        return true;
    }
};
using Mode=menu::MouseMode;
static void tick(int vk,Mode expected,int other=0) {
    heldKey=vk; secondKey=other;
    menu::Tick();
    assert(menu::Mouse()==expected);
}
static void hint(const char* expected) {
    ImGui::NewFrame();
    ImGui::LogToBuffer();
    menu::Draw();
    const char* text=ImGui::GetCurrentContext()->LogBuffer.c_str();
    const std::string logged=text;
    assert(logged.find(expected)!=std::string::npos);
    assert(logged.find(expected)>logged.find("puts it away"));
    assert(logged.find(expected)>logged.find("Page content"));
    if (activeBadges) assert(badgeY>=pageBottom);
    auto window=ImGui::FindWindowByName("##trainer");
    if (window->DC.CursorMaxPos.y>window->Pos.y+window->Size.y-window->WindowPadding.y+1)
        std::fprintf(stderr,"Footer overflow: display %.0fx%.0f, scale %.2f, tall %d, frame %d, bottom %.1f, limit %.1f, window %.1f, page %.1f, chrome %.1f\n",
            ImGui::GetIO().DisplaySize.x,ImGui::GetIO().DisplaySize.y,testScale,longPage,ImGui::GetFrameCount(),
            window->DC.CursorMaxPos.y,window->Pos.y+window->Size.y-window->WindowPadding.y,window->Size.y,g_pageH,g_chromeH);
    assert(window->DC.CursorMaxPos.y<=window->Pos.y+window->Size.y-window->WindowPadding.y+1);
    ImGui::LogFinish();
    ImGui::Render();
}

static void gameInput() {
    for (auto mode : {Mode::Cursor,Mode::Camera}) {
        for (UINT message : {WM_KEYDOWN,WM_SYSKEYDOWN,WM_CHAR,WM_SYSCHAR,WM_INPUT}) {
            assert(!overlay_input::BlockMessage(message,mode,false));
            assert(overlay_input::BlockMessage(message,mode,true));
        }
        for (UINT message : {WM_KEYUP,WM_SYSKEYUP,WM_LBUTTONUP,WM_RBUTTONUP,WM_MBUTTONUP,WM_XBUTTONUP})
            assert(!overlay_input::BlockMessage(message,mode,true));
        for (UINT message : {WM_LBUTTONDOWN,WM_RBUTTONDOWN,WM_MOUSEWHEEL})
            assert(overlay_input::BlockMessage(message,mode,false));
        for (UINT message : {WM_LBUTTONDOWN,WM_LBUTTONUP,WM_MOUSEWHEEL,WM_KEYDOWN,WM_KEYUP,WM_KILLFOCUS})
            assert(overlay_input::SendToOverlay(message,mode,false));
        for (UINT message : {WM_MOUSEMOVE,WM_NCMOUSEMOVE,WM_MOUSELEAVE,WM_NCMOUSELEAVE,WM_SETCURSOR})
            assert(overlay_input::SendToOverlay(message,mode,false)==(mode==Mode::Cursor));
        assert(!overlay_input::SendToOverlay(WM_RBUTTONDOWN,mode,true));
        RAWINPUT raw{};
        raw.header.dwType=RIM_TYPEMOUSE;
        raw.data.mouse.lLastX=17; raw.data.mouse.lLastY=-9;
        raw.data.mouse.usButtonFlags=RI_MOUSE_RIGHT_BUTTON_DOWN|RI_MOUSE_LEFT_BUTTON_UP|RI_MOUSE_WHEEL;
        raw.data.mouse.usButtonData=120;
        overlay_input::FilterMouse(&raw,mode);
        assert(raw.data.mouse.lLastX==(mode==Mode::Camera?17:0));
        assert(raw.data.mouse.lLastY==(mode==Mode::Camera?-9:0));
        assert(raw.data.mouse.usButtonFlags==RI_MOUSE_LEFT_BUTTON_UP && raw.data.mouse.usButtonData==0);
        raw.data.mouse.usFlags=MOUSE_MOVE_ABSOLUTE;
        raw.data.mouse.lLastX=1234;
        overlay_input::FilterMouse(&raw,mode);
        assert(raw.data.mouse.lLastX==1234);
        raw.header.dwType=RIM_TYPEKEYBOARD;
        raw.data.keyboard.VKey='W';
        auto original=raw;
        overlay_input::FilterMouse(&raw,mode);
        assert(!std::memcmp(&raw,&original,sizeof raw));
    }
    assert(overlay_input::PressedMouseKey(WM_RBUTTONDOWN,0)==VK_RBUTTON);
    overlay_input::EscapePress escape;
    bool back;
    for (canvas=1;canvas<=3;) {
        const int tool=canvas;
        assert(escape.Handle(WM_KEYDOWN,VK_ESCAPE,0,true,back) && back);
        menu::Back(); tick(0,Mode::Cursor); assert(!canvas);
        assert(escape.Handle(WM_KEYDOWN,VK_ESCAPE,LPARAM(1)<<30,true,back) && !back);
        assert(escape.Handle(WM_KEYUP,VK_ESCAPE,0,true,back) && !back);
        canvas=tool+1;
    }
    canvas=0;
    assert(escape.Handle(WM_KEYDOWN,VK_ESCAPE,0,true,back) && back);
    menu::Back(); tick(0,Mode::Closed);
    assert(escape.Handle(WM_KEYDOWN,VK_ESCAPE,LPARAM(1)<<30,false,back) && !back);
    assert(escape.Handle(WM_KEYUP,VK_ESCAPE,0,false,back));
    assert(!escape.Handle(WM_KEYDOWN,VK_ESCAPE,0,false,back));
    assert(escape.Handle(WM_KEYDOWN,VK_ESCAPE,0,true,back));
    escape.Handle(WM_KILLFOCUS,0,0,true,back);
    assert(!escape.Handle(WM_KEYUP,VK_ESCAPE,0,false,back));
}

static void toolInput() {
    auto& io=ImGui::GetIO();
    canvas=3;
    int step=0;
    auto frame=[&](ImVec2 osMouse,bool down,bool allowed,ImVec2 point) {
        ++step;
        if (menu::Mouse()==Mode::Camera) io.ConfigFlags|=ImGuiConfigFlags_NoMouse;
        else io.ConfigFlags&=~ImGuiConfigFlags_NoMouse;
        io.AddMousePosEvent(osMouse.x,osMouse.y);
        io.AddMouseButtonEvent(0,down);
        ImGui::NewFrame();
        menu::Draw();
        const auto actual=menu::ToolMouse();
        if (actual.x!=point.x || actual.y!=point.y || menu::ToolPointer()!=allowed || canvas!=3)
            std::fprintf(stderr,"Tool input step %d: mode %d, pointer %d expected %d, tool %d, point %.0f %.0f, mouse %.0f %.0f, down %d, clicked %d, owned %d, active %d, blocked press %d, menu %.0f %.0f..%.0f %.0f\n",
                step,int(menu::Mouse()),menu::ToolPointer(),allowed,canvas,actual.x,actual.y,io.MousePos.x,io.MousePos.y,
                io.MouseDown[0],io.MouseClicked[0],io.MouseDownOwned[0],ImGui::IsAnyItemActive(),g_blockToolPress,
                g_menuMin.x,g_menuMin.y,g_menuMax.x,g_menuMax.y);
        assert(actual.x==point.x && actual.y==point.y);
        assert(menu::ToolPointer()==allowed && canvas==3);
        ImGui::Render();
    };
    const ImVec2 outside{850,440}, moved{300,270};
    tick(0,Mode::Cursor);
    for (int frame=0;frame<2;++frame) {
        io.AddMousePosEvent(outside.x,outside.y);
        ImGui::NewFrame(); menu::Draw(); ImGui::Render();
    }
    frame(outside,false,true,outside);
    frame(outside,false,true,outside);
    const ImVec2 inside=testButtonPoint;
    tick(VK_RBUTTON,Mode::Camera);
    frame(moved,false,true,outside);
    tick(VK_RBUTTON,Mode::Camera,VK_LBUTTON);
    frame(moved,true,true,outside);
    assert(io.MouseClicked[0] && io.MouseDown[0]);
    tick(VK_LBUTTON,Mode::Cursor); // Release freelook while painting.
    frame(outside,true,true,outside);
    tick(0,Mode::Cursor);
    frame(outside,false,true,outside);
    tick(VK_OEM_3,Mode::Camera);
    frame(inside,false,true,outside);
    tick(0,Mode::Camera);
    tick(VK_RBUTTON,Mode::Cursor); // The held opposite mode restores the cursor.
    frame(outside,false,true,outside);
    tick(0,Mode::Camera);
    frame(moved,false,true,outside);
    tick(VK_OEM_3,Mode::Cursor);
    frame(inside,false,false,inside);
    frame(inside,false,false,inside);
    tick(0,Mode::Cursor);
    tick(VK_LBUTTON,Mode::Cursor);
    frame(inside,true,false,inside);
    frame(outside,true,false,outside); // Dragging off the menu stays blocked.
    tick(VK_RBUTTON,Mode::Camera,VK_LBUTTON);
    frame(moved,true,false,outside); // Switching mode cannot turn that drag into a tool press.
    tick(VK_RBUTTON,Mode::Camera);
    frame(moved,false,true,outside);
    tick(0,Mode::Cursor);
    frame(inside,false,false,inside);
    tick(VK_RBUTTON,Mode::Camera);
    frame(outside,false,false,inside); // A frozen point over the menu cannot use a tool.
    tick(VK_RBUTTON,Mode::Camera,VK_LBUTTON);
    frame(outside,true,false,inside);
    tick(0,Mode::Cursor);
    frame(inside,false,false,inside);
    canvas=0;
}
int main() {
    ImGui::CreateContext();
    for (int tool : {1,2}) {
        menu::SetTab(5);
        canvas=tool;
        menu::SetTab(5);
        assert(canvas==tool);
        menu::SetTab(0);
        assert(!canvas);
    }
    TestBadge badges[14];
    for (int i=0;i<14;++i) { badges[i].index=i; FeatureRegistrar registration(&badges[i]); }
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr; io.DisplaySize={960,540};
    menu::Style();
    unsigned char* pixels; int w,h;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    assert(keys::Vk(keys::FlyMouse)==VK_OEM_3 && keys::Vk(keys::LookHold)==VK_RBUTTON);
    assert(!std::strcmp(keys::Name(keys::Menu),"F6"));
    heldKey=VK_F6;
    assert(keys::Pressed(keys::Menu)); // Ctrl is not held.
    assert(!keys::Pressed(keys::Menu));
    heldKey=0; assert(!keys::Pressed(keys::Menu));
    keys::Set(keys::Menu,VK_F8);
    assert(!std::strcmp(keys::Name(keys::Menu),"F8"));
    heldKey=0; assert(!keys::Pressed(keys::Menu));
    heldKey=VK_F8; assert(keys::Pressed(keys::Menu));
    keys::Set(keys::Menu,VK_F6);
    tick(VK_RBUTTON,Mode::Closed);
    menu::Toggle();
    tick(VK_RBUTTON,Mode::Cursor); // A hold that began before opening stays inactive.
    hint("Hold for freelook");
    tick(0,Mode::Cursor);
    tick(VK_RBUTTON,Mode::Camera);
    tick(VK_RBUTTON,Mode::Camera);
    hint("Release to return");
    tick(0,Mode::Cursor);
    tick(VK_OEM_3,Mode::Camera);
    tick(0,Mode::Camera); // Tilde keeps the chosen mode after release.
    hint("Hold for cursor");
    tick(VK_RBUTTON,Mode::Cursor);
    tick(0,Mode::Camera);
    tick(VK_OEM_3,Mode::Cursor);
    tick(0,Mode::Cursor);
    tick(VK_RBUTTON,Mode::Camera);
    tick(VK_RBUTTON,Mode::Cursor,VK_OEM_3); // Toggle during a hold.
    tick(0,Mode::Camera);
    tick(VK_OEM_3,Mode::Cursor);
    tick(0,Mode::Cursor);
    keys::Set(keys::FlyMouse,VK_F7);
    tick(0,Mode::Cursor);
    tick(VK_OEM_3,Mode::Cursor);
    tick(VK_F7,Mode::Camera);
    tick(0,Mode::Camera);
    io.WantTextInput=true; tick(0,Mode::Cursor);
    io.WantTextInput=false; tick(0,Mode::Camera);
    focused=false; tick(VK_F7,Mode::Cursor);
    focused=true; tick(VK_F7,Mode::Cursor);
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
    keys::SetOn(true); keys::Set(keys::FlyMouse,0); keys::Set(keys::LookHold,0);
    hint("Choose mouse keys in Hotkeys");
    heldKey=0; keys::Capture(keys::LookHold);
    heldKey=VK_RBUTTON; keys::CaptureTick();
    assert(keys::Capturing()<0 && keys::Vk(keys::LookHold)==VK_RBUTTON);
    tick(0,Mode::Cursor);
    keys::Set(keys::FlyMouse,VK_OEM_3);
    keys::Set(keys::LookHold,VK_F9);
    tick(0,Mode::Cursor);
    tick(VK_RBUTTON,Mode::Cursor);
    tick(VK_F9,Mode::Camera);
    tick(0,Mode::Cursor);
    keys::Set(keys::LookHold,VK_RBUTTON);
    for (canvas=1;canvas<=3;++canvas) {
        hint("Hold for freelook"); // Selected tools keep the main menu and its footer.
        assert(menu::Visible());
        assert(!ImGui::FindWindowByName("##creative_place"));
        assert(!ImGui::FindWindowByName("##rock_tools"));
        assert(!ImGui::FindWindowByName("##earthworks_tools"));
    }
    canvas=0;
    for (auto size : {ImVec2(960,540),ImVec2(1920,1080),ImVec2(2560,1440)}) {
        io.DisplaySize=size;
        for (float scale : {0.8f,1.0f,1.25f,1.5f,2.0f}) {
            testScale=scale;
            for (int count:{0,1,14}) for (bool tall : {false,true}) {
                activeBadges=count;
                longPage=tall;
                for (int frame=0;frame<3;++frame) hint("Hold for freelook");
            }
        }
    }
    testScale=1; longPage=false; activeBadges=0; io.DisplaySize={960,540};
    toolInput();
    gameInput();
    ImGui::DestroyContext();
    puts("F6, toggle and held mouse modes, key changes, focus, text entry, site exit, main menu tools, footer hints, Escape and game input passed.");
}
