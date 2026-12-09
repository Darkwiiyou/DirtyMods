#pragma once
#include "client.hpp"
#include "dirtyvehicles.h"

inline const DirtyVehicleApi* dirtyVehicles() {
    auto core=dirtyLib();
    HMODULE lib{};
    if (!core || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                     reinterpret_cast<LPCWSTR>(core),&lib)) return nullptr;
    auto get=lib ? reinterpret_cast<DirtyGetVehicleApi>(GetProcAddress(lib,"DirtyLib_GetVehicleAPI")) : nullptr;
    const auto* api=get ? get(1) : nullptr;
    return api && api->size>=sizeof(*api) && api->version==1 ? api : nullptr;
}
