#include "../../../DirtyLib/sdk/dirtylib.h"
#include "menu.h"
#include "input.h"
#include "features/rocks.h"
#include "features/multiplayer.h"
#include "features/creative.h"
#include <atomic>
#include "features/earthworks_rain.h"
#include "paths.h"
#include "feature.h"
#include "game.h"
#include "ui.h"
#include "settings.h"
#include "keys.h"
#include <windows.h>
#include "imgui.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <string>
#include "log.h"

namespace {
    std::atomic<menu::MouseMode> g_mouse{menu::MouseMode::Closed};
    std::atomic<bool> g_back{false};
    std::atomic<bool> g_camera{false}, g_holdLook{false};
    bool g_toolPointer=false, g_toolDown=false, g_blockToolPress=false, g_pressInCamera=false;
    ImVec2 g_toolMouse{-1,-1};
    ImVec2 g_menuMin{}, g_menuMax{};
    const char* kTabs[] = { "Earthworks", "Money", "Move", "Vehicle", "Game", "Creative" };
    int g_tab = 0;
    int g_page[IM_ARRAYSIZE(kTabs)] = {};      // per tab: which feature's page is showing
    float g_pageH = 300, g_chromeH = 260;      // measured last frame: the page's content, and everything around it
    bool g_settingsLoaded = false;
    ULONGLONG g_lastSave = 0;

    void SaveAll() {
        for (Feature* f : Features()) f->SaveSettings();
        settings::Set("menu.tab", float(g_tab));
        settings::Set("menu.layout", 3.0f);
        for (int t = 0; t < int(IM_ARRAYSIZE(kTabs)); ++t) {
            char key[32]; snprintf(key, sizeof key, "menu.page.%d", t);
            settings::Set(key, float(g_page[t]));
        }
        settings::Flush();
    }
}

namespace menu {
    static const char* restriction(Feature* f) {
        if (f->access()==Feature::Access::Personal || !game::Session()) return nullptr;
        auto r=mp::role();
        if (r==mp::Role::Unknown) return "Waiting for a verified site role.";
        if (f->access()==Feature::Access::Solo && mp::online(r))
            return "Solo only. This changes shared physics settings.";
        if (!mp::authority(r)) return "Only the site host can change this.";
        return nullptr;
    }
    MouseMode Mouse() { return g_mouse.load(); }
    bool Visible() { return Mouse() != MouseMode::Closed; }
    void Toggle() {
        if (Visible()) Close();
        else { g_camera=false; g_holdLook=false; g_mouse=MouseMode::Cursor; }
    }
    void Close() { g_camera=false; g_holdLook=false; g_mouse=MouseMode::Closed; }
    void Back() { g_back = true; }
    void ReleaseCameraMouse() {
        g_camera=false; g_holdLook=false;
        MouseMode camera = MouseMode::Camera;
        if (g_mouse.compare_exchange_strong(camera, MouseMode::Cursor)) ClipCursor(nullptr);
    }
    bool DeselectTools() {
        const bool placed=creative::BackFromCanvas();
        const bool rock=rocks::BackFromCanvas();
        const bool brush=earth::BackFromCanvas();
        return placed || rock || brush;
    }
    bool ToolPointer() { return g_toolPointer; }
    ImVec2 ToolMouse() { return Mouse()==MouseMode::Camera ? g_toolMouse : ImGui::GetIO().MousePos; }

    // the folder with the game's fonts (mods\internal\assets\fonts), found from where this module sits
    // (wide paths: a user or game folder with any letters works; ImGui gets them as UTF-8 and opens them wide)
    static std::wstring FontDir() {
        std::wstring d = paths::ModuleDir() + L"x";       // ...\folder\x: the loop cuts the last part first
        for (int up = 0; up < 4; ++up) {                 // build\loaded\x.dll -> build\loaded -> build -> mods\internal
            size_t cut = d.find_last_of(L"\\/");
            if (cut == std::wstring::npos) break;
            d.resize(cut);
            std::wstring dir = d + L"\\assets\\fonts\\";
            if (GetFileAttributesW((dir + L"Roboto-Bold.ttf").c_str()) != INVALID_FILE_ATTRIBUTES) return dir;
        }
        return L"";
    }

