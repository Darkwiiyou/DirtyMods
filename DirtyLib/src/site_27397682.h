#pragma once
#include "staging_27397682.h"

// Offsets for the format 2 machine and its definition are independent of
// the session fields. Check the instructions before enabling site services.
namespace site3 {
constexpr uintptr_t vehicleTable=0x1f02630, step=0x1ef810;
constexpr uintptr_t trailerTable=0x1f052c0;
constexpr size_t parent=0xff0;
constexpr size_t definition=0x1930, bodies=0x1940, contacts=0xf20, controls=0x910;
constexpr uintptr_t parseFolders=0x459da0, boardGuard=0x2052280, boardRows=0x20522a0;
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
           bytes(base,0x55e844,"\x48\x89\xb0\xf0\x0f\x00\x00") && // Hitch parent
           bytes(base,0x6fbea5,"\x4c\x69\xeb\x70\x01\x00\x00") && // Material stride
           bytes(base,0x114c968,"\x48\x8b\x96\x98\xd0\x01\x00");
}
bool importsMatch(uintptr_t base){
    return bytes(base,parseFolders,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xf8\x00\x00\x00") &&
           bytes(base,0x45a576,"\x48\x83\xc5\x28") &&
           bytes(base,0x45c7f0,"\xe8\xab\xd5\xff\xff") &&
           bytes(base,0x543acb,"\x0f\xb6\x05\xae\xe7\xb0\x01") &&
           bytes(base,0x543b08,"\x48\x8b\x15\x91\xe7\xb0\x01");
}
}