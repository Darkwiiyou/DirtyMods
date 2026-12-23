#pragma once
#include "controller.h"
#include <atomic>

namespace dirtycontroller {
inline std::atomic<HWND> gameWindow{};
inline bool focused(){
    HWND window=gameWindow.load();
    return window && window==GetForegroundWindow() && !IsIconic(window);
}
inline Backend systemBackend(){
    for(auto name:{L"xinput1_4.dll",L"xinput9_1_0.dll"}){
        HMODULE dll=LoadLibraryExW(name,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!dll)continue;
        auto get=reinterpret_cast<decltype(&XInputGetState)>(GetProcAddress(dll,"XInputGetState"));
        auto set=reinterpret_cast<decltype(&XInputSetState)>(GetProcAddress(dll,"XInputSetState"));
        if(get && set)return {get,set,focused,GetTickCount64};
        FreeLibrary(dll);
    }
    return {};
}
// Resolve XInput on first use outside the loader lock. The callback and its
// backing storage must remain valid for the life of the process.
inline std::atomic<Service*> started{};
inline Service& service(){
    static Service instance([]()->Backend{
        HMODULE module{};
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                                reinterpret_cast<LPCWSTR>(&systemBackend),&module))return {};
        return systemBackend();
    }());
    started.store(&instance);
    return instance;
}
inline void quit(){
    gameWindow=nullptr;
    if(auto s=started.load())s->shutdown();
}
}
extern "C" __declspec(dllexport) const DirtyControllerApi* DirtyLib_GetControllerAPI(uint32_t version){
    static const DirtyControllerApi api{sizeof(api),1,
        [](uint32_t slot,DirtyControllerState* out){return dirtycontroller::service().read(slot,out);},
        [](const char* owner,uint32_t slot,float low,float high,uint32_t ms){
            return dirtycontroller::service().rumble(owner,slot,low,high,ms);
        },
        [](const char* owner,uint32_t slot){return dirtycontroller::service().stop(owner,slot);}
    };
    return version==1 ? &api : nullptr;
}