    void Style() {
        ImGuiIO& io = ImGui::GetIO();
        // The game's own faces: Roboto for headings and labels, Courier Prime for figures. Each use has its
        // own letter spacing, as on the game's pages. Without the files it falls back to Windows fonts.
        std::wstring dir = FontDir();
        wchar_t win[MAX_PATH] = L"C:\\Windows";
        GetWindowsDirectoryW(win, MAX_PATH);
        auto load = [&](const wchar_t* file, const wchar_t* fallback, float size, float spacing) -> ImFont* {
            ImFontConfig cfg; cfg.OversampleH = 2; cfg.GlyphExtraAdvanceX = spacing;
            std::wstring p = dir.empty() ? std::wstring(win) + L"\\Fonts\\" + fallback : dir + file;
            if (GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES) return nullptr;
            return io.Fonts->AddFontFromFileTTF(paths::Utf8(p).c_str(), size, &cfg);
        };
        ui::label = load(L"Roboto-Regular.ttf", L"segoeui.ttf", ui::kLabel, 0.55f);
        ui::fine = load(L"Roboto-Regular.ttf", L"segoeui.ttf", ui::kSmall, 0.75f);
        ui::bold = load(L"Roboto-Bold.ttf", L"segoeuib.ttf", ui::kSection, 0.6f);
        ui::caps = load(L"Roboto-Bold.ttf", L"segoeuib.ttf", ui::kCaps, 1.0f);
        ui::black = load(L"Roboto-Black.ttf", L"seguibl.ttf", ui::kTitle, 1.3f);
        ui::mono = load(L"CourierPrime-Regular.ttf", L"consola.ttf", ui::kMono, 0.0f);
        ui::monoBold = load(L"CourierPrime-Bold.ttf", L"consolab.ttf", ui::kMono, 0.0f);
        if (ui::label) io.FontDefault = ui::label;
        Log(dir.empty() ? "fonts: assets\\fonts not found, using Windows fonts" : "fonts: the game's, from %s", paths::Utf8(dir).c_str());

        // ink on paper: no rounding anywhere, ink frames, nothing glows
        ImGuiStyle& s = ImGui::GetStyle();
        s.WindowRounding = s.ChildRounding = s.FrameRounding = s.GrabRounding = s.PopupRounding = s.TabRounding = s.ScrollbarRounding = 0;
        s.WindowBorderSize = 0; s.ChildBorderSize = 0; s.TabBorderSize = 0;
        s.SeparatorTextBorderSize = 1; s.SeparatorTextPadding = ImVec2(0, 4);
        const ImVec4 ink = ImGui::ColorConvertU32ToFloat4(ui::kInk), none(0, 0, 0, 0);
        auto inkA = [&](float a) { return ImVec4(ink.x, ink.y, ink.z, a); };
        ImVec4* c = s.Colors;
        c[ImGuiCol_Text] = ink;
        c[ImGuiCol_TextDisabled] = ImGui::ColorConvertU32ToFloat4(ui::kMuted);
        c[ImGuiCol_WindowBg] = none;                       // the sheet is drawn by hand (gradient, rules, shadow)
        c[ImGuiCol_ChildBg] = none;
        c[ImGuiCol_PopupBg] = ImGui::ColorConvertU32ToFloat4(ui::kPaperTop);
        c[ImGuiCol_Border] = ink;
        c[ImGuiCol_FrameBg] = inkA(0.07f); c[ImGuiCol_FrameBgHovered] = inkA(0.11f); c[ImGuiCol_FrameBgActive] = inkA(0.14f);
        c[ImGuiCol_Button] = none; c[ImGuiCol_ButtonHovered] = inkA(0.11f); c[ImGuiCol_ButtonActive] = inkA(0.25f);
        c[ImGuiCol_Header] = inkA(0.08f); c[ImGuiCol_HeaderHovered] = inkA(0.12f); c[ImGuiCol_HeaderActive] = inkA(0.18f);
        c[ImGuiCol_CheckMark] = ImGui::ColorConvertU32ToFloat4(ui::kRed);
        c[ImGuiCol_SliderGrab] = c[ImGuiCol_SliderGrabActive] = ImGui::ColorConvertU32ToFloat4(ui::kRed);
        c[ImGuiCol_Separator] = ImGui::ColorConvertU32ToFloat4(ui::kRule);
        c[ImGuiCol_TextSelectedBg] = inkA(0.22f);
        c[ImGuiCol_TableHeaderBg] = none; c[ImGuiCol_TableRowBg] = none; c[ImGuiCol_TableRowBgAlt] = inkA(0.035f);
        c[ImGuiCol_TableBorderLight] = ImGui::ColorConvertU32ToFloat4(ui::kRule); c[ImGuiCol_TableBorderLight].w = 0.55f;
        c[ImGuiCol_TableBorderStrong] = ImGui::ColorConvertU32ToFloat4(ui::kRule);
        c[ImGuiCol_ScrollbarBg] = inkA(0.05f);
        c[ImGuiCol_ScrollbarGrab] = inkA(0.30f); c[ImGuiCol_ScrollbarGrabHovered] = inkA(0.45f); c[ImGuiCol_ScrollbarGrabActive] = inkA(0.60f);
        c[ImGuiCol_ResizeGrip] = none; c[ImGuiCol_ResizeGripHovered] = inkA(0.2f); c[ImGuiCol_ResizeGripActive] = inkA(0.35f);
        c[ImGuiCol_NavCursor] = none;
    }

