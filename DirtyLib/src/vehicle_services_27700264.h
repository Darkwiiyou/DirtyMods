#pragma once
// Exact Steam build 27700264. Only used after profile and file verification.
namespace dirtytipper::layout {
constexpr uintptr_t truckDrop=0x1af900;
constexpr uintptr_t binDrop=0x36b250;
constexpr uintptr_t placeTruck=0x1fc720;
constexpr uintptr_t physicsTick=0x4eaf40;
constexpr uintptr_t physicsWorld=0x4e6fb0;
constexpr uintptr_t bodyPose=0x4eba30;
constexpr uintptr_t setBinPose=0x371be0;
constexpr uintptr_t jointTable=0x1d249a0;
constexpr uintptr_t makeJoint=0x1655260;
constexpr uintptr_t addJoint=0x4e3500;
constexpr uintptr_t removeJoint=0x164c1a0;
constexpr Slot slots[]={
    {site3::vehicleTable+2*8,truckDrop}, {site3::vehicleTable+77*8,placeTruck},
    {site3::tipperTable+2*8,binDrop}, {site3::tipperTable+4*8,0x36b940},
    {0x1cfa1d0,jointTable-16}, {jointTable+6*8,makeJoint}
};
constexpr unsigned char truckHead[]={0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x28,0x48,0xc7,0x81,0xd8};
constexpr unsigned char binHead[]={0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x48,0x48,0x8d,0x81,0x90,0x15,0x0,0x0};
constexpr unsigned char placeHead[]={0x53,0x48,0x81,0xec,0x40,0x2,0x0,0x0,0xc5,0xf8,0x11,0xb4,0x24,0xa0,0x1,0x0,0x0,0xc5,0xf8};
constexpr unsigned char tickHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x88,0x0,0x0,0x0};
inline bool tipperMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
        site3::bytes(base,0x1af900,"\x41\x55\x41\x54\x55\x57\x56\x53\x48\x83\xec\x28\x48\xc7\x81\xd8") &&
        site3::bytes(base,0x36b250,"\x55\x57\x56\x53\x48\x83\xec\x48\x48\x8d\x81\x90\x15\x00\x00\x48") &&
        site3::bytes(base,0x1fc720,"\x53\x48\x81\xec\x40\x02\x00\x00\xc5\xf8\x11\xb4\x24\xa0\x01\x00") &&
        site3::bytes(base,0x4eaf40,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x88") &&
        site3::bytes(base,0x4e6fb0,"\x48\x8b\x41\x28\x48\x8b\x40\x38\xc3") &&
        site3::bytes(base,0x4eba30,"\x56\x53\x48\x81\xec\xa8\x00\x00\x00\x48\x8b\x42\x28\x48\x8b\x50") &&
        site3::bytes(base,0x371be0,"\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xa8\x01\x00\x00\xc5") &&
        site3::bytes(base,0x1655260,"\x57\x56\x53\x48\x81\xec\xd0\x00\x00\x00\xc5\xf8\x11\x74\x24\x30") &&
        site3::bytes(base,0x4e3500,"\x48\x83\xec\x38\x48\x8b\x02\x48\x8b\x40\x10\x49\x89\xc8\x48\x8d") &&
        site3::bytes(base,0x164c1a0,"\x55\x57\x56\x53\x48\x83\xec\x38\x48\x89\xce\x48\x8d\x49\x18\x48") &&
        site3::bytes(base,0x36b949,"\x44\x8b\x81\x10\x15\x00\x00\x48\x89\xcb\x48\x8d\x4c\x24\x20\x48") &&
        site3::bytes(base,0x36b95b,"\xe8\xd0\x00\x18\x00\xc5\xfe\x6f\x44\x24\x20\xc5\xfe\x7f\x83\x20") &&
        site3::bytes(base,0x3945cb,"\xc6\x86\x80\x15\x00\x00\x01\x48\x8b\x56\x08\x4c\x8d\x05\x41\x45") &&
        site3::bytes(base,0x3945dd,"\x48\x89\x9e\x60\x10\x00\x00\x48\x8d\x0d\x44\x45\x7f\x01\xe8\xe0") &&
        site3::bytes(base,0xc4dab7,"\x80\xb9\x20\x14\x00\x00\x00\x0f\x84\xfc\xfd\xff\xff\x4c\x63\x81") &&
        site3::bytes(base,0xc4dad5,"\x80\xb1\x6c\x16\x00\x00\x01\x48\x8d\x05\x18\x77\xfb\x00\x48\x8b") &&
        site3::bytes(base,0x36b3a2,"\x80\xbb\x6c\x16\x00\x00\x00\x75\x25\xc5\xf8\x57\xc0\xc5\xfa\x2a") &&
        site3::bytes(base,0x395604,"\x48\x8b\x05\xc5\x4b\x96\x01\x48\xc7\x41\x10\x00\x00\x00\x00\x48") &&
        site3::bytes(base,0x395622,"\xc7\x41\x28\x01\x00\x00\x00\xc6\x41\x2c\x01\xc5\xfd\x11\x51\x40") &&
        site3::bytes(base,0x395665,"\x48\x8b\x80\xd8\x00\x00\x00\x89\xca\x4c\x8b\x00\x81\xe2\xff\xff") &&
        site3::bytes(base,0x395689,"\x39\x8a\x80\x00\x00\x00\x4c\x0f\x44\xea\x48\x8b\x93\x20\x12\x00") &&
        site3::bytes(base,0x3956e1,"\xe8\x7a\xfb\x2b\x01\x4c\x8b\xab\x28\x15\x00\x00\x48\x89\xc5\x49") &&
        site3::bytes(base,0x395725,"\xe8\xd6\xdd\x14\x00\xe9\xd3\xf3\xff\xff\x90\x4d\x85\xed\x0f\x84") &&
        site3::bytes(base,0x395769,"\x48\x8d\x88\xa8\x02\x00\x00\x48\x8b\x52\x40\x48\x89\x54\x24\x78") &&
        site3::bytes(base,0x39577e,"\xe8\x1d\x6a\x2b\x01\x48\x8b\xab\x28\x15\x00\x00\x48\x8b\x4d\x40");
}
constexpr uintptr_t tipperMatchChecks[]={0x1af900,0x36b250,0x1fc720,0x4eaf40,0x4e6fb0,0x4eba30,0x371be0,0x1655260,0x4e3500,0x164c1a0,0x36b949,0x36b95b,0x3945cb,0x3945dd,0xc4dab7,0xc4dad5,0x36b3a2,0x395604,0x395622,0x395665,0x395689,0x3956e1,0x395725,0x395769,0x39577e};
}
namespace dirtyroad::layout {
constexpr uintptr_t assembly=0x432d00;
constexpr uintptr_t gearbox=0x4170d0;
constexpr uintptr_t assemblyCall=0x1f3db9;
constexpr uintptr_t gearboxCall=0x1ce56a;
constexpr uintptr_t driveSpec=0x1110;
constexpr uintptr_t rig=0x1df0;
constexpr uintptr_t bindingOffset=0x1a8;
constexpr uintptr_t steering=0xd4;
constexpr unsigned char assemblyHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x88,0x4,0x0,0x0};
constexpr unsigned char gearboxHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0xf8,0x0,0x0,0x0};
inline bool roadMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
        site3::bytes(base,0x432d00,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x88") &&
        site3::bytes(base,0x4170d0,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xf8") &&
        site3::bytes(base,0x1f3db9,"\xe8\x42\xef\x23\x00\x4d\x85\xe4\x74\x30\x48\x8b\xbc\x24\xb0\x0b") &&
        site3::bytes(base,0x1ce56a,"\xe8\x61\x8b\x24\x00\xc5\xfa\x10\x4c\x24\x40\xc5\xf8\x57\xc0\xc5") &&
        site3::bytes(base,0x4331cd,"\x48\x8d\x04\xbf\x48\xc1\xe0\x04\x49\x03\x04\x24\xc5\xf8\x11\x83") &&
        site3::bytes(base,0x432f1b,"\x48\x69\xc1\xc0\x01\x00\x00\x48\x03\x86\x80\x0f\x00\x00\xc4\xc1") &&
        site3::bytes(base,0x1ce55b,"\x48\x8d\x87\x10\x11\x00\x00\x48\x89\x44\x24\x20\xc5\xf8\x77\xe8") &&
        site3::bytes(base,0x4173c4,"\x8b\x46\x14\x01\xff\x8d\x2c\x00\x41\x89\xea\x41\x29\xfa\x39\xfd") &&
        site3::bytes(base,0x4176d3,"\xc5\xfa\x11\x82\xd4\x00\x00\x00\xc5\xfa\x11\x82\x94\x02\x00\x00") &&
        site3::bytes(base,0x1e80d3,"\x49\x8b\x85\xf0\x1d\x00\x00\xc5\xfe\x6f\x83\x00\x06\x00\x00\x4c") &&
        site3::bytes(base,0x49bf0a,"\x48\x8b\x85\xa8\x01\x00\x00\xc4\xe2\x79\x18\x25\xb6\xbc\x6f\x01") &&
        site3::bytes(base,0x49f609,"\x48\x83\xc0\x10\xc7\x04\x8e\x01\x00\x00\x00\x48\x39\xd0\x75\xed");
}
constexpr uintptr_t roadMatchChecks[]={0x432d00,0x4170d0,0x1f3db9,0x1ce56a,0x4331cd,0x432f1b,0x1ce55b,0x4173c4,0x4176d3,0x1e80d3,0x49bf0a,0x49f609};
}
namespace dirtypanel::layout {
constexpr uintptr_t panel=0x11f41f0;
constexpr uintptr_t row=0x11f18e0;
constexpr uintptr_t measureCall=0x11fe3af;
constexpr uintptr_t drawCall=0x11fec5f;
constexpr uintptr_t contextOffset=0xd0;
constexpr unsigned char panelHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x18,0x5,0x0,0x0};
inline bool panelMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
        site3::bytes(base,0x11f41f0,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x18") &&
        site3::bytes(base,0x11f18e0,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x98") &&
        site3::bytes(base,0x11fe3af,"\xe8\x3c\x5e\xff\xff\x80\xbc\x24\xb0\x0a\x00\x00\x00\x0f\x84\x2c") &&
        site3::bytes(base,0x11fec5f,"\xe8\x8c\x55\xff\xff\xe8\xc7\xd6\x54\x00\xb9\x03\x00\x00\x00\xe8") &&
        site3::bytes(base,0x11f4b66,"\x49\x8b\x4e\x08\x44\x89\xe3\x4c\x8d\xbc\x24\x50\x03\x00\x00\x48") &&
        site3::bytes(base,0x11f4c38,"\x49\x8b\xb6\xd0\x00\x00\x00\xe8\x9c\x39\x09\x00\x48\x8b\x94\x24") &&
        site3::bytes(base,0x11f1912,"\x48\x8b\xbc\x24\x00\x01\x00\x00\x4c\x8b\x31\x4c\x8b\xac\x24\x08") &&
        site3::bytes(base,0x11f4d2a,"\xe8\xb1\xcb\xff\xff\x48\x89\xe9\xe8\x79\xc6\x8f\x00\x4c\x89\xf9");
}
constexpr uintptr_t panelMatchChecks[]={0x11f41f0,0x11f18e0,0x11fe3af,0x11fec5f,0x11f4b66,0x11f4c38,0x11f1912,0x11f4d2a};
}
