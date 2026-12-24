#pragma once
#include "client.hpp"
#include "dirtysimulation.h"

// Call from client startup outside DllMain. Loader availability precedes
// build selection. Wait for plan() to return a result other than DSIM_UNAVAILABLE.
inline const DirtySimulationApi* dirtySimulation() {
    auto api=dirtyLibExtensionV1<DirtyGetSimulationApi>("DirtyLib_GetSimulationAPI");
    if (!api || !api->plan || !api->publish ||
        !api->inspect || !api->hub || !api->surface) return nullptr;
    return api;
}