    // every measure follows the menu size
    static void Metrics(float k) {
        ImGuiStyle& s = ImGui::GetStyle();
        auto r = [k](float v) { return float(int(v * k + 0.5f)); };
        s.WindowPadding = ImVec2(r(26), r(20));
        s.FramePadding = ImVec2(r(9), r(6.5f));            // with the 17 px label face: 30 px rows, like the game's
        s.ItemSpacing = ImVec2(r(8), r(6));
        s.ItemInnerSpacing = ImVec2(r(8), r(5));
        s.CellPadding = ImVec2(r(6), r(4));
        s.ScrollbarSize = r(9);
        s.GrabMinSize = r(12);
        s.FrameBorderSize = r(2) < 1 ? 1 : r(2);
        s.PopupBorderSize = r(1.5f) < 1 ? 1 : r(1.5f);
        s.WindowMinSize = ImVec2(r(200), r(200));
    }

    void SetTab(int tab) {
        if (tab<0 || tab>=int(IM_ARRAYSIZE(kTabs)) || tab==g_tab) return;
        // Leaving Creative must disarm destructive tools, including queued brush edits.
        if (!strcmp(kTabs[g_tab],"Creative")) {
            creative::BackFromCanvas();
            rocks::BackFromCanvas();
        }
        g_tab=tab;
    }

    static int Pages(int tab, Feature** out, int max) {
        int n = 0;
        for (Feature* f : Features()) if (f->HasPage() && !strcmp(f->Tab(), kTabs[tab]) && n < max) out[n++] = f;
        return n;
    }
    int PageCount(int tab) { Feature* f[16]; return tab >= 0 && tab < int(IM_ARRAYSIZE(kTabs)) ? Pages(tab, f, 16) : 0; }
    void SetPage(int tab, int page) { if (tab >= 0 && tab < int(IM_ARRAYSIZE(kTabs)) && page >= 0) g_page[tab] = page; }
    const char* PageName(int tab, int page) { Feature* f[16]; int n = PageCount(tab) ? Pages(tab, f, 16) : 0; return page >= 0 && page < n ? f[page]->Page() : ""; }

    static int PageIndex(int tab,const char* name) {
        for (int page=0;page<PageCount(tab);++page)
            if (!strcmp(PageName(tab,page),name)) return page;
        return 0;
    }
    static void LoadMenuSettings() {
        const int layout=settings::I("menu.layout",0);
        const int savedTab=settings::I("menu.tab",-1);
        int previous[7]{};
        for (int tab=0;tab<int(IM_ARRAYSIZE(previous));++tab) {
            char key[32]; snprintf(key,sizeof key,"menu.page.%d",tab);
            previous[tab]=settings::I(key,0);
        }
        g_tab=savedTab<0 ? 0 : savedTab;
        if (layout>=3) {
            for (int tab=0;tab<int(IM_ARRAYSIZE(kTabs));++tab) g_page[tab]=previous[tab];
        } else {
            const int offset=layout>=2 ? 1 : 0;
            if (offset) g_page[0]=previous[0];
            g_page[1]=previous[offset];
            g_page[2]=previous[1+offset];
            g_page[5]=previous[5+offset];
            const char* vehiclePages[]={"Engine","Arms","Bike","Chains"};
            const char* gamePages[]={"Speed","HUD","Keys","Trainer"};
            const int vehicle=previous[2+offset], game=previous[4+offset];
            if (vehicle>=0 && vehicle<int(IM_ARRAYSIZE(vehiclePages))) g_page[3]=PageIndex(3,vehiclePages[vehicle]);
            if (game>=0 && game<int(IM_ARRAYSIZE(gamePages))) g_page[4]=PageIndex(4,gamePages[game]);
            if (savedTab>=0) {
                const int oldTab=savedTab-offset;
                if (oldTab>=0 && oldTab<3) g_tab=oldTab+1;
                else if (oldTab==4) g_tab=4;
                else if (oldTab==5) g_tab=5;
                else if (oldTab==3) {
                    const int world=previous[3+offset]-(offset ? 0 : 2);
                    if (world<0) { g_tab=world==-2 ? 0 : 2; if (g_tab==2) g_page[2]=0; }
                    else if (world<3) {
                        const char* pages[]={"Weather","Sky","Blasting"};
                        g_tab=4; g_page[4]=PageIndex(4,pages[world]);
                    } else if (world==4) { g_tab=3; g_page[3]=PageIndex(3,"Machines"); }
                    else { g_tab=5; creative::SetCategory(world==3 ? 0 : 1); }
                }
            }
        }
        if (g_tab<0 || g_tab>=int(IM_ARRAYSIZE(kTabs))) g_tab=0;
    }

