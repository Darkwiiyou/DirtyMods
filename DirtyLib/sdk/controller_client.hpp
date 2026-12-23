#pragma once
#include "client.hpp"
#include "dirtycontroller.h"

inline const DirtyControllerApi* dirtyController() {
    auto core=dirtyLib();
    HMODULE lib{};
    if(!core || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                    reinterpret_cast<LPCWSTR>(core),&lib)) return nullptr;
    auto get=reinterpret_cast<DirtyGetControllerApi>(GetProcAddress(lib,"DirtyLib_GetControllerAPI"));
    const auto* api=get ? get(1) : nullptr;
    return api && api->size>=sizeof(*api) && api->version==1 ? api : nullptr;
}
