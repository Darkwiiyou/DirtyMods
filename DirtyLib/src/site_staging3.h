#pragma once
#ifdef DIRTYLIB_27535554
#include "site_27535554.h"
#elif defined(DIRTYLIB_27397682)
#include "site_27397682.h"
#else
#include "site_27427751.h"
#endif

namespace site3 {
constexpr bool counted = game::staging3::profile.counted_arrays;
constexpr size_t springArray = counted ? 0x2a8 : 0x278;
constexpr size_t damperArray = counted ? 0x2c0 : 0x290;
constexpr size_t touchArray = counted ? 0x448 : 0x418;
}
