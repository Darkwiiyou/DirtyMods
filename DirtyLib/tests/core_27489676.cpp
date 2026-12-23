// Offline only. The optional game input uses a read-only, non-executable mapping.
#include "../src/station.cpp"
#include <cassert>
#include "station_27489676.hpp"
#include "model_pose_27397682.hpp"
#include "versioned_save_27397682.hpp"

namespace game { void SetOfflineGameImage(uintptr_t); }

namespace {
using namespace game::staging3;
// The Tipper body ID and pose moved by different amounts. Check each field.
void checkVehicleLayout(uintptr_t base,uintptr_t preferred) {
    namespace road=dirtyroad::layout;
    auto offset=[&](uintptr_t at,size_t expected){
        uint32_t field;
        memcpy(&field,reinterpret_cast<const void*>(base+at),sizeof field);
        assert(field==expected);
    };
    auto slot=[&](uintptr_t at,uintptr_t target){
        const auto value=*reinterpret_cast<const uintptr_t*>(base+at);
        assert(value==base+target || value==preferred+target);
    };
    offset(0x32414c+3,road::binId);
    offset(0x32458a+4,road::binPose);
    offset(0x3249bb+2,road::binAttached);
    offset(0x1eda1a+3,road::rig);
    offset(0x1d5a28+3,road::driveSpec);
    offset(0x396eea+3,site3::loaderDefinition);
    offset(0x396e08+3,site3::loaderBucket);
    offset(0xfaf4df+3,site3::trailerList);
    offset(0x1d451b+3,site3::controlStride);
    offset(0x1d44f5+3,site3::controlValue);
    offset(0x119b2f1+4,roller274::idLimitAt);
    offset(0x119b312+4,roller274::slotLimitAt);
    slot(road::jointSlot,road::jointType);
    slot(site3::vehicleTable+3*sizeof(void*),site3::step);
    slot(site3::hookliftReaderSlot,site3::hookliftReader);
    for(const auto& spec:nativefamilies::machineBuilds[0].specs){
        slot(spec.readerSlot,spec.reader);
        if(spec.factorySlot)slot(spec.factorySlot,spec.factory);
    }
    puts("PASS native family readers, road drive, Tipper, loader, trailer, controls and packing layout");
}
constexpr uintptr_t siteChecks[]={profile.cell_at.rva,profile.put_cell.rva,profile.ground_height.rva,profile.discharge.rva,
        0x1f826a,0x1ba0a40,0x1fcb2a,0x1d44b5,0x1d450c,0x350c94,0x1a576d5,0x1a81725,0x165618,0x575c44,0x713825,0x116dda8};
constexpr uintptr_t dropsChecks[]={site3::parseFolders,0x46fef6,0x472170,0x55ae8b,0x55aec8,
        site3::refreshControls,0x963a0e,0x963a2b,0x963a3f,0x339e4};
constexpr uintptr_t diagnosticsChecks[]={0x3b5477,0x3b54a8,0x3b54f3,0x3bbeec,0x3c6721,0x5b8d30,0x5b8d46};
constexpr uintptr_t machineryChecks[]={0x1f824b,0x1d44d6,0x1d45ab,0x1c1fff,0x48a8c0,0x1fc872,0x1fc896,
        0x1fc8b2,site3::massSetter,0x176aff5,0x176b0f8,0x176b181,site3::touching,0x1c0add,0x1c0af7,site3::freeString};
constexpr uintptr_t grainsChecks[]={site3::grainSync,0xf6078c,0xf607a4,0xf607d0,0xf607e6,0x10dc87c,0x10dc8a1,
        0x10dc8ca,0x10dc8e7,site3::grainOwner,0x1250d41,0x1250d83,0xfe7b6a,0x1e32b50,
        0xfe7b88,site3::grainRetire,0x142f366,0x142f378,0x142f3a0,0x142f3b9,0x142f3c9,
        0x142a20d,0x142f3f0,0x11f6410,0x1203dcc};
constexpr uintptr_t poseChecks[]={0xedfbb1,0xedfbc9,site3::draw,0x1eda81,0x1ea728,0x1eafc0,0x1eb064,
        0x1eb523,0x1eb7a9,0x44010e,0x44013a,0x4401f2,0x440226,0x437819,0x437838,0x43786e,0x4379f6};
constexpr uintptr_t savesChecks[]={0xfc6159,0x1106ad2,0x11392b7,0x11392c0,0x1144410,0x11444ab,0x11446c1};
constexpr uintptr_t volume=0x1e32b50;
constexpr uintptr_t expectedMachines=0x154a0;
constexpr uintptr_t expectedStride=0x178;
constexpr char expectedRevision[]="6b14b4017d86";
constexpr uintptr_t trailerChecks[]={0xfaf4c8,0xfaf4df,0xfaf50f,0xfaf544,0xfc6527,0x1102f3e,0x1102f4f};
constexpr uintptr_t panelChecks[]={roller274::panel,roller274::row,roller274::translate,
        0x138524e,0x1385391,0x138566a,0x138dcc3,0x138e54c,0x13896e8,0x138d9c3,0x138300c,0x138204c};
constexpr uintptr_t packingChecks[]={roller274::bodies,roller274::packer,roller274::wetness,
        0x1222fb4,0x119972f,0x119d130,0x119abb2,0x1199fbf,0x119aaf0,0x119ab96,0x119af12,
        roller274::packCall-2,0x116bfdf,0x116c348,0x1388a03,0x1388a53,0x11998c0,0x119da2e,
        0x119a07f,0x116bbd1,0x116bbf8,0x116bc07};
#include "trailers_27427751.hpp"
#include "core_staging3.inl"
