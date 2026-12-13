#pragma once
#include <windows.h>
#include "menu.h"

namespace overlay_input {
inline bool SendToOverlay(UINT message,menu::MouseMode mode,bool lookPress) {
    if (lookPress) return false;
    if (mode!=menu::MouseMode::Camera) return true;
    // Camera movement must not move the tool's screen point. Keep its clicks,
    // wheel and keys so the selected tool still works during freelook.
    return message!=WM_MOUSEMOVE && message!=WM_NCMOUSEMOVE && message!=WM_MOUSELEAVE &&
           message!=WM_NCMOUSELEAVE && message!=WM_SETCURSOR;
}

inline void FilterMouse(RAWINPUT* input, menu::MouseMode mode) {
    if (mode == menu::MouseMode::Closed || input->header.dwType != RIM_TYPEMOUSE) return;
    auto& mouse = input->data.mouse;
    if (mode == menu::MouseMode::Cursor && !(mouse.usFlags & MOUSE_MOVE_ABSOLUTE))
        mouse.lLastX = mouse.lLastY = 0;
    const USHORT releases = RI_MOUSE_BUTTON_1_UP | RI_MOUSE_BUTTON_2_UP | RI_MOUSE_BUTTON_3_UP |
                            RI_MOUSE_BUTTON_4_UP | RI_MOUSE_BUTTON_5_UP;
    mouse.usButtonFlags &= releases;
    mouse.usButtonData = 0;
}

inline bool BlockMessage(UINT message, menu::MouseMode mode, bool typing) {
    if (mode == menu::MouseMode::Closed) return false;
    switch (message) {
    case WM_INPUT: return typing;
    case WM_MOUSEMOVE: return mode == menu::MouseMode::Cursor;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: case WM_CHAR: case WM_SYSCHAR: return typing;
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN:
    case WM_LBUTTONDBLCLK: case WM_RBUTTONDBLCLK: case WM_MBUTTONDBLCLK: case WM_XBUTTONDBLCLK:
    case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL: case WM_SETCURSOR: return true;
    default: return false; // Always pass releases so held keys and buttons can stop.
    }
}

inline int PressedMouseKey(UINT message, WPARAM value) {
    switch (message) {
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: return VK_LBUTTON;
    case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: return VK_RBUTTON;
    case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: return VK_MBUTTON;
    case WM_XBUTTONDOWN: case WM_XBUTTONDBLCLK: return HIWORD(value) == XBUTTON1 ? VK_XBUTTON1 : VK_XBUTTON2;
    default: return 0;
    }
}

struct EscapePress {
    bool held = false;
    bool Handle(UINT message, WPARAM key, LPARAM flags, bool visible, bool& back) {
        back = false;
        if (message == WM_KILLFOCUS || (message == WM_ACTIVATEAPP && !key)) held = false;
        if (key != VK_ESCAPE) return false;
        if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN) {
            if (!(flags & (LPARAM(1) << 30))) { held = visible; back = held; }
            return held;
        }
        if ((message == WM_KEYUP || message == WM_SYSKEYUP) && held) {
            held = false;
            return true;
        }
        return false;
    }
};
}
