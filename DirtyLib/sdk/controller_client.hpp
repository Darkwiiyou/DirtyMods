#pragma once
#include "client.hpp"
#include "dirtycontroller.h"

inline const DirtyControllerApi* dirtyController() {
    return dirtyLibExtensionV1<DirtyGetControllerApi>("DirtyLib_GetControllerAPI");
}
