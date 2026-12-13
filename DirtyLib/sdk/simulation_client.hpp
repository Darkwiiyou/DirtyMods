#pragma once
#include "client.hpp"
#include "dirtysimulation.h"

// Call from client startup outside DllMain. Loader availability precedes
// build selection. Wait for plan() to return a result other than DSIM_UNAVAILABLE.
inline const DirtySimulationApi* dirtySimulation() {
    auto core=dirtyLib();
    HMODULE lib{};
    if (!core || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                     reinterpret_cast<LPCWSTR>(core),&lib)) return nullptr;
    auto get=reinterpret_cast<DirtyGetSimulationApi>(GetProcAddress(lib,"DirtyLib_GetSimulationAPI"));
    auto api=get ? get(1) : nullptr;
    if (!api || api->size<sizeof(*api) || api->version!=1 || !api->plan || !api->publish ||
        !api->inspect || !api->hub || !api->surface) return nullptr;
    return api;
}
