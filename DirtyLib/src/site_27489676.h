#pragma once
#include "staging_27489676.h"
#include <initializer_list>

// Offsets for the format 2 machine and its definition are independent of
// the session fields. Check the instructions before enabling site services.
namespace site3 {
constexpr uintptr_t boardEntry = 0x55ae70;
constexpr uintptr_t itemsEntry = 0x473a20;
constexpr uintptr_t itemsGuard = 0x20909c0;
constexpr uintptr_t gearFinishReturn = 0x2004d8;
constexpr uintptr_t gearAssembleReturn = 0x200f4d;
constexpr uintptr_t gearFinish = 0x3b5090;
constexpr uintptr_t gearAssemble = 0x350c00;
constexpr uintptr_t springsPass = 0xd60830;
constexpr uintptr_t loaderPoolOffset = 0x11918;
constexpr uintptr_t bucketFactory = 0xfc8f70;
constexpr uintptr_t pinBucket = 0x396db0;
constexpr uintptr_t findLoaderReturn = 0x11035e3;
constexpr uintptr_t bucketSpecReturn = 0xfb393f;
constexpr uintptr_t orderReturn = 0x1106ad7;
constexpr uintptr_t restoreHead = 0x1144415;
constexpr uintptr_t restoreTool = 0x11446c6;
constexpr uintptr_t releaseSpec = 0x1c6a9f0;
constexpr uintptr_t machineFactory = 0x1102c60;
constexpr uintptr_t assignStringEntry = 0x1cb77f0;
constexpr uintptr_t trailerSpecs = 0xfa0a90;
constexpr size_t trailerStride = 0x2a0, trailerName = 0x98;
constexpr uintptr_t profileFactory = 0xfc60b0;
constexpr uintptr_t loaderSpec = 0x1b4a4e0;
constexpr uintptr_t findLoaderEntry = 0xd28ab0;
constexpr uintptr_t bucketSpec = 0xfa17f0;
constexpr uintptr_t allocator = 0x1cfce40;
constexpr uintptr_t hookliftOwner = 0x1f4edf0;
constexpr uintptr_t hookliftSpec = 0x1b4c290;
constexpr uintptr_t hookliftReaderSlot = 0x1f1c030;
constexpr uintptr_t hookliftReader = 0x34e550;
constexpr size_t gearTune = 0xb48;
constexpr unsigned char profileStack = 0xf8;
constexpr uintptr_t vehicleTable=0x1f3f690, step=0x1f8200;
constexpr uintptr_t bucketTable=0x1f3ecd0, toolTable=0x1f3ff50, trailerTable=0x1f42350;
constexpr uintptr_t tipperTable=0x1f42e00;
constexpr size_t parent=0x1030;
constexpr size_t definition=0x1b30, bodies=0x1b40, contacts=0xf60, controls=0xb00;
constexpr uintptr_t parseFolders=0x46f720, boardGuard=0x20912c0, boardRows=0x20912e0;
constexpr uintptr_t refreshControls=0x963a00, controlsRevision=0x1d17380, unsavedBindings=0x208c2d8;
template<size_t N>
bool bytes(uintptr_t base, uintptr_t at, const char (&expected)[N]){
    return !memcmp(reinterpret_cast<const void*>(base+at),expected,N-1);
}
bool trailersMatch(uintptr_t base){
    // Check the game's trailer list, name, row size and extra profile argument.
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0xfaf4c8,"\xe8\xc3\x15\xff\xff") &&
           bytes(base,0xfaf4df,"\x48\x8b\x82\x80\x03\x00\x00\x48\x8b\xaa\x88\x03\x00\x00") &&
           bytes(base,0xfaf50f,"\x48\x8d\xb0\x98\x00\x00\x00") &&
           bytes(base,0xfaf544,"\x48\x81\xc6\xa0\x02\x00\x00") &&
           bytes(base,0xfc6527,"\x48\x83\xbc\x24\x60\x03\x00\x00\x00") &&
           bytes(base,0x1102f3e,"\x48\xc7\x44\x24\x20\x00\x00\x00\x00") &&
           bytes(base,0x1102f4f,"\xe8\x5c\x31\xec\xff");
}
bool matches(uintptr_t base){
    if(!base || !dirtycore::matchesImage(base))return false;
    const auto& b=game::staging3::profile;
    for(auto code:{&b.ground_height,&b.cell_at,&b.put_cell,&b.discharge})
        if(memcmp(reinterpret_cast<const void*>(base+code->rva),code->head,sizeof(code->head)))return false;
    return bytes(base,0x1f826a, "\x48\x8b\x83\x30\x1b\x00\x00") && // Definition
           bytes(base,0x1ba0a40, "\x48\x8b\x92\x40\x1b\x00\x00\xc5\xfe\x6f\x42\x60") &&
           bytes(base,0x1fcb2a, "\x49\x69\xc4\xe0\x00\x00\x00") && // Body stride
           bytes(base,0x1d44b5, "\x4d\x8b\x91\x00\x0b\x00\x00") &&
           bytes(base,0x1d450c, "\xc5\xfa\x10\x4c\x83\x50") &&
           bytes(base,0x350c94, "\x48\x8b\x9e\x68\x0f\x00\x00\x48\x2b\x9e\x60\x0f\x00\x00") &&
           bytes(base,0x1a576d5, "\x48\x8d\x05\xf4\x75\x4e\x00\x48\x89\x01") && // Bucket
           bytes(base,0x1a81725, "\x48\x8d\x05\x24\xe8\x4b\x00\x48\x89\x01") && // Tool
           bytes(base,0x165618, "\x48\x89\xa8\x30\x10\x00\x00") && // Tool carrier
           bytes(base,0x575c44, "\x48\x89\xb0\x30\x10\x00\x00") && // Hitch parent
           bytes(base,0x713825, "\x4c\x69\xeb\x78\x01\x00\x00") && // Material stride
           bytes(base,0x116dda8, "\x48\x8b\x96\x38\xd5\x01\x00");
}
// Keep wheel diagnostics independent of station and cab availability.
inline std::atomic<bool> diagnosticsEnabled{false};
bool diagnosticsMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0x3b5477, "\x48\x8b\x81\x60\x0f\x00\x00\x48\x63\xf2\x48\x89\xcb\x48\x69\xfe\xa0\x01\x00\x00") && // Contact stride
           bytes(base,0x3b54a8, "\x48\x8b\x93\xa8\x02\x00\x00\x4c\x8b\x83\x60\x0f\x00\x00") && // Spring
           bytes(base,0x3b54f3, "\x48\x8b\x83\xc0\x02\x00\x00\xc5\xfa\x59\xc3\xc5\xfa\x11\x04\xb0") && // Damper
           bytes(base,0x3bbeec, "\x4c\x8b\x97\x48\x04\x00\x00") && // Touch flags
           bytes(base,0x3c6721, "\x48\x8b\x91\x28\x01\x00\x00\xc5\xfa\x10\x3c\x82") && // Load
           bytes(base,0x5b8d30, "\x4b\x8d\x14\x76\x48\x8b\x8f\x60\x0f\x00\x00\x48\xc1\xe2\x05\x48\x03\x97\xf8\x00\x00\x00") && // Hub stride
           bytes(base,0x5b8d46, "\xc5\xf8\x10\x12\xc5\xf8\x10\x4a\x10\xc5\xf8\x10\x42\x20\xc5\xfd\x10\x6a\x40"); // Axes and center
}
// The format 2 draw method appends records to a shared vector. Check the
// caller and record layout here. Check the live slot when a client registers.
inline std::atomic<bool> poseEnabled{false};
constexpr uintptr_t drawSlot=vehicleTable+68*sizeof(void*), draw=0x1ed9c0;
constexpr size_t meshId=0x1a98;
bool poseMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0xedfbb1, "\x48\x8b\x80\x20\x02\x00\x00\x45\x84\xc0") && // Slot 68
           bytes(base,0xedfbc9, "\x48\x8d\x96\xf0\x69\x01\x00\x45\x0f\xb6\xc0\x4c\x89\xf9\xff\xd0") &&
           bytes(base,draw, "\x41\x57\x41\x56\x55\x57\x56\x53\x48\x83\xec\x38\x45\x84\xc0\x75\x11\x4c\x8b\x89\x30\x1b\x00\x00") &&
           bytes(base,0x1eda81, "\xe9\x4a\xb6\xff\xff") &&
           bytes(base,0x1ea728, "\x48\x8b\x96\xb8\x05\x00\x00\x48\x8d\x04\x80\x48\xc1\xe0\x04\x48\x8b\x0a\x4c\x8b\x0c\x01") && // Node name
           bytes(base,0x1eafc0, "\x48\x8b\xbe\xf8\x00\x00\x00\x4c\x8b\x8e\x00\x01\x00\x00") &&
           bytes(base,0x1eb064, "\x48\x83\xc7\x60\x49\x81\xc4\xa0\x01\x00\x00") && // Wheel stations
           bytes(base,0x1eb523, "\x8b\x86\x98\x1a\x00\x00") &&
           bytes(base,0x1eb7a9, "\x48\x89\x44\x24\x20\x4c\x8b\x86\xb8\x05\x00\x00\xe8\xd6\x04\x25\x00") &&
           bytes(base,0x44010e, "\x48\x8b\x48\x20\x48\x8b\x50\x18") &&
           bytes(base,0x44013a, "\x48\x6b\xc7\x2c\x4c\x8b\x9c\x24\x48\x02\x00\x00\x8b\x04\x02") && // Primitive to node
           bytes(base,0x4401f2, "\xc5\xf8\x11\x4b\x20") && // Third axis
           bytes(base,0x440226, "\xc5\xfd\x11\x43\x40\xc5\xf8\x77\xe8\x2d\x75\xff\xff") && // Position
           bytes(base,0x437819, "\x8b\x00\xc5\xfe\x7f\x03\xc4\xc1\x7e\x6f\x40\x20\x66\x89\x43\x78") &&
           bytes(base,0x437838, "\x66\x89\x53\x7a\xc5\xfe\x7f\x43\x40") &&
           bytes(base,0x43786e, "\xc7\x43\x6c\x03\x00\x00\x00") &&
           bytes(base,0x4379f6, "\x49\x81\xc0\x20\x01\x00\x00\xc4\xc1\x7e\x7f\x80\xe0\xfe\xff\xff"); // Draw stride
}
inline std::atomic<bool> machineryEnabled{false};
constexpr uintptr_t massSetter=0x176afa0, touching=0x1c0ac0, freeString=0x1cfcde0;
constexpr size_t values=0x1c10, bodySpecStride=0x1c0, bodyStride=0xe0;
bool machineryMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0x1f824b, "\xc4\xc1\x7e\x6f\x01\x41\x8b\x81\xe0\x00\x00\x00") && // Cab copy
           bytes(base,0x1d44d6, "\x4c\x8b\x99\x10\x1c\x00\x00") &&
           bytes(base,0x1d45ab, "\x48\x69\xc0\xd0\x00\x00\x00\x49\x63\x94\x02\xc8\x00\x00\x00\x48\x8b\x87\x10\x1c\x00\x00") &&
           bytes(base,0x1c1fff, "\x48\x69\xc3\xc0\x01\x00\x00\x48\x03\x42\x20\xc5\xfa\x10\x58\x20") && // Body mass
           bytes(base,0x48a8c0, "\x48\x8b\x41\x28\x48\x8b\x40\x38\xc3") && // Physics world
           bytes(base,0x1fc872, "\xe8\x49\xe0\x28\x00\x41\x8b\x8c\x24\x20\xff\xff\xff\x48\x8b\x90\xd8\x00\x00\x00\x89\xc8\x25\xff\xff\x7f\x00\x48\x3b\x02") &&
           bytes(base,0x1fc896, "\x48\x8b\x52\x10\x48\x8b\x04\xc2\xa8\x01\x0f\x85\x7c\x67\x00\x00\x3b\x88\x80\x00\x00\x00") &&
           bytes(base,0x1fc8b2, "\x48\x8b\x48\x58\x4c\x8d\x84\x24\xf0\x01\x00\x00\xba\x3f\x00\x00\x00\xe8\xd8\xe6\x56\x01") &&
           bytes(base,massSetter, "\x48\x81\xec\xd8\x00\x00\x00\xc5\xf8\x11\x74\x24\x70") &&
           bytes(base,0x176aff5, "\xc4\xc1\x7a\x5e\x00\x83\xe2\x38\xc4\xc1\x7a\x11\x41\x58") &&
           bytes(base,0x176b0f8, "\xc4\xc1\x78\x11\x41\x20") && // Inverse principal moments
           bytes(base,0x176b181, "\xc4\xc1\x78\x11\x41\x30") && // Inertia orientation
           bytes(base,touching, "\x48\x83\xec\x38\x4c\x8b\x4a\x08\x48\x89\xc8\x49\x83\xb9\x78\x26\x00\x00\x00") &&
           bytes(base,0x1c0add, "\x4d\x69\xc0\xe0\x00\x00\x00\x4d\x03\x81\x40\x1b\x00\x00\x41\x8b\x10") &&
           bytes(base,0x1c0af7, "\x49\x8d\x91\x68\x26\x00\x00\x41\xff\x91\x80\x26\x00\x00") &&
           bytes(base,freeString, "\xe9\xdb\xff\xff\xff");
}
constexpr uintptr_t grainSync=0xf60770, grainOwner=0x1250d30, grainRetire=0x142f340;
constexpr size_t grainPool=0x4b38, grainPending=0x24868, grainCounts=grainPool+0xc14;
bool transfersMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,grainSync, "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xa8\x00\x00\x00") && // GPU readback
           bytes(base,0xf6078c, "\x0f\xb6\xa9\x68\x48\x02\x00") &&
           bytes(base,0xf607a4, "\x40\x84\xed\x75\x27") &&
           bytes(base,0xf607d0, "\xc6\x81\x68\x48\x02\x00\x00\x48\x8d\xb9\x38\x4b\x00\x00") &&
           bytes(base,0xf607e6, "\xe8\x75\x4d\x4d\x00") &&
           bytes(base,0x10dc87c, "\x48\x8b\xab\x00\x50\x00\x00\x48\x8b\x83\x08\x50\x00\x00") && // Slot range
           bytes(base,0x10dc8a1, "\x4b\x8d\x44\x6d\x00\x48\xc1\xe0\x04\x48\x01\xc5\x8b\x45\x1c\x85\xc0\x74\xb4\xa8\x02\x75\xb0") && // 48 bytes per slot, state at +28
           bytes(base,0x10dc8ca, "\x8b\x45\x0c") && // Material at +12
           bytes(base,0x10dc8e7, "\x48\x89\xea\x48\x89\xd9\xe8\x3e\x44\x17\x00\x85\xc0\x0f\x89\x6e\xff\xff\xff") && // Skip owned grains
           bytes(base,grainOwner, "\x48\x83\xec\x48\x8b\x42\x2c\x49\x89\xd2\xa9\x00\x00\x00\x04\x74\x32") && // Owner tag
           bytes(base,0x1250d41, "\x4c\x8b\x89\x50\x64\x01\x00\x48\x8b\x91\x58\x64\x01\x00") &&
           bytes(base,0x1250d83, "\xe8\xc8\xf6\xff\xff\x85\xc0\x0f\x48\x44\x24\x3c") && // Position fallback
           bytes(base,0xfe7b6a, "\x49\x8b\x94\x24\x08\xd5\x01\x00\x41\x0f\x46\xc0\xc5\xfb\x10\x04\xc2\xc5\xfb\x5c\x05\xcd\xaf\xe4\x00\xc5\xfb\x11\x04\xc2") && // Volume debit
           bytes(base,0x1e32b50, "\x00\x00\x00\x60\xe1\x7a\x54\x3f") && // Cubic metres per grain
           bytes(base,0xfe7b88, "\x44\x89\xca\x49\x8d\x8c\x24\x38\x4b\x00\x00\x48\x83\xc5\x01\xe8\xa4\x77\x44\x00") && // Pool, slot and material
           bytes(base,grainRetire, "\x41\x56\x57\x56\x53\x48\x83\xec\x38\x4c\x8b\x91\xa0\x04\x00\x00\x41\x89\xd3") && // Retirement queue
           bytes(base,0x142f366, "\x45\x89\x1a\x49\x83\xc2\x08\x45\x89\x42\xfc\x4c\x89\x91\xa0\x04\x00\x00") &&
           bytes(base,0x142f378, "\x49\x8b\x91\xc8\x04\x00\x00\x49\x8b\x81\xd0\x04\x00\x00") &&
           bytes(base,0x142f3a0, "\x4b\x8d\x04\x5b\x48\xc1\xe0\x04\xc7\x44\x02\x1c\x00\x00\x00\x00\x41\x83\xf8\x0f") && // Clear state
           bytes(base,0x142f3b9, "\x49\x81\xc0\x04\x03\x00\x00\x43\x8b\x44\x81\x04\x85\xc0\x75\x27") && // Material count
           bytes(base,0x142a20d, "\x43\x83\x84\x8a\x14\x0c\x00\x00\x01") && // Append increments the material count
           bytes(base,0x142f3f0, "\x83\xe8\x01\x43\x89\x44\x81\x04") && // Removal decrements it
           bytes(base,0x11f6410, "\x47\x8b\x8c\x8f\x4c\x57\x00\x00") && // Count used for site volume
           bytes(base,0x1203dcc, "\x49\x8b\x87\x08\xd5\x01\x00\x4d\x8b\xa7\x90\xa5\x00\x00") && // Signed injections
           bytes(base,0x142f3c9, "\x41\x8b\x81\x54\x0c\x00\x00\x85\xc0\x74\x0a\x83\xe8\x01\x41\x89\x81\x54\x0c\x00\x00"); // Total count
}
// The writer saves the head placement's first string for delivered vehicles.
// The reader builds the head and its tool with separate factory calls.
inline std::atomic<bool> savesEnabled{false};
bool savesMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
           bytes(base,0xfc6159, "\x48\x8d\x57\x20\x48\x8d\x8b\xb0\x26\x00\x00\xe8\x87\x16\xcf\x00\x48\x8d\x8b\xd0\x26\x00\x00\x48\x89\xfa\xe8\x78\x16\xcf\x00") &&
           bytes(base,0x1106ad2, "\xe8\x89\xc1\xff\xff\x4c\x8b\x4c\x24\x38") &&
           bytes(base,0x11392b7, "\xe8\x94\x45\xfb\xff\x84\xc0\x74\x14") &&
           bytes(base,0x11392c0, "\x49\x8b\x87\xb8\x54\x01\x00\x48\x8d\x4e\x20\x48\x8b\x14\xd8\xe8\x1c\xe5\xb7\x00") &&
           bytes(base,0x1144410, "\xe8\x4b\xe8\xfb\xff\x48\x8b\x84\x24\x80\x03\x00\x00") &&
           bytes(base,0x11444ab, "\x48\x8b\x82\x38\x01\x00\x00\x48\x8b\x92\x30\x01\x00\x00") &&
           bytes(base,0x11446c1, "\xe8\x9a\xe5\xfb\xff\x48\x8b\x84\x24\xa0\x03\x00\x00");
}
bool importsMatch(uintptr_t base){
    return bytes(base,parseFolders, "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xf8\x00\x00\x00") &&
           bytes(base,0x46fef6, "\x48\x83\xc5\x28") &&
           bytes(base,0x472170, "\xe8\xab\xd5\xff\xff") &&
           bytes(base,0x55ae8b, "\x0f\xb6\x05\x2e\x64\xb3\x01") &&
           bytes(base,0x55aec8, "\x48\x8b\x15\x11\x64\xb3\x01") &&
           bytes(base,refreshControls, "\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x83\xec\x40") &&
           bytes(base,0x963a0e, "\xe8\x2d\x65\xaf\xff\x48\x39\x05\x66\x39\x3b\x01\x75\x0f") && // Cached revision
           bytes(base,0x963a2b, "\x48\x89\x05\x4e\x39\x3b\x01\xe8\xe9\xff\xb0\xff") &&
           bytes(base,0x963a3f, "\xe8\x0c\xe1\x6a\xff\x48\x8d\x4c\x24\x20\xe8\xa2\x00\x6d\xff") && // Build and bind
           bytes(base,0x339e4, "\x80\x3d\xed\x88\x05\x02\x00\x75\x0b"); // Unsaved player edits
}
}
