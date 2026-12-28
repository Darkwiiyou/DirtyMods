#pragma once
#include "client.hpp"
#include "dirtyvehicles.h"

inline const DirtyVehicleApi* dirtyVehicles() {
    return dirtyLibExtensionV1<DirtyGetVehicleApi>("DirtyLib_GetVehicleAPI");
}
