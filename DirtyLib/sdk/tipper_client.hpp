#pragma once
#include "client.hpp"
#include "dirtytipper.h"

inline const DirtyTipperApi* dirtyTipper() {
    auto api=dirtyLibExtensionV1<DirtyGetTipperApi>("DirtyLib_GetTipperAPI");
    return api && api->registerCradle && api->carried ? api : nullptr;
}