    // the row of pages under the tabs: plain capitals, the open one in ink with the red pen under it
    static void PageRow(Feature** pages, int n, int* sel, float k) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ui::Font f(ui::caps, ui::kCaps);
        float gap = 16 * k, h = ImGui::GetTextLineHeight() + 9 * k;
        const float full=ImGui::GetContentRegionAvail().x;
        float used=0;
        ImGui::Dummy(ImVec2(0, 1 * k));
        for (int i = 0; i < n; ++i) {
            const char* name = pages[i]->Page();
            char up[40]; size_t j = 0;
            for (; name[j] && j + 1 < sizeof up; ++j) up[j] = (name[j] >= 'a' && name[j] <= 'z') ? char(name[j] - 32) : name[j];
            up[j] = 0;
            ImVec2 ts = ImGui::CalcTextSize(up);
            if (used>0 && used+gap+ts.x<=full) { ImGui::SameLine(0,gap); used+=gap; }
            else used=0;
            ImVec2 p = ImGui::GetCursorScreenPos();
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("##pg", ImVec2(ts.x, h))) *sel = i;
            bool hov = ImGui::IsItemHovered();
            ImGui::PopID();
            char badge[48];
            bool on = !restriction(pages[i]) && pages[i]->Badge(badge, sizeof badge);
            dl->AddText(ImVec2(p.x, p.y + 3 * k), i == *sel || hov ? ui::kInk : ui::kMuted, up);
            if (i == *sel) ui::Underline(dl, p.x, p.x + ts.x, p.y + 3 * k + ts.y + 1 * k);
            else if (on) dl->AddCircleFilled(ImVec2(p.x + ts.x + 5 * k, p.y + 6 * k), 2.5f * k, ui::kRed);   // something on that page is switched on
            used+=ts.x;
        }
    }

    void Tick() {
        if (!g_settingsLoaded) {
            g_settingsLoaded = true;
            for (Feature* f : Features()) f->LoadSettings();
            LoadMenuSettings();
        }
        game::Update();
        if (g_back.exchange(false) && Visible()) {
            ReleaseCameraMouse();
            if (!DeselectTools()) Close();
        }
        mp::update();
        for (Feature* f : Features()) if (!restriction(f)) f->Tick();
        const bool toggleLook = keys::Pressed(keys::FlyMouse);
        const bool holdLook = keys::Pressed(keys::LookHold);
        if (!game::Session() || !input::WindowFocused() || !keys::On())
            ReleaseCameraMouse();
        else if (Visible()) {
            const bool typing=keys::Capturing()>=0 || (ImGui::GetCurrentContext() && ImGui::GetIO().WantTextInput);
            const int holdKey=keys::Vk(keys::LookHold);
            if (!holdKey || !(GetAsyncKeyState(holdKey)&0x8000)) g_holdLook=false;
            if (toggleLook) g_camera=!g_camera.load();
            if (holdLook) g_holdLook=true;
            const MouseMode wanted=!typing && g_camera.load()!=g_holdLook.load() ? MouseMode::Camera : MouseMode::Cursor;
            if (wanted==MouseMode::Camera && Mouse()==MouseMode::Cursor)
                g_toolMouse=ImGui::GetIO().MousePos;
            const MouseMode previous=g_mouse.exchange(wanted);
            if (previous==MouseMode::Camera && wanted==MouseMode::Cursor) ClipCursor(nullptr);
        }
        if (GetTickCount64() - g_lastSave > 2000) { g_lastSave = GetTickCount64(); SaveAll(); }
    }

    void Shutdown() {
        SaveAll();
        for (Feature* f : Features()) if (!restriction(f)) f->Shutdown();
    }

    static const DirtyApi* Library() {
        auto module=GetModuleHandleW(L"DirtyLib.dll");
        auto get=module ? reinterpret_cast<DirtyGetApi>(GetProcAddress(module,"DirtyLib_GetAPI")) : nullptr;
        auto api=get ? get(1) : nullptr;
        return api && api->size>=sizeof(DirtyApi) ? api : nullptr;
    }
    static int GradePanel(bool toggle=false) {
        if(auto api=Library(); api && api->offerState("MJDT10","dozer_dt10")) return api->gradePanel(toggle);
        HMODULE station=nullptr;
        if (!GetModuleHandleExW(0,L"MJDT10Station.dll",&station)) return 0;
        using ReadState=int(*)(bool);
        auto read=reinterpret_cast<ReadState>(GetProcAddress(station,"MJDT10GradePanel"));
        int state=read ? read(toggle) : 0;
        FreeLibrary(station);
        return state;
    }
    bool WantsOverlay() {
        if (GradePanel()) return true;
        if (ui::ToastsActive()) return true;
        for (Feature* f : Features()) if (f->OverlayActive()) return true;
        return false;
    }

    void ResetAll() {
        for (Feature* f : Features()) f->Reset();
        ui::Toast("Everything switched off");
    }

    float Scale() {
        // until a size is picked, one that suits the screen: 100% at 1080p, larger on 1440p and 4K
        float s = settings::F("menu.scale", -1.0f);
        if (s < 0) {
            float h = ImGui::GetCurrentContext() ? ImGui::GetIO().DisplaySize.y : 0.0f;
            if (h <= 0) h = 1080.0f;
            s = h < 800 ? 0.8f : h < 1300 ? 1.0f : h < 1700 ? 1.25f : h < 2000 ? 1.5f : 2.0f;
        }
        return s < 0.8f ? 0.8f : s > 2.0f ? 2.0f : s;
    }

    // the clipboard's metal clip, half on the sheet and half above it
    static void DrawClip(ImDrawList* dl, float cx, float top, float w, float k) {
        float x0 = float(int(cx - w * 0.5f)), x1 = float(int(cx + w * 0.5f));
        float y0 = top - 23 * k, y1 = top + 14 * k, lip = top + 21 * k;
        dl->AddRectFilled(ImVec2(x0 + 2 * k, y0 + 4 * k), ImVec2(x1 + 3 * k, lip + 4 * k), IM_COL32(0, 0, 0, 36), 4 * k);     // its shadow
        dl->AddRectFilled(ImVec2(x0, y1 - 4 * k), ImVec2(x1, lip), IM_COL32(172, 164, 128, 255), 5 * k, ImDrawFlags_RoundCornersBottom);
        dl->AddRectFilledMultiColor(ImVec2(x0, y0), ImVec2(x1, y1), IM_COL32(158, 155, 147, 255), IM_COL32(158, 155, 147, 255),
                                    IM_COL32(118, 115, 108, 255), IM_COL32(118, 115, 108, 255));
        dl->AddLine(ImVec2(x0, y0 + 0.5f), ImVec2(x1, y0 + 0.5f), IM_COL32(190, 188, 180, 255));
        float in = w * 0.085f, sy = y0 + 13 * k;
        dl->AddRectFilled(ImVec2(x0 + in, sy), ImVec2(x1 - in, sy + 5 * k), IM_COL32(88, 86, 80, 255), 2.5f * k);
    }

    static void MouseHintText(char* text,size_t count) {
        if (!keys::On()) std::snprintf(text,count,"Freelook is off. Enable hotkeys to use it.");
        else if (!keys::Vk(keys::FlyMouse) && !keys::Vk(keys::LookHold))
            std::snprintf(text,count,"Choose mouse keys in Hotkeys.");
        else {
            const char* toggle=keys::Vk(keys::FlyMouse)==VK_OEM_3 ? "~ / `" : keys::Name(keys::FlyMouse);
            const char* hold=g_holdLook ? "Release to return" : g_camera ? "Hold for cursor" : "Hold for freelook";
            std::snprintf(text,count,"%s: Toggle cursor | %s: %s",toggle,keys::Name(keys::LookHold),hold);
        }
    }
    static float MouseHintHeight(float width) {
        if (!game::Session()) return 0;
        char text[160]; MouseHintText(text,sizeof text);
        ui::Font font(ui::fine,ui::kSmall);
        return ImGui::CalcTextSize(text,nullptr,false,width).y+ImGui::GetStyle().ItemSpacing.y;
    }
    void FreelookHint() {
        if (!game::Session()) return;
        char text[160]; MouseHintText(text,sizeof text);
        ui::Hint("%s",text);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Toggle the mouse mode, or hold for the other mode. Change both keys in Hotkeys.");
    }

    static void TabRow() {
        const float full=ImGui::GetContentRegionAvail().x, gap=5*ui::S();
        float widths[IM_ARRAYSIZE(kTabs)]{}, total=gap*(IM_ARRAYSIZE(kTabs)-1);
        for (int tab=0;tab<int(IM_ARRAYSIZE(kTabs));++tab) total+=widths[tab]=ui::ButtonWidth(kTabs[tab]);
        const float trim=std::clamp(std::ceil((total-full)/IM_ARRAYSIZE(kTabs)),0.0f,16*ui::S());
        float used=0;
        for (int tab=0;tab<int(IM_ARRAYSIZE(kTabs));++tab) {
            const float width=widths[tab]-trim;
            if (used>0 && used+gap+width<=full) { ImGui::SameLine(0,gap); used+=gap; }
            else used=0;
            ImGui::PushID(tab);
            if (ui::Button(kTabs[tab],{width,0},tab==g_tab)) SetTab(tab);
            ImGui::PopID();
            used+=width;
        }
    }

    struct StatusBadge { std::string text; float width; };
    static float StatusBadges(float full,bool draw,float room) {
        std::vector<StatusBadge> badges;
        for (Feature* feature:Features()) {
            char text[48];
            if (!restriction(feature) && feature->Badge(text,sizeof text))
                badges.push_back({text,0});
        }
        if (badges.empty()) return 0;
        float k=ui::S(), height=0, total=0;
        const float smallest=std::min(k,1.0f);
        for (;;) {
            ui::Font font(ui::caps,ui::kCaps*0.86f*k/ui::S());
            height=ImGui::GetTextLineHeight()+7*k;
            float x=0;
            int rows=1;
            for (auto& badge:badges) {
                badge.width=std::min(full,ImGui::CalcTextSize(badge.text.c_str()).x+14*k);
                if (x>0 && x+badge.width>full) { x=0; ++rows; }
                x+=badge.width+5*k;
            }
            total=rows*height+(rows-1)*4*k+3*k;
            if (total<=room || k<=smallest) break;
            k=std::max(smallest,k-0.1f);
        }
        ui::Font font(ui::caps,ui::kCaps*0.86f*k/ui::S());
        const auto at=ImGui::GetCursorScreenPos();
        float x=0,y=0;
        auto list=ImGui::GetWindowDrawList();
        for (const auto& badge:badges) {
            if (x>0 && x+badge.width>full) { x=0; y+=height+4*k; }
            if (draw) {
                const ImVec2 a(at.x+x,at.y+y), b(a.x+badge.width,a.y+height);
                list->AddRectFilled(a,b,ui::kInk);
                list->PushClipRect(a,b,true);
                list->AddText({a.x+7*k,a.y+3.5f*k},ui::kPaper,badge.text.c_str());
                list->PopClipRect();
            }
            x+=badge.width+5*k;
        }
        if (draw) ImGui::Dummy({full,total});
        return total;
    }

    static void DrawContents() {
        const float scale = Scale();
        ImGui::GetStyle().FontScaleMain = scale;
        Metrics(scale);
        for (Feature* f : Features()) f->Overlay();

        if (int state=GradePanel()) {
            bool clickable=Visible() && Mouse()==MouseMode::Cursor;
            ImGui::SetNextWindowPos(ui::HudAnchor(),ImGuiCond_Always,{0,1});
            ImGui::Begin("##dt10_grade",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_AlwaysAutoResize|
                         ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoFocusOnAppearing|
                         (clickable ? 0 : ImGuiWindowFlags_NoInputs));
            ImGui::Text("DT10 grade: %s",state==2 ? "holding" : "manual");
            if (clickable && ImGui::Button(state==2 ? "Release grade" : "Hold grade")) GradePanel(true);
            ui::ReserveHud(ImGui::GetWindowSize().y);
            ImGui::End();
        }
        if (!Visible()) return;
        const ImVec2 disp = ImGui::GetIO().DisplaySize;
        const float want = 540.0f * scale, clipRoom = 26.0f * scale;
        const float w = disp.x < want + 60 ? disp.x - 20 : want;
        const float maxH = disp.y * 0.9f;
        ImGui::SetNextWindowPos(ImVec2(settings::F("menu.x", 40), settings::F("menu.y", 60)), ImGuiCond_FirstUseEver);   // where it was left
        // the sheet is as tall as the open page needs, so a page is read whole; only a page longer than
        // the screen scrolls
        float wantH = g_chromeH + g_pageH;
        ImGui::SetNextWindowSize(ImVec2(w, wantH > maxH ? maxH : wantH), ImGuiCond_Always);
        if (!ImGui::Begin("##trainer", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollWithMouse)) { ImGui::End(); return; }

        // keep the whole sheet (and its clip) on screen
        ImVec2 pos = ImGui::GetWindowPos(), sz = ImGui::GetWindowSize();
        ImVec2 fix(pos.x < 0 ? 0 : pos.x + sz.x > disp.x ? disp.x - sz.x : pos.x, pos.y < clipRoom ? clipRoom : pos.y + sz.y > disp.y ? disp.y - sz.y : pos.y);
        if (fix.x != pos.x || fix.y != pos.y) ImGui::SetWindowPos(fix);
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) { settings::Set("menu.x", float(int(fix.x))); settings::Set("menu.y", float(int(fix.y))); }

        const float k = scale;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
        g_menuMin=wp; g_menuMax={wp.x+ws.x,wp.y+ws.y};
        dl->PushClipRectFullScreen();
        ui::Paper(dl, wp, ImVec2(wp.x + ws.x, wp.y + ws.y));
        DrawClip(dl, wp.x + ws.x * 0.5f, wp.y, ws.x * 0.24f, k);
        dl->PopClipRect();

        // title, the red cross that puts the sheet away, and the heavy rule under them
        ImGui::Dummy(ImVec2(0, 4 * k));
        {
            ui::Font f(ui::black, ui::kTitle);
            ImGui::TextUnformatted("DIRTYTOOLS");
        }
        {
            ImGui::SameLine();
            if (ui::SmallButton("Hotkeys")) {
                for (int tab=0; tab<IM_ARRAYSIZE(kTabs); ++tab)
                    for (int page=0; page<PageCount(tab); ++page)
                        if (!strcmp(PageName(tab,page),"Keys")) { SetTab(tab); SetPage(tab,page); }
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Change your DirtyTools key bindings.");
        }
        {
            ImVec2 back = ImGui::GetCursorScreenPos();
            float c = 22 * k;
            ImVec2 a(wp.x + ws.x - ImGui::GetStyle().WindowPadding.x - c, wp.y + ImGui::GetStyle().WindowPadding.y + 8 * k);
            ImGui::SetCursorScreenPos(a);
            if (ImGui::InvisibleButton("##close", ImVec2(c, c))) Toggle();
            bool hov = ImGui::IsItemHovered();
            if (hov) ImGui::SetTooltip("Close DirtyTools (Esc). %s opens it again.", keys::Name(keys::Menu));
            float in = hov ? 2 * k : 3.5f * k;
            dl->AddLine(ImVec2(a.x + in, a.y + in), ImVec2(a.x + c - in, a.y + c - in), ui::kRed, 4.2f * k);
            dl->AddLine(ImVec2(a.x + c - in, a.y + in), ImVec2(a.x + in, a.y + c - in), ui::kRed, 4.2f * k);
            ImGui::SetCursorScreenPos(back);
        }
        {
            ImVec2 p = ImGui::GetCursorScreenPos();
            float full = ImGui::GetContentRegionAvail().x, t = float(int(3 * k + 0.5f));
            dl->AddRectFilled(p, ImVec2(p.x + full, p.y + t), ui::kInk);
            ImGui::Dummy(ImVec2(full, t + 3 * k));
        }

        // under the rule: where you are on the left, the balance (as the game notes it) on the right
        double bal = 0;
        bool attached = game::Session() && game::ReadDouble(game::B().balance, bal);
        {
            ImVec2 p = ImGui::GetCursorScreenPos();
            float full = ImGui::GetContentRegionAvail().x;
            if (!attached && !game::Ready() && !game::PreviewMode()) ui::Warn("GAME VERSION NOT SUPPORTED \xC2\xB7 THE TRAINER STAYS OFF");
            else ui::Dim(attached ? mp::status() : "NOT IN A SITE \xC2\xB7 LOAD ONE TO START");
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s\ngame build: %s", game::Status(), game::BuildName());
            if (attached) {
                char m[48]; ui::Money(bal, m, sizeof m);
                float mw, lw, mh;
                { ui::Font f(ui::bold, ui::kSection); ImVec2 ts = ImGui::CalcTextSize(m); mw = ts.x; mh = ts.y; }
                { ui::Font f(ui::label, ui::kLabel * 0.94f); lw = ImGui::CalcTextSize("Balance: ").x; }
                float x = p.x + full - mw - 8 * k, y = p.y - 1 * k;
                { ui::Font f(ui::label, ui::kLabel * 0.94f); dl->AddText(ImVec2(x - lw, y + 1 * k), ui::kInk, "Balance: "); }
                { ui::Font f(ui::bold, ui::kSection); dl->AddText(ImVec2(x, y), ui::kInk, m); }
                ui::Underline(dl, x, x + mw, y + mh - 1 * k);
            }
            ImGui::Dummy(ImVec2(0, 5 * k));
        }

        TabRow();
        Feature* pages[16];
        int n = Pages(g_tab, pages, 16);
        int& page = g_page[g_tab];
        if (page < 0 || page >= n) page = 0;
        if (n > 1) PageRow(pages, n, &page, k);
        float footer = 6*k + 3*ImGui::GetStyle().ItemSpacing.y;
        { ui::Font font(ui::fine,ui::kSmall); footer+=ImGui::GetTextLineHeight(); }
        footer += MouseHintHeight(ImGui::GetContentRegionAvail().x);
        const float statusRoom=std::max(20.0f,ImGui::GetContentRegionAvail().y-footer-32*k);
        const float statusHeight=StatusBadges(ImGui::GetContentRegionAvail().x,false,statusRoom);
        if (statusHeight>0) footer+=statusHeight+ImGui::GetStyle().ItemSpacing.y;
        float pageTop = ImGui::GetCursorPosY();
        ImGui::BeginChild("##page", ImVec2(0, -footer), ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
        if (n) {
            Feature* f = pages[page];
            ImGui::PushID(f);
            ui::Section(f->Name(), f->Key());
            if (auto why=restriction(f)) ui::Hint(why);
            else f->Draw();
            ImGui::Dummy(ImVec2(0, 2 * k));
            ImGui::PopID();
        }
        creative::DrawToolControls();
        rocks::DrawToolControls();
        earth::DrawToolControls();
        g_pageH = ImGui::GetCursorPosY();                       // the page's whole content, scrolled or not
        ImGui::EndChild();
        g_chromeH = pageTop + footer + ImGui::GetStyle().WindowPadding.y + 2 * k;

        // the thin pencil rule and the small print, as at the foot of the game's settings page
        {
            ImVec2 p = ImGui::GetCursorScreenPos();
            float full = ImGui::GetContentRegionAvail().x;
            dl->AddRectFilled(ImVec2(p.x, p.y + 2 * k), ImVec2(p.x + full, p.y + 2 * k + (k < 1.25f ? 1.0f : 2.0f)), ui::kRule);
            ImGui::Dummy(ImVec2(full, 6 * k));
            StatusBadges(full,true,statusRoom);
            if (keys::On()) ui::Dim("DirtyTools \xC2\xB7 %s puts it away \xC2\xB7 %s switches everything off", keys::Name(keys::Menu), keys::Name(keys::AllOff));
            else ui::Dim("DirtyTools \xC2\xB7 %s puts it away \xC2\xB7 hotkeys are off (Game, Keys)", keys::Name(keys::Menu));
            FreelookHint();
        }
        ImGui::End();
    }
    void Draw() {
        ui::BeginHud();
        DrawContents();
        auto& io=ImGui::GetIO();
        const ImVec2 mouse=ToolMouse();
        const bool overMenu=Visible() && mouse.x>=g_menuMin.x && mouse.x<g_menuMax.x &&
                            mouse.y>=g_menuMin.y && mouse.y<g_menuMax.y;
        const bool blocked=overMenu || ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow |
            ImGuiHoveredFlags_AllowWhenBlockedByActiveItem | ImGuiHoveredFlags_AllowWhenBlockedByPopup) ||
            ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel) || ImGui::IsAnyItemActive();
        const bool down=io.MouseDown[0] || (GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON)&0x8000);
        const bool canPoint=Visible() && input::GameFocused() && keys::Capturing()<0;
        if ((down || io.MouseClicked[0]) && !g_toolDown) {
            g_blockToolPress=blocked || !canPoint;
            g_pressInCamera=Mouse()==MouseMode::Camera;
        }
        g_toolDown=down;
        const bool pressing=down || io.MouseClicked[0];
        // ImGui sees the game's mouse position during freelook. A press that
        // starts there uses our fixed point to check the menu instead.
        const bool menuOwnsPress=!g_pressInCamera && io.MouseDownOwned[0];
        g_toolPointer=canPoint && !blocked && !(pressing && (menuOwnsPress || g_blockToolPress)) &&
            mouse.x>=0 && mouse.y>=0 && mouse.x<io.DisplaySize.x && mouse.y<io.DisplaySize.y;
        if (Visible()) {
            creative::DrawCanvas();
            rocks::DrawCanvas();
            earth::DrawBrushCanvas();
        }
        if (Mouse()==MouseMode::Camera && mouse.x>=0 && mouse.y>=0 && mouse.x<io.DisplaySize.x && mouse.y<io.DisplaySize.y) {
            auto draw=ImGui::GetForegroundDrawList();
            const float r=5*Scale();
            for (int pass=0;pass<2;++pass) {
                const ImU32 color=pass ? ui::kPaper : ui::kInk;
                const float width=(pass ? 1.5f : 3.5f)*Scale();
                draw->AddLine({mouse.x-r,mouse.y},{mouse.x+r,mouse.y},color,width);
                draw->AddLine({mouse.x,mouse.y-r},{mouse.x,mouse.y+r},color,width);
            }
        }
        ui::DrawToasts();
    }

}
