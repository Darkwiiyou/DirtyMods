// Offline only. The optional game input uses a read-only, non-executable mapping.
#include "../src/station.cpp"
#include <cassert>
#include "station_27427751.hpp"
#include "model_pose_27397682.hpp"
#include "versioned_save_27397682.hpp"

namespace game { void SetOfflineGameImage(uintptr_t); }

namespace {
using namespace game::staging3;
constexpr uintptr_t siteChecks[]={profile.cell_at.rva,profile.put_cell.rva,profile.ground_height.rva,profile.discharge.rva,
        0x1f1f8d,0x1b89e80,0x1f6cef,0x1d0fd5,0x1d102c,0x347054,0x1a40f95,0x1a6ae05,0x162398,0x56b7c4,0x7096a5,0x1159fe8};
constexpr uintptr_t dropsChecks[]={site3::parseFolders,0x465b36,0x467db0,0x550a0b,0x550a48,
        site3::refreshControls,0x958b8e,0x958bab,0x958bbf,0x31024};
constexpr uintptr_t diagnosticsChecks[]={0x3ab7b7,0x3ab7e8,0x3ab833,0x3b21cf,0x3bc8e1,0x5aeab0,0x5aeac6};
constexpr uintptr_t machineryChecks[]={0x1f1f6b,0x1d0ff6,0x1d10cb,0x1bebff,0x480500,0x1f6a3c,0x1f6a60,
        0x1f6a7c,site3::massSetter,0x1754c35,0x1754d38,0x1754dc1,site3::touching,0x1bd7cd,0x1bd7e7,site3::freeString};
constexpr uintptr_t grainsChecks[]={site3::grainSync,0xf5084c,0xf50864,0xf50890,0xf508a6,0x10ca8fc,0x10ca921,
        0x10ca94a,0x10ca967,site3::grainOwner,0x123b4c1,0x123b503,0xfd662a,0x1e1abb0,
        0xfd6648,site3::grainRetire,0x1419726,0x1419738,0x1419760,0x1419779,0x1419789,
        0x14145cd,0x14197b0,0x11e1100,0x11ee562};
constexpr uintptr_t poseChecks[]={0xecfcf1,0xecfd09,site3::draw,0x1e8aa1,0x1e5730,0x1e5fc0,0x1e6064,
        0x1e6523,0x1e67a9,0x43610c,0x436138,0x4361f0,0x436224,0x42d859,0x42d878,0x42d8ae,0x42da36};
constexpr uintptr_t savesChecks[]={0xfb4ea7,0x10f44b2,0x1126c37,0x1126c40,0x1131d90,0x1131e2b,0x1132041};
constexpr uintptr_t volume=0x1e1abb0;
constexpr uintptr_t expectedMachines=0x153f0;
constexpr uintptr_t expectedStride=0x178;
constexpr char expectedRevision[]="a6b08be93651";
constexpr uintptr_t trailerChecks[]={0xf9e2c8,0xf9e2df,0xf9e30f,0xf9e344,0xfb5275,0x10f093c,0x10f094d};
constexpr uintptr_t panelChecks[]={roller274::panel,roller274::row,roller274::translate,
        0x136f547,0x136f68a,0x136f96a,0x137803e,0x13788cd,0x1373cd8,0x1377d36,0x136d30c,0x136c34c};
constexpr uintptr_t packingChecks[]={roller274::bodies,roller274::packer,roller274::wetness,
        0x120d714,0x11846ef,0x1188390,0x1185bf2,0x1184f9f,0x1185b10,0x1185bd6,0x1185f52,
        roller274::packCall-2,0x115821f,0x1158588,0x1372e13,0x1372e63,0x1184880,0x1188cae,
        0x1185056,0x1157e11,0x1157e38,0x1157e47};
#include "trailers_27427751.hpp"
#include "core_staging3.inl"
