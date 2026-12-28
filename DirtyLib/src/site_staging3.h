#pragma once
#ifdef DIRTYLIB_27700264
#include "site_27700264.h"
#elif defined(DIRTYLIB_27535554)
#include "site_27535554.h"
#else
#error Select public 27535554 or staging5 27700264
#endif

namespace site3 {
constexpr bool dec26 = game::staging3::steamBuild == 27700264;
constexpr bool staging5 = dec26;
constexpr bool staging4 = false;
constexpr size_t controlStride = staging5 ? 0x108 : 0xf8;
constexpr size_t contactStride = staging5 ? 0x1c0 : 0x1a0;
constexpr bool counted = game::staging3::profile.counted_arrays;
static_assert(counted);
constexpr size_t springArray = 0x2a8;
constexpr size_t damperArray = 0x2c0;
constexpr size_t touchArray = 0x448;
constexpr size_t loadArray = staging5 ? 0x290 : 0x128;
}
