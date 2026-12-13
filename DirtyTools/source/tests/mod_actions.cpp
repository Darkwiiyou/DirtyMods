// Draw the shipping Keys page against a disposable copy of the real DirtyLib DLL.
#include "../src/features/keybinds.cpp"
#include "../../../DirtyLib/sdk/dirtylib.h"
#include <cassert>

static DWORD callbackThread;
static int value = -1;
static void receive(int state) {
    callbackThread = GetCurrentThreadId();
    value = state;
}

int main() {
    WNDCLASSW cls{};
    cls.lpfnWndProc = DefWindowProcW;
    cls.lpszClassName = L"SDL_app";
    cls.hInstance = GetModuleHandleW(nullptr);
    assert(RegisterClassW(&cls));
    HWND window = CreateWindowW(cls.lpszClassName, L"Dirt Town fixture", 0, 0, 0, 32, 32,
                                nullptr, nullptr, cls.hInstance, nullptr);
    assert(window);
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {1000, 2000};
    unsigned char* pixels;
    int w, h;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    Keybinds page;
    auto draw = [&]() {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Game");
        page.Draw();
        auto topLeft = ImGui::GetItemRectMin();
        ImGui::End();
        ImGui::Render();
        return topLeft;
    };
    draw();
    assert(page.actions.empty());
    auto lib = LoadLibraryW(L"DirtyLib.dll");
    assert(lib);
    auto get = reinterpret_cast<DirtyGetApi>(GetProcAddress(lib, "DirtyLib_GetAPI"));
    auto api = get ? get(1) : nullptr;
    assert(api && api->saveSetting("Fixture", "Offer", 0));
    assert(api->menu("Fixture", "Offer", "Free vehicle", 0, receive));
    const auto p = draw();
    assert(page.actions.size() == 1 && page.actions.front().state == 0);
    io.AddMousePosEvent(p.x + 15, p.y + 15);
    draw();
    io.AddMouseButtonEvent(0, true);
    draw();
    io.AddMouseButtonEvent(0, false);
    draw();
    assert(value == -1);
    DWORD start = GetTickCount();
    MSG message{};
    while (value == -1 && GetTickCount() - start < 4000) {
        PostMessageW(window, WM_NULL, 0, 0);
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
        Sleep(10);
    }
    assert(value == 1 && callbackThread == GetCurrentThreadId());
    assert(api->setting("Fixture", "Offer", 0) == 1);
    api->openMenu();
    for (auto kind : {WM_SYSKEYDOWN, WM_SYSKEYUP, WM_KEYDOWN, WM_KEYUP}) {
        assert(PostMessageW(window, kind, VK_F10, 0));
        assert(PeekMessageW(&message, window, kind, kind, PM_REMOVE));
        assert(message.message == kind && message.wParam == VK_F10);
    }
    ImGui::DestroyContext();
    DestroyWindow(window);
    puts("Keys page: standalone, late DLL load, click, queued callback, INI and F10 pass-through passed.");
}
