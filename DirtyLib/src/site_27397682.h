#pragma once
#include "staging_27397682.h"
#include <initializer_list>

// Offsets for the format 2 machine and its definition are independent of
// the session fields. Check the instructions before enabling site services.
namespace site3 {
constexpr uintptr_t boardEntry = 0x543ab0;
constexpr uintptr_t itemsEntry = 0x45e0a0;
constexpr uintptr_t itemsGuard = 0x2051980;
constexpr uintptr_t gearFinishReturn = 0x1f7cb2;
constexpr uintptr_t gearAssembleReturn = 0x1f9493;
constexpr uintptr_t gearFinish = 0x3a18f0;
constexpr uintptr_t gearAssemble = 0x33d800;
constexpr uintptr_t springsPass = 0xd45d30;
constexpr uintptr_t loaderPoolOffset = 0x11770;
constexpr uintptr_t bucketFactory = 0xfa4de0;
constexpr uintptr_t pinBucket = 0x3838b0;
constexpr uintptr_t findLoaderReturn = 0x10dc5c8;
constexpr uintptr_t bucketSpecReturn = 0xf901bf;
constexpr uintptr_t orderReturn = 0x10dfa77;
constexpr uintptr_t restoreHead = 0x111d155;
constexpr uintptr_t restoreTool = 0x111d406;
constexpr uintptr_t releaseSpec = 0x1c30b30;
constexpr uintptr_t machineFactory = 0x10dbc60;
constexpr uintptr_t assignStringEntry = 0x1c7d830;
constexpr uintptr_t trailerSpecs = 0xf7ccd0;
constexpr size_t trailerStride = 0x290, trailerName = 0x50;
constexpr uintptr_t profileFactory = 0xfa2730;
constexpr uintptr_t loaderSpec = 0x1b112c0;
constexpr uintptr_t findLoaderEntry = 0xd0dab0;
constexpr uintptr_t bucketSpec = 0xf7da10;
constexpr uintptr_t allocator = 0x1cc2b00;
constexpr uintptr_t hookliftOwner = 0x1f11c70;
constexpr uintptr_t hookliftSpec = 0x1b13060;
constexpr uintptr_t hookliftReaderSlot = 0x1edf030;
constexpr uintptr_t hookliftReader = 0x33b1d0;
constexpr size_t gearTune = 0x958;
constexpr unsigned char profileStack = 0x38;
constexpr uintptr_t vehicleTable=0x1f02630, step=0x1ef810;
constexpr uintptr_t bucketTable=0x1f01c70, toolTable=0x1f02ed0, trailerTable=0x1f052c0;
constexpr size_t parent=0xff0;
constexpr size_t definition=0x1930, bodies=0x1940, contacts=0xf20, controls=0x910;
constexpr uintptr_t parseFolders=0x459da0, boardGuard=0x2052280, boardRows=0x20522a0;
constexpr uintptr_t refreshControls=0x94afa0, controlsRevision=0x1cdd2c0, unsavedBindings=0x204d2c0;
template<size_t N>
bool bytes(uintptr_t base, uintptr_t at, const char (&expected)[N]){
    return !memcmp(reinterpret_cast<const void*>(base+at),expected,N-1);
}
bool matches(uintptr_t base){
    if(!base || !dirtycore::matchesImage(base))return false;
    const auto& b=game::staging3::profile;
    for(auto code:{&b.ground_height,&b.cell_at,&b.put_cell,&b.discharge})
        if(memcmp(reinterpret_cast<const void*>(base+code->rva),code->head,sizeof(code->head)))return false;
    return bytes(base,0x1ef89d,"\x48\x8b\x83\x30\x19\x00\x00") && // Definition
           bytes(base,0x1b66e60,"\x48\x8b\x92\x40\x19\x00\x00\xc5\xfe\x6f\x42\x60") &&
           bytes(base,0x1f4130,"\x48\x69\xf6\xe0\x00\x00\x00") && // Body stride
           bytes(base,0x1cf1b5,"\x4d\x8b\x91\x10\x09\x00\x00") &&
           bytes(base,0x1cf20c,"\xc5\xfa\x10\x4c\x83\x50") &&
           bytes(base,0x33d894,"\x48\x8b\x9e\x28\x0f\x00\x00\x48\x2b\x9e\x20\x0f\x00\x00") &&
           bytes(base,0x1a1ee15,"\x48\x8d\x05\x54\x2e\x4e\x00\x48\x89\x01") && // Bucket
           bytes(base,0x1a48715,"\x48\x8d\x05\xb4\xa7\x4b\x00\x48\x89\x01") && // Tool
           bytes(base,0x1612d8,"\x48\x89\xa8\xf0\x0f\x00\x00") && // Tool carrier
           bytes(base,0x55e844,"\x48\x89\xb0\xf0\x0f\x00\x00") && // Hitch parent
           bytes(base,0x6fbea5,"\x4c\x69\xeb\x70\x01\x00\x00") && // Material stride
           bytes(base,0x114c968,"\x48\x8b\x96\x98\xd0\x01\x00");
}
// Keep wheel diagnostics independent of station and cab availability.
inline std::atomic<bool> diagnosticsEnabled{false};
bool diagnosticsMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0x3a1cf7,"\x48\x8b\x81\x20\x0f\x00\x00\x48\x63\xf2\x48\x89\xcb\x48\x69\xfe\xa0\x01\x00\x00") && // Contact stride
           bytes(base,0x3a1d28,"\x48\x8b\x93\x78\x02\x00\x00\x4c\x8b\x83\x20\x0f\x00\x00") && // Spring
           bytes(base,0x3a1d73,"\x48\x8b\x83\x90\x02\x00\x00\xc5\xfa\x59\xc3\xc5\xfa\x11\x04\xb0") && // Damper
           bytes(base,0x3a870f,"\x4c\x8b\x97\x18\x04\x00\x00") && // Touch flags
           bytes(base,0x3b2e21,"\x48\x8b\x91\x28\x01\x00\x00\xc5\xfa\x10\x3c\x82") && // Load
           bytes(base,0x5a19f0,"\x4b\x8d\x14\x76\x48\x8b\x8f\x20\x0f\x00\x00\x48\xc1\xe2\x05\x48\x03\x97\xf8\x00\x00\x00") && // Hub stride
           bytes(base,0x5a1a06,"\xc5\xf8\x10\x12\xc5\xf8\x10\x4a\x10\xc5\xf8\x10\x42\x20\xc5\xfd\x10\x6a\x40"); // Axes and center
}
// The format 2 draw method appends records to a shared vector. Check the
// caller and record layout here. Check the live slot when a client registers.
inline std::atomic<bool> poseEnabled{false};
constexpr uintptr_t drawSlot=vehicleTable+68*sizeof(void*), draw=0x1e91c0;
constexpr size_t meshId=0x1898;
bool poseMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0xebe7a9,"\x48\x8b\x80\x20\x02\x00\x00\x45\x84\xc0") && // Slot 68
           bytes(base,0xebe7c1,"\x49\x8d\x97\x90\x67\x01\x00\x45\x0f\xb6\xc0\x4c\x89\xf1\xff\xd0") &&
           bytes(base,draw,"\x41\x57\x41\x56\x55\x57\x56\x53\x48\x83\xec\x38\x45\x84\xc0\x75\x11\x4c\x8b\x89\x30\x19\x00\x00") &&
           bytes(base,0x1e9281,"\xe9\x2a\xbb\xff\xff") &&
           bytes(base,0x1e6270,"\x48\x8b\x96\x88\x05\x00\x00\x48\x8d\x04\x80\x48\xc1\xe0\x04\x48\x8b\x0a\x4c\x8b\x0c\x01") && // Node name
           bytes(base,0x1e6ae0,"\x48\x8b\xbe\xf8\x00\x00\x00\x4c\x8b\x8e\x00\x01\x00\x00") &&
           bytes(base,0x1e6b84,"\x48\x83\xc7\x60\x49\x81\xc4\xa0\x01\x00\x00") && // Wheel stations
           bytes(base,0x1e7043,"\x8b\x86\x98\x18\x00\x00") &&
           bytes(base,0x1e72c9,"\x48\x89\x44\x24\x20\x4c\x8b\x86\x88\x05\x00\x00\xe8\xa6\x00\x24\x00") &&
           bytes(base,0x42b539,"\x48\x8b\x48\x20\x48\x8b\x50\x18") &&
           bytes(base,0x42b565,"\x48\x6b\xc7\x2c\x4c\x8b\x9c\x24\x38\x02\x00\x00\x8b\x04\x02") && // Primitive to node
           bytes(base,0x42b61d,"\xc5\xf8\x11\x4b\x20") && // Third axis
           bytes(base,0x42b651,"\xc5\xfd\x11\x43\x40\xc5\xf8\x77\xe8\x02\x7c\xff\xff") && // Position
           bytes(base,0x423319,"\x8b\x00\xc5\xfe\x7f\x03\xc4\xc1\x7e\x6f\x40\x20\x66\x89\x43\x78") &&
           bytes(base,0x423338,"\x66\x89\x53\x7a\xc5\xfe\x7f\x43\x40") &&
           bytes(base,0x42336e,"\xc7\x43\x6c\x03\x00\x00\x00") &&
           bytes(base,0x4234f6,"\x49\x81\xc0\x20\x01\x00\x00\xc4\xc1\x7e\x7f\x80\xe0\xfe\xff\xff"); // Draw stride
}
inline std::atomic<bool> machineryEnabled{false};
constexpr uintptr_t massSetter=0x17332e0, touching=0x1bc6f0, freeString=0x1cc2aa0;
constexpr size_t values=0x1a10, bodySpecStride=0x1c0, bodyStride=0xe0;
bool machineryMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0x1ef87b,"\xc4\xc1\x7e\x6f\x01\x41\x8b\x81\xe0\x00\x00\x00") && // Cab copy
           bytes(base,0x1cf1d6,"\x4c\x8b\x99\x10\x1a\x00\x00") &&
           bytes(base,0x1cf2ab,"\x48\x69\xc0\xb0\x00\x00\x00\x49\x63\x94\x02\xa8\x00\x00\x00\x48\x8b\x87\x10\x1a\x00\x00") &&
           bytes(base,0x1bdb3f,"\x48\x69\xc3\xc0\x01\x00\x00\x48\x03\x42\x20\xc5\xfa\x10\x58\x20") && // Body mass
           bytes(base,0x474960,"\x48\x8b\x41\x28\x48\x8b\x40\x38\xc3") && // Physics world
           bytes(base,0x1f3776,"\xe8\xe5\x11\x28\x00\x8b\x8d\x20\xff\xff\xff\x48\x8b\x90\xd8\x00\x00\x00\x89\xc8\x25\xff\xff\x7f\x00\x48\x3b\x02") &&
           bytes(base,0x1f3798,"\x48\x8b\x52\x10\x48\x8b\x04\xc2\xa8\x01\x0f\x85\xe2\x71\x00\x00\x3b\x88\x80\x00\x00\x00") &&
           bytes(base,0x1f37b4,"\x48\x8b\x48\x58\x4c\x8d\x84\x24\x40\x02\x00\x00\xba\x3f\x00\x00\x00\xe8\x16\xfb\x53\x01") &&
           bytes(base,massSetter,"\x48\x81\xec\xd8\x00\x00\x00\xc5\xf8\x11\x74\x24\x70") &&
           bytes(base,0x1733335,"\xc4\xc1\x7a\x5e\x00\x83\xe2\x38\xc4\xc1\x7a\x11\x41\x58") &&
           bytes(base,0x1733438,"\xc4\xc1\x78\x11\x41\x20") && // Inverse principal moments
           bytes(base,0x17334c1,"\xc4\xc1\x78\x11\x41\x30") && // Inertia orientation
           bytes(base,touching,"\x48\x83\xec\x38\x4c\x8b\x4a\x08\x48\x89\xc8\x49\x83\xb9\x78\x24\x00\x00\x00") &&
           bytes(base,0x1bc70d,"\x4d\x69\xc0\xe0\x00\x00\x00\x4d\x03\x81\x40\x19\x00\x00\x41\x8b\x10") &&
           bytes(base,0x1bc727,"\x49\x8d\x91\x68\x24\x00\x00\x41\xff\x91\x80\x24\x00\x00") &&
           bytes(base,freeString,"\xe9\xdb\xff\xff\xff");
}
constexpr uintptr_t grainSync=0xf3fcf0, grainOwner=0x1221130, grainRetire=0x13f7e00;
constexpr size_t grainPool=0x4b00, grainPending=0x24398, grainCounts=grainPool+0xc14;
bool transfersMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,grainSync,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xa8\x00\x00\x00") && // GPU readback
           bytes(base,0xf3fd0c,"\x0f\xb6\xa9\x98\x43\x02\x00") &&
           bytes(base,0xf3fd24,"\x40\x84\xed\x75\x27") &&
           bytes(base,0xf3fd50,"\xc6\x81\x98\x43\x02\x00\x00\x48\x8d\xb9\x00\x4b\x00\x00") &&
           bytes(base,0xf3fd66,"\xe8\xb5\xe2\x4b\x00") &&
           bytes(base,0x10b627c,"\x48\x8b\xab\xc8\x4f\x00\x00\x48\x8b\x83\xd0\x4f\x00\x00") && // Slot range
           bytes(base,0x10b62a1,"\x4b\x8d\x44\x6d\x00\x48\xc1\xe0\x04\x48\x01\xc5\x8b\x45\x1c\x85\xc0\x74\xb4\xa8\x02\x75\xb0") && // 48 bytes per slot, state at +28
           bytes(base,0x10b62ca,"\x8b\x45\x0c") && // Material at +12
           bytes(base,0x10b62e7,"\x48\x89\xea\x48\x89\xd9\xe8\x3e\xae\x16\x00\x85\xc0\x0f\x89\x6e\xff\xff\xff") && // Skip owned grains
           bytes(base,grainOwner,"\x48\x83\xec\x48\x8b\x42\x2c\x49\x89\xd2\xa9\x00\x00\x00\x04\x74\x32") && // Owner tag
           bytes(base,0x1221141,"\x4c\x8b\x89\xf0\x61\x01\x00\x48\x8b\x91\xf8\x61\x01\x00") &&
           bytes(base,0x1221183,"\xe8\xc8\xf6\xff\xff\x85\xc0\x0f\x48\x44\x24\x3c") && // Position fallback
           bytes(base,0xfc290a,"\x49\x8b\x94\x24\x68\xd0\x01\x00\x41\x0f\x46\xc0\xc5\xfb\x10\x04\xc2\xc5\xfb\x5c\x05\xbd\x3a\xe3\x00\xc5\xfb\x11\x04\xc2") && // Volume debit
           bytes(base,0x1df63e0,"\x00\x00\x00\x60\xe1\x7a\x54\x3f") && // Cubic metres per grain
           bytes(base,0xfc2928,"\x44\x89\xca\x49\x8d\x8c\x24\x00\x4b\x00\x00\x48\x83\xc5\x01\xe8\xc4\x54\x43\x00") && // Pool, slot and material
           bytes(base,grainRetire,"\x41\x56\x57\x56\x53\x48\x83\xec\x38\x4c\x8b\x91\xa0\x04\x00\x00\x41\x89\xd3") && // Retirement queue
           bytes(base,0x13f7e26,"\x45\x89\x1a\x49\x83\xc2\x08\x45\x89\x42\xfc\x4c\x89\x91\xa0\x04\x00\x00") &&
           bytes(base,0x13f7e38,"\x49\x8b\x91\xc8\x04\x00\x00\x49\x8b\x81\xd0\x04\x00\x00") &&
           bytes(base,0x13f7e60,"\x4b\x8d\x04\x5b\x48\xc1\xe0\x04\xc7\x44\x02\x1c\x00\x00\x00\x00\x41\x83\xf8\x0f") && // Clear state
           bytes(base,0x13f7e79,"\x49\x81\xc0\x04\x03\x00\x00\x43\x8b\x44\x81\x04\x85\xc0\x75\x27") && // Material count
           bytes(base,0x13f2ccd,"\x43\x83\x84\x8a\x14\x0c\x00\x00\x01") && // Append increments the material count
           bytes(base,0x13f7eb0,"\x83\xe8\x01\x43\x89\x44\x81\x04") && // Removal decrements it
           bytes(base,0x11c6580,"\x47\x8b\x8c\x8f\x14\x57\x00\x00") && // Count used for site volume
           bytes(base,0x11d3cb2,"\x49\x8b\x87\x68\xd0\x01\x00\x4d\x8b\xa7\x38\xa5\x00\x00") && // Signed injections
           bytes(base,0x13f7e89,"\x41\x8b\x81\x54\x0c\x00\x00\x85\xc0\x74\x0a\x83\xe8\x01\x41\x89\x81\x54\x0c\x00\x00"); // Total count
}
// The writer saves the head placement's first string for delivered vehicles.
// The reader builds the head and its tool with separate factory calls.
inline std::atomic<bool> savesEnabled{false};
bool savesMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0xfa27be,"\x48\x8d\x57\x20\x48\x8d\x8b\xb0\x24\x00\x00\xe8\x62\xb0\xcd\x00\x48\x8d\x8b\xd0\x24\x00\x00\x48\x89\xfa\xe8\x53\xb0\xcd\x00") &&
           bytes(base,0x10dfa72,"\xe8\xe9\xc1\xff\xff\x4c\x8b\x4c\x24\x38") &&
           bytes(base,0x1111ff7,"\xe8\xc4\x4e\xfb\xff\x84\xc0\x74\x14") &&
           bytes(base,0x1112000,"\x49\x8b\x87\x58\x52\x01\x00\x48\x8d\x4e\x20\x48\x8b\x14\xd8\xe8\x1c\xb8\xb6\x00") &&
           bytes(base,0x111d150,"\xe8\x0b\xeb\xfb\xff\x48\x8b\x84\x24\x80\x03\x00\x00") &&
           bytes(base,0x111d1eb,"\x48\x8b\x82\x38\x01\x00\x00\x48\x8b\x92\x30\x01\x00\x00") &&
           bytes(base,0x111d401,"\xe8\x5a\xe8\xfb\xff\x48\x8b\x84\x24\xa0\x03\x00\x00");
}
bool importsMatch(uintptr_t base){
    return bytes(base,parseFolders,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xf8\x00\x00\x00") &&
           bytes(base,0x45a576,"\x48\x83\xc5\x28") &&
           bytes(base,0x45c7f0,"\xe8\xab\xd5\xff\xff") &&
           bytes(base,0x543acb,"\x0f\xb6\x05\xae\xe7\xb0\x01") &&
           bytes(base,0x543b08,"\x48\x8b\x15\x91\xe7\xb0\x01") &&
           bytes(base,refreshControls,"\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x83\xec\x40") &&
           bytes(base,0x94afae,"\xe8\xad\x93\xaf\xff\x48\x39\x05\x06\x23\x39\x01\x75\x0f") && // Cached revision
           bytes(base,0x94afcb,"\x48\x89\x05\xee\x22\x39\x01\xe8\xc9\x30\xb1\xff") &&
           bytes(base,0x94afdf,"\xe8\xfc\x5f\x6c\xff\x48\x8d\x4c\x24\x20\xe8\x22\x64\x6e\xff") && // Build and bind
           bytes(base,0x31304,"\x80\x3d\xb5\xbf\x01\x02\x00\x75\x0b"); // Unsaved player edits
}
}
