#pragma once
// Exact Steam build 27535554. Only used after profile and file verification.
namespace dirtytipper::layout {
constexpr uintptr_t truckDrop=0x1d6050;
constexpr uintptr_t binDrop=0x342f90;
constexpr uintptr_t placeTruck=0x21d8c0;
constexpr uintptr_t physicsTick=0x4b6d50;
constexpr uintptr_t physicsWorld=0x4b1ca0;
constexpr uintptr_t bodyPose=0x4b4180;
constexpr uintptr_t setBinPose=0x34a1b0;
constexpr uintptr_t jointTable=0x1f47480;
constexpr uintptr_t makeJoint=0x1780660;
constexpr uintptr_t addJoint=0x4afc60;
constexpr uintptr_t removeJoint=0x17775a0;
constexpr Slot slots[]={
    {site3::vehicleTable+2*8,truckDrop}, {site3::vehicleTable+76*8,placeTruck},
    {site3::tipperTable+2*8,binDrop}, {site3::tipperTable+4*8,0x343650},
    {0x1f1ced0,jointTable-16}, {jointTable+6*8,makeJoint}
};
constexpr unsigned char truckHead[]={0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x28,0x48,0xc7,0x81,0xd8};
constexpr unsigned char binHead[]={0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x48,0x48,0x8d,0x81,0x90,0x15,0x0,0x0};
constexpr unsigned char placeHead[]={0x56,0x53,0x48,0x81,0xec,0x38,0x2,0x0,0x0,0xc5,0xf8,0x11,0xb4,0x24,0x90,0x1,0x0,0x0,0xc5};
constexpr unsigned char tickHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x88,0x0,0x0,0x0};
inline bool tipperMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
        site3::bytes(base,0x1d6050,"\x41\x55\x41\x54\x55\x57\x56\x53\x48\x83\xec\x28\x48\xc7\x81\xd8") &&
        site3::bytes(base,0x342f90,"\x55\x57\x56\x53\x48\x83\xec\x48\x48\x8d\x81\x90\x15\x00\x00\x48") &&
        site3::bytes(base,0x21d8c0,"\x56\x53\x48\x81\xec\x38\x02\x00\x00\xc5\xf8\x11\xb4\x24\x90\x01") &&
        site3::bytes(base,0x4b6d50,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x88") &&
        site3::bytes(base,0x4b1ca0,"\x48\x8b\x41\x28\x48\x8b\x40\x38\xc3") &&
        site3::bytes(base,0x4b4180,"\x53\x48\x83\xec\x20\x48\x8b\x42\x28\x48\x8b\x50\x38\x44\x89\x44") &&
        site3::bytes(base,0x34a1b0,"\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x78\x01\x00\x00\xc5") &&
        site3::bytes(base,0x1780660,"\x57\x56\x53\x48\x81\xec\xd0\x00\x00\x00\xc5\xf8\x11\x74\x24\x30") &&
        site3::bytes(base,0x4afc60,"\x48\x83\xec\x38\x48\x8b\x02\x48\x8b\x40\x10\x49\x89\xc8\x48\x8d") &&
        site3::bytes(base,0x17775a0,"\x55\x57\x56\x53\x48\x83\xec\x38\x48\x89\xce\x48\x8d\x49\x18\x48") &&
        site3::bytes(base,0x343659,"\x44\x8b\x81\x10\x15\x00\x00\x48\x89\xcb\x48\x8d\x4c\x24\x20\x48") &&
        site3::bytes(base,0x34366b,"\xe8\x10\x0b\x17\x00\xc5\xfe\x6f\x44\x24\x20\xc5\xfe\x7f\x83\x20") &&
        site3::bytes(base,0x36831b,"\xc6\x86\x80\x15\x00\x00\x01\x48\x8b\x56\x08\x4c\x8d\x05\x63\x89") &&
        site3::bytes(base,0x36832d,"\x48\x89\x9e\x50\x10\x00\x00\x48\x8d\x0d\x66\x89\xa0\x01\xe8\x50") &&
        site3::bytes(base,0xd2fb77,"\x80\xb9\x20\x14\x00\x00\x00\x0f\x84\xfc\xfd\xff\xff\x4c\x63\x81") &&
        site3::bytes(base,0xd2fb95,"\x80\xb1\x6c\x16\x00\x00\x01\x48\x8d\x05\x50\x18\x0f\x01\x48\x8b") &&
        site3::bytes(base,0x3430e2,"\x80\xbb\x6c\x16\x00\x00\x00\x75\x25\xc5\xf8\x57\xc0\xc5\xfa\x2a") &&
        site3::bytes(base,0x36c8ae,"\x48\x8b\x05\x1b\x06\xbb\x01\x48\xc7\x41\x10\x00\x00\x00\x00\x48") &&
        site3::bytes(base,0x36c8cc,"\xc7\x41\x28\x01\x00\x00\x00\xc6\x41\x2c\x01\xc5\xfd\x11\x51\x40") &&
        site3::bytes(base,0x36c90f,"\x48\x8b\x80\xd8\x00\x00\x00\x89\xca\x4c\x8b\x00\x81\xe2\xff\xff") &&
        site3::bytes(base,0x36c933,"\x3b\x8a\x80\x00\x00\x00\x48\x0f\x44\xf2\x48\x8b\x93\x20\x12\x00") &&
        site3::bytes(base,0x36c98b,"\xe8\xd0\x3c\x41\x01\x48\x8b\xb3\x28\x15\x00\x00\x49\x89\xc5\x48") &&
        site3::bytes(base,0x36c9d0,"\xe8\x8b\x32\x14\x00\xe9\x27\xf5\xff\xff\x66\x0f\x1f\x44\x00\x00") &&
        site3::bytes(base,0x36ca19,"\x48\x8d\x88\xa8\x02\x00\x00\x48\x8b\x52\x40\x48\x89\x54\x24\x78") &&
        site3::bytes(base,0x36ca2e,"\xe8\x6d\xab\x40\x01\x48\x8b\xb3\x28\x15\x00\x00\x48\x8b\x4e\x40");
}
constexpr uintptr_t tipperMatchChecks[]={0x1d6050,0x342f90,0x21d8c0,0x4b6d50,0x4b1ca0,0x4b4180,0x34a1b0,0x1780660,0x4afc60,0x17775a0,0x343659,0x34366b,0x36831b,0x36832d,0xd2fb77,0xd2fb95,0x3430e2,0x36c8ae,0x36c8cc,0x36c90f,0x36c933,0x36c98b,0x36c9d0,0x36ca19,0x36ca2e};
}
namespace dirtyroad::layout {
constexpr uintptr_t assembly=0x3fdc60;
constexpr uintptr_t gearbox=0x3d8150;
constexpr uintptr_t assemblyCall=0x215d09;
constexpr uintptr_t gearboxCall=0x1e7894;
constexpr uintptr_t driveSpec=0xff8;
constexpr uintptr_t rig=0x1c90;
constexpr uintptr_t bindingOffset=0x198;
constexpr uintptr_t steering=0xb4;
constexpr unsigned char assemblyHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x88,0x4,0x0,0x0};
constexpr unsigned char gearboxHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0xe8,0x0,0x0,0x0};
inline bool roadMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
        site3::bytes(base,0x3fdc60,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x88") &&
        site3::bytes(base,0x3d8150,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xe8") &&
        site3::bytes(base,0x215d09,"\xe8\x52\x7f\x1e\x00\x4d\x85\xff\x74\x40\x48\x8b\x4c\x24\x50\x4c") &&
        site3::bytes(base,0x1e7894,"\xe8\xb7\x08\x1f\x00\xc5\xfa\x10\x4c\x24\x40\xc5\xf8\x57\xc0\xc5") &&
        site3::bytes(base,0x3fe044,"\x48\x8d\x04\x7f\x48\xc1\xe0\x04\x49\x03\x45\x00\x8b\x48\x1c\xc5") &&
        site3::bytes(base,0x3fde4e,"\x48\x69\xc2\xa0\x01\x00\x00\x49\x03\x86\x80\x0f\x00\x00\x89\x08") &&
        site3::bytes(base,0x1e7885,"\x48\x8d\x87\xf8\x0f\x00\x00\x48\x89\x44\x24\x20\xc5\xf8\x77\xe8") &&
        site3::bytes(base,0x3d8424,"\x8b\x43\x14\x01\xc9\x44\x8d\x04\x00\x45\x89\xc6\x41\x29\xce\x44") &&
        site3::bytes(base,0x3d8685,"\xc4\xc1\x7a\x11\x85\xb4\x00\x00\x00\xc4\xc1\x7a\x11\x85\x54\x02") &&
        site3::bytes(base,0x207ba4,"\x49\x8b\xbe\x90\x1c\x00\x00\x88\x94\x24\xef\x02\x00\x00\x48\x8b") &&
        site3::bytes(base,0x459dd1,"\x49\x8b\x95\xa0\x01\x00\x00\x49\x8b\x85\x98\x01\x00\x00\xc4\x62") &&
        site3::bytes(base,0x45d26e,"\x48\x83\xc0\x0c\x43\xc7\x04\x87\x01\x00\x00\x00\x48\x39\xc1\x75");
}
constexpr uintptr_t roadMatchChecks[]={0x3fdc60,0x3d8150,0x215d09,0x1e7894,0x3fe044,0x3fde4e,0x1e7885,0x3d8424,0x3d8685,0x207ba4,0x459dd1,0x45d26e};
}
namespace dirtypanel::layout {
constexpr uintptr_t panel=0x1321d00;
constexpr uintptr_t row=0x1321280;
constexpr uintptr_t measureCall=0x132bfa0;
constexpr uintptr_t drawCall=0x132c82c;
constexpr uintptr_t contextOffset=0xc8;
constexpr unsigned char panelHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x88,0x5,0x0,0x0};
inline bool panelMatch(uintptr_t base){
    return base && dirtycore::matchesImage(base) &&
        site3::bytes(base,0x1321d00,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x88") &&
        site3::bytes(base,0x1321280,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xe8") &&
        site3::bytes(base,0x132bfa0,"\xe8\x5b\x5d\xff\xff\x80\xbc\x24\xc0\x07\x00\x00\x00\x0f\x84\x71") &&
        site3::bytes(base,0x132c82c,"\xe8\xcf\x54\xff\xff\xe8\xfa\xae\x54\x00\xb9\x03\x00\x00\x00\xe8") &&
        site3::bytes(base,0x132253d,"\x48\x8b\x73\x08\x4c\x8b\x9e\x68\x57\x01\x00\x4d\x85\xdb\x0f\x84") &&
        site3::bytes(base,0x1322891,"\x48\x8b\xbb\xc8\x00\x00\x00\x48\x8b\x6b\x10\xe8\x2f\xba\x09\x00") &&
        site3::bytes(base,0x13212dc,"\x48\x8b\xac\x24\x50\x01\x00\x00\x48\x8b\xb4\x24\x60\x01\x00\x00") &&
        site3::bytes(base,0x1322990,"\xe8\xeb\xe8\xff\xff\x48\x8d\x8c\x24\xe0\x03\x00\x00\xe8\x6e\x0f");
}
constexpr uintptr_t panelMatchChecks[]={0x1321d00,0x1321280,0x132bfa0,0x132c82c,0x132253d,0x1322891,0x13212dc,0x1322990};
}
