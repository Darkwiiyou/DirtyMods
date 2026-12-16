// Offline only. The optional game input uses a read-only, non-executable mapping.
#include "../src/station.cpp"
#include <cassert>
#include "station_27397682.hpp"
#include "model_pose_27397682.hpp"
#include "versioned_save_27397682.hpp"

namespace game { void SetOfflineGameImage(uintptr_t); }

namespace {
using namespace game::staging3;
constexpr uintptr_t siteChecks[]={profile.cell_at.rva,profile.put_cell.rva,profile.ground_height.rva,profile.discharge.rva,
        0x1ef89d,0x1b66e60,0x1f4130,0x1cf1b5,0x1cf20c,0x33d894,0x1a1ee15,0x1a48715,0x1612d8,0x55e844,0x6fbea5,0x114c968};
constexpr uintptr_t dropsChecks[]={site3::parseFolders,0x45a576,0x45c7f0,0x543acb,0x543b08,
        site3::refreshControls,0x94afae,0x94afcb,0x94afdf,0x31304};
constexpr uintptr_t diagnosticsChecks[]={0x3a1cf7,0x3a1d28,0x3a1d73,0x3a870f,0x3b2e21,0x5a19f0,0x5a1a06};
constexpr uintptr_t machineryChecks[]={0x1ef87b,0x1cf1d6,0x1cf2ab,0x1bdb3f,0x474960,0x1f3776,0x1f3798,
        0x1f37b4,site3::massSetter,0x1733335,0x1733438,0x17334c1,site3::touching,0x1bc70d,0x1bc727,site3::freeString};
constexpr uintptr_t grainsChecks[]={site3::grainSync,0xf3fd0c,0xf3fd24,0xf3fd50,0xf3fd66,0x10b627c,0x10b62a1,
        0x10b62ca,0x10b62e7,site3::grainOwner,0x1221141,0x1221183,0xfc290a,0x1df63e0,
        0xfc2928,site3::grainRetire,0x13f7e26,0x13f7e38,0x13f7e60,0x13f7e79,0x13f7e89,
        0x13f2ccd,0x13f7eb0,0x11c6580,0x11d3cb2};
constexpr uintptr_t poseChecks[]={0xebe7a9,0xebe7c1,site3::draw,0x1e9281,0x1e6270,0x1e6ae0,0x1e6b84,
        0x1e7043,0x1e72c9,0x42b539,0x42b565,0x42b61d,0x42b651,0x423319,0x423338,0x42336e,0x4234f6};
constexpr uintptr_t savesChecks[]={0xfa27be,0x10dfa72,0x1111ff7,0x1112000,0x111d150,0x111d1eb,0x111d401};
constexpr uintptr_t volume=0x1df63e0;
constexpr uintptr_t expectedMachines=0x15240;
constexpr uintptr_t expectedStride=0x170;
constexpr char expectedRevision[]="2d4db417ddf2";
#include "core_staging3.inl"
