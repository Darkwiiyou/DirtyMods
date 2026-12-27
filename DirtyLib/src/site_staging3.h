#pragma once
#ifdef DIRTYLIB_27700264
#include "site_27700264.h"
#elif defined(DIRTYLIB_27678834)
#include "site_27678834.h"
#elif defined(DIRTYLIB_27634278)
#include "site_27634278.h"
#elif defined(DIRTYLIB_27601761)
#include "site_27601761.h"
#elif defined(DIRTYLIB_27535554)
#include "site_27535554.h"
#elif defined(DIRTYLIB_27397682)
#include "site_27397682.h"
#else
#include "site_27427751.h"
#endif

namespace site3 {
constexpr bool dec26 = game::staging3::steamBuild == 27700264;
constexpr bool staging5 = dec26 || game::staging3::steamBuild == 27678834;
constexpr bool staging4 = game::staging3::steamBuild == 27601761 || game::staging3::steamBuild == 27634278;
constexpr size_t controlStride = dec26 ? 0x108 : game::staging3::profile.counted_arrays ? 0xf8 : 0xb0;
constexpr size_t contactStride = (staging4 || staging5) ? 0x1c0 : 0x1a0;
constexpr bool counted = game::staging3::profile.counted_arrays;
constexpr size_t springArray = counted ? 0x2a8 : 0x278;
constexpr size_t damperArray = counted ? 0x2c0 : 0x290;
constexpr size_t touchArray = counted ? 0x448 : 0x418;
// The staging4 F8 wheel dump reads load from +0x290, distinct from spring force.
constexpr size_t loadArray = (staging4 || staging5) ? 0x290 : 0x128;
}
