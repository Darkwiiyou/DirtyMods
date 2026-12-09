#pragma once
#include <windows.h>
#include <atomic>
#include <cwchar>
#include "features/earthworks_math.h"
#include "log.h"
#include "paths.h"
#include "shop_profiles.h"

namespace current_menu {
constexpr wchar_t className[] = L"DirtyTools.Earthworks.27212622";
enum { Material = 101, Tonnes, Result, Shop, ApplyShop, ShopStatus };
inline std::filesystem::path modFolder() {
    return std::filesystem::path(paths::ModuleDir()).parent_path();
}
inline void update(HWND window) {
    int index = int(SendDlgItemMessageW(window, Material, CB_GETCURSEL, 0, 0));
    if (index < 0 || index >= int(std::size(earth::materials))) return;
    wchar_t value[64]{}, output[128]{};
    GetDlgItemTextW(window, Tonnes, value, 64);
    wchar_t* end{};
    double tonnes = std::wcstod(value, &end);
    if (end != value && *end == 0 && std::isfinite(tonnes) && tonnes >= 0 && tonnes <= 1000000)
        swprintf_s(output, L"Estimated loose volume: %.2f cubic metres", earth::volume(tonnes,earth::materials[index].density));
    else wcscpy_s(output, L"Enter a mass between 0 and 1,000,000 tonnes.");
    SetDlgItemTextW(window, Result, output);
}
inline LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_CLOSE) { ShowWindow(w, SW_HIDE); return 0; }
    if (m == WM_COMMAND && LOWORD(wp)==ApplyShop && HIWORD(wp)==BN_CLICKED) {
        auto choice=SendDlgItemMessageW(w,Shop,CB_GETCURSEL,0,0);
        SetDlgItemTextW(w,ShopStatus,shop_profiles::apply(modFolder(),int(choice)));
        return 0;
    }
    if (m == WM_COMMAND && (LOWORD(wp)==Material || LOWORD(wp)==Tonnes)) { update(w); return 0; }
    return DefWindowProcW(w,m,wp,lp);
}
inline void run(HINSTANCE module, const std::atomic<bool>& stop) {
    WNDCLASSW cls{};
    cls.lpfnWndProc=proc; cls.hInstance=module; cls.lpszClassName=className;
    cls.hCursor=LoadCursor(nullptr,IDC_ARROW); cls.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
    if (!RegisterClassW(&cls)) { Log("Earthworks panel class registration failed: %lu",GetLastError()); return; }
    HWND panel=CreateWindowExW(WS_EX_TOOLWINDOW,className,L"DirtyTools",
        WS_CAPTION|WS_SYSMENU, CW_USEDEFAULT,CW_USEDEFAULT,480,355,nullptr,nullptr,module,nullptr);
    if (!panel) { UnregisterClassW(className,module); return; }
    auto control=[&](const wchar_t* type,const wchar_t* label,DWORD style,int x,int y,int width,int height,int id=0) {
        HWND child=CreateWindowExW(0,type,label,WS_CHILD|WS_VISIBLE|style,x,y,width,height,panel,
            reinterpret_cast<HMENU>(INT_PTR(id)),module,nullptr);
        SendMessageW(child,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
        return child;
    };
    control(L"STATIC",L"Staging 27212622  |  Material volume preview",0,16,12,405,20);
    control(L"STATIC",L"Material",0,16,40,170,18);
    control(L"STATIC",L"Metric tonnes",0,225,40,120,18);
    HWND combo=control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL,16,59,190,250,Material);
    for (const auto& mat : earth::materials) {
        wchar_t label[64]; swprintf_s(label,L"%hs",mat.name);
        SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));
    }
    SendMessageW(combo,CB_SETCURSEL,0,0);
    control(L"EDIT",L"1",WS_BORDER|ES_AUTOHSCROLL,225,60,100,22,Tonnes);
    control(L"STATIC",L"",0,16,96,405,22,Result);
    control(L"STATIC",L"Uses reference bulk densities. Live rain, terrain editing and restore are unavailable on this build.",0,16,130,405,42);
    update(panel);
    control(L"STATIC",L"Forward station catalogue",0,16,179,405,18);
    HWND shop=control(L"COMBOBOX",L"",CBS_DROPDOWNLIST,16,199,310,150,Shop);
    for (auto label:shop_profiles::labels) SendMessageW(shop,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));
    SendMessageW(shop,CB_SETCURSEL,shop_profiles::selected(modFolder()),0);
    control(L"BUTTON",L"Apply",BS_PUSHBUTTON,340,198,76,24,ApplyShop);
    control(L"STATIC",L"Catalogue changes take effect after restarting Dirt Town.",0,16,236,430,54,ShopStatus);
    bool held=false;
    Log("DirtyTools current-build menu ready (Ctrl+F6)");
    while (!stop.load()) {
        MSG msg;
        while (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        DWORD pid=0; HWND active=GetForegroundWindow(); GetWindowThreadProcessId(active,&pid);
        bool down=(GetAsyncKeyState(VK_F6)&0x8000) && (GetAsyncKeyState(VK_CONTROL)&0x8000);
        if (down && !held && pid==GetCurrentProcessId()) {
            if (IsWindowVisible(panel)) ShowWindow(panel,SW_HIDE);
            else {
                SetWindowLongPtrW(panel,GWLP_HWNDPARENT,reinterpret_cast<LONG_PTR>(GetAncestor(active,GA_ROOT)));
                ShowWindow(panel,SW_SHOW); SetForegroundWindow(panel);
            }
        }
        held=down;
        MsgWaitForMultipleObjects(0,nullptr,FALSE,20,QS_ALLINPUT);
    }
    DestroyWindow(panel); UnregisterClassW(className,module);
}
}
