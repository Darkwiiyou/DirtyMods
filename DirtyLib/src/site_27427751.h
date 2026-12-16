#pragma once
#include "staging_27427751.h"
#include <initializer_list>

// Offsets for the format 2 machine and its definition are independent of
// the session fields. Check the instructions before enabling site services.
namespace site3 {
constexpr uintptr_t boardEntry = 0x5509f0;
constexpr uintptr_t itemsEntry = 0x469660;
constexpr uintptr_t itemsGuard = 0x20789c0;
constexpr uintptr_t gearFinishReturn = 0x1fa718;
constexpr uintptr_t gearAssembleReturn = 0x1fb18a;
constexpr uintptr_t gearFinish = 0x3ab3d0;
constexpr uintptr_t gearAssemble = 0x346fc0;
constexpr uintptr_t springsPass = 0xd558f0;
constexpr uintptr_t loaderPoolOffset = 0x118d8;
constexpr uintptr_t bucketFactory = 0xfb7a30;
constexpr uintptr_t pinBucket = 0x38d170;
constexpr uintptr_t findLoaderReturn = 0x10f0fc8;
constexpr uintptr_t bucketSpecReturn = 0xfa273f;
constexpr uintptr_t orderReturn = 0x10f44b7;
constexpr uintptr_t restoreHead = 0x1131d95;
constexpr uintptr_t restoreTool = 0x1132046;
constexpr uintptr_t releaseSpec = 0x1c53d70;
constexpr uintptr_t machineFactory = 0x10f0660;
constexpr uintptr_t assignStringEntry = 0x1ca06f0;
constexpr uintptr_t trailerSpecs = 0xf8fb90;
constexpr size_t trailerStride = 0x2a0, trailerName = 0x98;
constexpr uintptr_t profileFactory = 0xfb4df0;
constexpr uintptr_t loaderSpec = 0x1b33870;
constexpr uintptr_t findLoaderEntry = 0xd1d3f0;
constexpr uintptr_t bucketSpec = 0xf908d0;
constexpr uintptr_t allocator = 0x1ce5a00;
constexpr uintptr_t hookliftOwner = 0x1f36b00;
constexpr uintptr_t hookliftSpec = 0x1b35660;
constexpr uintptr_t hookliftReaderSlot = 0x1f03d70;
constexpr uintptr_t hookliftReader = 0x344990;
constexpr size_t gearTune = 0xa78;
constexpr unsigned char profileStack = 0xe8;
constexpr uintptr_t vehicleTable=0x1f273d0, step=0x1f1f00;
constexpr uintptr_t bucketTable=0x1f26a10, toolTable=0x1f27c70, trailerTable=0x1f2a060;
constexpr uintptr_t tipperTable=0x1f2ab10;
constexpr size_t parent=0xff0;
constexpr size_t definition=0x1970, bodies=0x1980, contacts=0xf20, controls=0xa30;
constexpr uintptr_t parseFolders=0x465360, boardGuard=0x20792c0, boardRows=0x20792e0;
constexpr uintptr_t refreshControls=0x958b80, controlsRevision=0x1d00380, unsavedBindings=0x20742c0;
template<size_t N>
bool bytes(uintptr_t base, uintptr_t at, const char (&expected)[N]){
    return !memcmp(reinterpret_cast<const void*>(base+at),expected,N-1);
}
bool trailersMatch(uintptr_t base){
    // Check the game's trailer list, name, row size and extra profile argument.
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0xf9e2c8,"\xe8\xc3\x18\xff\xff") &&
           bytes(base,0xf9e2df,"\x48\x8b\x82\x70\x03\x00\x00\x48\x8b\xaa\x78\x03\x00\x00") &&
           bytes(base,0xf9e30f,"\x48\x8d\xb0\x98\x00\x00\x00") &&
           bytes(base,0xf9e344,"\x48\x81\xc6\xa0\x02\x00\x00") &&
           bytes(base,0xfb5275,"\x48\x83\xbc\x24\x50\x03\x00\x00\x00") &&
           bytes(base,0x10f093c,"\x48\xc7\x44\x24\x20\x00\x00\x00\x00") &&
           bytes(base,0x10f094d,"\xe8\x9e\x44\xec\xff");
}
bool matches(uintptr_t base){
    if(!base || !dirtycore::matchesImage(base))return false;
    const auto& b=game::staging3::profile;
    for(auto code:{&b.ground_height,&b.cell_at,&b.put_cell,&b.discharge})
        if(memcmp(reinterpret_cast<const void*>(base+code->rva),code->head,sizeof(code->head)))return false;
    return bytes(base,0x1f1f8d, "\x48\x8b\x83\x70\x19\x00\x00") && // Definition
           bytes(base,0x1b89e80, "\x48\x8b\x92\x80\x19\x00\x00\xc5\xfe\x6f\x42\x60") &&
           bytes(base,0x1f6cef, "\x49\x69\xc4\xe0\x00\x00\x00") && // Body stride
           bytes(base,0x1d0fd5, "\x4d\x8b\x91\x30\x0a\x00\x00") &&
           bytes(base,0x1d102c, "\xc5\xfa\x10\x4c\x83\x50") &&
           bytes(base,0x347054, "\x48\x8b\x9e\x28\x0f\x00\x00\x48\x2b\x9e\x20\x0f\x00\x00") &&
           bytes(base,0x1a40f95, "\x48\x8d\x05\x74\x5a\x4e\x00\x48\x89\x01") && // Bucket
           bytes(base,0x1a6ae05, "\x48\x8d\x05\x64\xce\x4b\x00\x48\x89\x01") && // Tool
           bytes(base,0x162398, "\x48\x89\xa8\xf0\x0f\x00\x00") && // Tool carrier
           bytes(base,0x56b7c4, "\x48\x89\xb0\xf0\x0f\x00\x00") && // Hitch parent
           bytes(base,0x7096a5, "\x4c\x69\xeb\x78\x01\x00\x00") && // Material stride
           bytes(base,0x1159fe8, "\x48\x8b\x96\x78\xd4\x01\x00");
}
// Keep wheel diagnostics independent of station and cab availability.
inline std::atomic<bool> diagnosticsEnabled{false};
bool diagnosticsMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0x3ab7b7, "\x48\x8b\x81\x20\x0f\x00\x00\x48\x63\xf2\x48\x89\xcb\x48\x69\xfe\xa0\x01\x00\x00") && // Contact stride
           bytes(base,0x3ab7e8, "\x48\x8b\x93\x78\x02\x00\x00\x4c\x8b\x83\x20\x0f\x00\x00") && // Spring
           bytes(base,0x3ab833, "\x48\x8b\x83\x90\x02\x00\x00\xc5\xfa\x59\xc3\xc5\xfa\x11\x04\xb0") && // Damper
           bytes(base,0x3b21cf, "\x4c\x8b\x97\x18\x04\x00\x00") && // Touch flags
           bytes(base,0x3bc8e1, "\x48\x8b\x91\x28\x01\x00\x00\xc5\xfa\x10\x3c\x82") && // Load
           bytes(base,0x5aeab0, "\x4b\x8d\x14\x76\x48\x8b\x8f\x20\x0f\x00\x00\x48\xc1\xe2\x05\x48\x03\x97\xf8\x00\x00\x00") && // Hub stride
           bytes(base,0x5aeac6, "\xc5\xf8\x10\x12\xc5\xf8\x10\x4a\x10\xc5\xf8\x10\x42\x20\xc5\xfd\x10\x6a\x40"); // Axes and center
}
// The format 2 draw method appends records to a shared vector. Check the
// caller and record layout here. Check the live slot when a client registers.
inline std::atomic<bool> poseEnabled{false};
constexpr uintptr_t drawSlot=vehicleTable+68*sizeof(void*), draw=0x1e89e0;
constexpr size_t meshId=0x18d8;
bool poseMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0xecfcf1, "\x48\x8b\x80\x20\x02\x00\x00\x45\x84\xc0") && // Slot 68
           bytes(base,0xecfd09, "\x48\x8d\x96\x50\x69\x01\x00\x45\x0f\xb6\xc0\x4c\x89\xf9\xff\xd0") &&
           bytes(base,draw, "\x41\x57\x41\x56\x55\x57\x56\x53\x48\x83\xec\x38\x45\x84\xc0\x75\x11\x4c\x8b\x89\x70\x19\x00\x00") &&
           bytes(base,0x1e8aa1, "\xe9\xea\xb7\xff\xff") &&
           bytes(base,0x1e5730, "\x48\x8b\x96\x88\x05\x00\x00\x48\x8d\x04\x80\x48\xc1\xe0\x04\x48\x8b\x0a\x4c\x8b\x0c\x01") && // Node name
           bytes(base,0x1e5fc0, "\x48\x8b\xbe\xf8\x00\x00\x00\x4c\x8b\x8e\x00\x01\x00\x00") &&
           bytes(base,0x1e6064, "\x48\x83\xc7\x60\x49\x81\xc4\xa0\x01\x00\x00") && // Wheel stations
           bytes(base,0x1e6523, "\x8b\x86\xd8\x18\x00\x00") &&
           bytes(base,0x1e67a9, "\x48\x89\x44\x24\x20\x4c\x8b\x86\x88\x05\x00\x00\xe8\x16\xb5\x24\x00") &&
           bytes(base,0x43610c, "\x48\x8b\x48\x20\x48\x8b\x50\x18") &&
           bytes(base,0x436138, "\x48\x6b\xc7\x2c\x4c\x8b\x9c\x24\x48\x02\x00\x00\x8b\x04\x02") && // Primitive to node
           bytes(base,0x4361f0, "\xc5\xf8\x11\x4b\x20") && // Third axis
           bytes(base,0x436224, "\xc5\xfd\x11\x43\x40\xc5\xf8\x77\xe8\x6f\x75\xff\xff") && // Position
           bytes(base,0x42d859, "\x8b\x00\xc5\xfe\x7f\x03\xc4\xc1\x7e\x6f\x40\x20\x66\x89\x43\x78") &&
           bytes(base,0x42d878, "\x66\x89\x53\x7a\xc5\xfe\x7f\x43\x40") &&
           bytes(base,0x42d8ae, "\xc7\x43\x6c\x03\x00\x00\x00") &&
           bytes(base,0x42da36, "\x49\x81\xc0\x20\x01\x00\x00\xc4\xc1\x7e\x7f\x80\xe0\xfe\xff\xff"); // Draw stride
}
inline std::atomic<bool> machineryEnabled{false};
constexpr uintptr_t massSetter=0x1754be0, touching=0x1bd7b0, freeString=0x1ce59a0;
constexpr size_t values=0x1a50, bodySpecStride=0x1c0, bodyStride=0xe0;
bool machineryMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0x1f1f6b, "\xc4\xc1\x7e\x6f\x01\x41\x8b\x81\xe0\x00\x00\x00") && // Cab copy
           bytes(base,0x1d0ff6, "\x4c\x8b\x99\x50\x1a\x00\x00") &&
           bytes(base,0x1d10cb, "\x48\x69\xc0\xb0\x00\x00\x00\x49\x63\x94\x02\xa8\x00\x00\x00\x48\x8b\x87\x50\x1a\x00\x00") &&
           bytes(base,0x1bebff, "\x48\x69\xc3\xc0\x01\x00\x00\x48\x03\x42\x20\xc5\xfa\x10\x58\x20") && // Body mass
           bytes(base,0x480500, "\x48\x8b\x41\x28\x48\x8b\x40\x38\xc3") && // Physics world
           bytes(base,0x1f6a3c, "\xe8\xbf\x9a\x28\x00\x41\x8b\x8c\x24\x20\xff\xff\xff\x48\x8b\x90\xd8\x00\x00\x00\x89\xc8\x25\xff\xff\x7f\x00\x48\x3b\x02") &&
           bytes(base,0x1f6a60, "\x48\x8b\x52\x10\x48\x8b\x04\xc2\xa8\x01\x0f\x85\xe5\x68\x00\x00\x3b\x88\x80\x00\x00\x00") &&
           bytes(base,0x1f6a7c, "\x48\x8b\x48\x58\x4c\x8d\x84\x24\xf0\x01\x00\x00\xba\x3f\x00\x00\x00\xe8\x4e\xe1\x55\x01") &&
           bytes(base,massSetter, "\x48\x81\xec\xd8\x00\x00\x00\xc5\xf8\x11\x74\x24\x70") &&
           bytes(base,0x1754c35, "\xc4\xc1\x7a\x5e\x00\x83\xe2\x38\xc4\xc1\x7a\x11\x41\x58") &&
           bytes(base,0x1754d38, "\xc4\xc1\x78\x11\x41\x20") && // Inverse principal moments
           bytes(base,0x1754dc1, "\xc4\xc1\x78\x11\x41\x30") && // Inertia orientation
           bytes(base,touching, "\x48\x83\xec\x38\x4c\x8b\x4a\x08\x48\x89\xc8\x49\x83\xb9\xb8\x24\x00\x00\x00") &&
           bytes(base,0x1bd7cd, "\x4d\x69\xc0\xe0\x00\x00\x00\x4d\x03\x81\x80\x19\x00\x00\x41\x8b\x10") &&
           bytes(base,0x1bd7e7, "\x49\x8d\x91\xa8\x24\x00\x00\x41\xff\x91\xc0\x24\x00\x00") &&
           bytes(base,freeString, "\xe9\xdb\xff\xff\xff");
}
constexpr uintptr_t grainSync=0xf50830, grainOwner=0x123b4b0, grainRetire=0x1419700;
constexpr size_t grainPool=0x4b18, grainPending=0x247a8, grainCounts=grainPool+0xc14;
bool transfersMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,grainSync, "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xa8\x00\x00\x00") && // GPU readback
           bytes(base,0xf5084c, "\x0f\xb6\xa9\xa8\x47\x02\x00") &&
           bytes(base,0xf50864, "\x40\x84\xed\x75\x27") &&
           bytes(base,0xf50890, "\xc6\x81\xa8\x47\x02\x00\x00\x48\x8d\xb9\x18\x4b\x00\x00") &&
           bytes(base,0xf508a6, "\xe8\x75\xf0\x4c\x00") &&
           bytes(base,0x10ca8fc, "\x48\x8b\xab\xe0\x4f\x00\x00\x48\x8b\x83\xe8\x4f\x00\x00") && // Slot range
           bytes(base,0x10ca921, "\x4b\x8d\x44\x6d\x00\x48\xc1\xe0\x04\x48\x01\xc5\x8b\x45\x1c\x85\xc0\x74\xb4\xa8\x02\x75\xb0") && // 48 bytes per slot, state at +28
           bytes(base,0x10ca94a, "\x8b\x45\x0c") && // Material at +12
           bytes(base,0x10ca967, "\x48\x89\xea\x48\x89\xd9\xe8\x3e\x0b\x17\x00\x85\xc0\x0f\x89\x6e\xff\xff\xff") && // Skip owned grains
           bytes(base,grainOwner, "\x48\x83\xec\x48\x8b\x42\x2c\x49\x89\xd2\xa9\x00\x00\x00\x04\x74\x32") && // Owner tag
           bytes(base,0x123b4c1, "\x4c\x8b\x89\xb0\x63\x01\x00\x48\x8b\x91\xb8\x63\x01\x00") &&
           bytes(base,0x123b503, "\xe8\xc8\xf6\xff\xff\x85\xc0\x0f\x48\x44\x24\x3c") && // Position fallback
           bytes(base,0xfd662a, "\x49\x8b\x94\x24\x48\xd4\x01\x00\x41\x0f\x46\xc0\xc5\xfb\x10\x04\xc2\xc5\xfb\x5c\x05\x6d\x45\xe4\x00\xc5\xfb\x11\x04\xc2") && // Volume debit
           bytes(base,0x1e1abb0, "\x00\x00\x00\x60\xe1\x7a\x54\x3f") && // Cubic metres per grain
           bytes(base,0xfd6648, "\x44\x89\xca\x49\x8d\x8c\x24\x18\x4b\x00\x00\x48\x83\xc5\x01\xe8\xa4\x30\x44\x00") && // Pool, slot and material
           bytes(base,grainRetire, "\x41\x56\x57\x56\x53\x48\x83\xec\x38\x4c\x8b\x91\xa0\x04\x00\x00\x41\x89\xd3") && // Retirement queue
           bytes(base,0x1419726, "\x45\x89\x1a\x49\x83\xc2\x08\x45\x89\x42\xfc\x4c\x89\x91\xa0\x04\x00\x00") &&
           bytes(base,0x1419738, "\x49\x8b\x91\xc8\x04\x00\x00\x49\x8b\x81\xd0\x04\x00\x00") &&
           bytes(base,0x1419760, "\x4b\x8d\x04\x5b\x48\xc1\xe0\x04\xc7\x44\x02\x1c\x00\x00\x00\x00\x41\x83\xf8\x0f") && // Clear state
           bytes(base,0x1419779, "\x49\x81\xc0\x04\x03\x00\x00\x43\x8b\x44\x81\x04\x85\xc0\x75\x27") && // Material count
           bytes(base,0x14145cd, "\x43\x83\x84\x8a\x14\x0c\x00\x00\x01") && // Append increments the material count
           bytes(base,0x14197b0, "\x83\xe8\x01\x43\x89\x44\x81\x04") && // Removal decrements it
           bytes(base,0x11e1100, "\x47\x8b\x8c\x8f\x2c\x57\x00\x00") && // Count used for site volume
           bytes(base,0x11ee562, "\x49\x8b\x87\x48\xd4\x01\x00\x4d\x8b\xa7\x70\xa5\x00\x00") && // Signed injections
           bytes(base,0x1419789, "\x41\x8b\x81\x54\x0c\x00\x00\x85\xc0\x74\x0a\x83\xe8\x01\x41\x89\x81\x54\x0c\x00\x00"); // Total count
}
// The writer saves the head placement's first string for delivered vehicles.
// The reader builds the head and its tool with separate factory calls.
inline std::atomic<bool> savesEnabled{false};
bool savesMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0xfb4ea7, "\x48\x8d\x57\x20\x48\x8d\x8b\xf0\x24\x00\x00\xe8\x39\xb8\xce\x00\x48\x8d\x8b\x10\x25\x00\x00\x48\x89\xfa\xe8\x2a\xb8\xce\x00") &&
           bytes(base,0x10f44b2, "\xe8\xa9\xc1\xff\xff\x4c\x8b\x4c\x24\x38") &&
           bytes(base,0x1126c37, "\xe8\x94\x4c\xfb\xff\x84\xc0\x74\x14") &&
           bytes(base,0x1126c40, "\x49\x8b\x87\x08\x54\x01\x00\x48\x8d\x4e\x20\x48\x8b\x14\xd8\xe8\x9c\x9a\xb7\x00") &&
           bytes(base,0x1131d90, "\xe8\xcb\xe8\xfb\xff\x48\x8b\x84\x24\x80\x03\x00\x00") &&
           bytes(base,0x1131e2b, "\x48\x8b\x82\x38\x01\x00\x00\x48\x8b\x92\x30\x01\x00\x00") &&
           bytes(base,0x1132041, "\xe8\x1a\xe6\xfb\xff\x48\x8b\x84\x24\xa0\x03\x00\x00");
}
bool importsMatch(uintptr_t base){
    return bytes(base,parseFolders, "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xf8\x00\x00\x00") &&
           bytes(base,0x465b36, "\x48\x83\xc5\x28") &&
           bytes(base,0x467db0, "\xe8\xab\xd5\xff\xff") &&
           bytes(base,0x550a0b, "\x0f\xb6\x05\xae\x88\xb2\x01") &&
           bytes(base,0x550a48, "\x48\x8b\x15\x91\x88\xb2\x01") &&
           bytes(base,refreshControls, "\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x83\xec\x40") &&
           bytes(base,0x958b8e, "\xe8\xed\x6f\xaf\xff\x48\x39\x05\xe6\x77\x3a\x01\x75\x0f") && // Cached revision
           bytes(base,0x958bab, "\x48\x89\x05\xce\x77\x3a\x01\xe8\xa9\x0a\xb1\xff") &&
           bytes(base,0x958bbf, "\xe8\x1c\x84\x6b\xff\x48\x8d\x4c\x24\x20\xe8\x62\x85\x6d\xff") && // Build and bind
           bytes(base,0x31024, "\x80\x3d\x95\x32\x04\x02\x00\x75\x0b"); // Unsaved player edits
}
}
