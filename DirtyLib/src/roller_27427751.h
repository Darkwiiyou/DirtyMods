#pragma once
// Only used after verification of both staging3 files and the site layout.
namespace roller274 {
constexpr uintptr_t panelCaller=0x1378043, panelCallerAlt=0x13788d2;
constexpr size_t boxesOffset=0x25ef0, maskOffset=0x25f20, blocksOffset=0x16138, wetPackOffset=0x327c;
constexpr size_t idsAt=0x138, slotsAt=0x1c8, vectorsAt=0x1d0, endAt=0x258, idLimitAt=0x248, slotLimitAt=0x238;
constexpr char callBytes[]="\x24\x28\xe8\xf9\x1d\xfd\xff\x48";
constexpr uintptr_t panel=0x136dd30,row=0x136d2b0,translate=0x1403af0;
constexpr uintptr_t bodies=0x11832f0,packer=0x1157d90,packCall=0x1185f92,wetness=0x1b9adc0;
constexpr unsigned char panelHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0xf8};
constexpr unsigned char bodyHead[]={0x41,0x57,0xb8,0x48,0x4a,0,0,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56};
bool panelMatch(uintptr_t base){
    using site3::bytes;
    return base&&dirtycore::matchesImage(base)&&!memcmp(reinterpret_cast<void*>(base+panel),panelHead,sizeof panelHead)&&
        bytes(base,row,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xe8")&&
        bytes(base,0x136f547,"\x48\x8b\xbb\xc8\x00\x00\x00")&&
        bytes(base,0x1377d36,"\xc4\xe3\xd1\x22\xcb\x01")&&
        bytes(base,0x136d30c,"\x48\x8b\xbc\x24\x50\x01\x00\x00\x48\x8b\xac\x24\x60\x01\x00\x00")&&
        bytes(base,0x136c34c,"\x48\x8b\x42\x08\x48\x8b\x32")&&
        bytes(base,0x136f68a,"\xe8\x21\xdc\xff\xff")&&bytes(base,0x136f96a,"\xe8\x41\xd9\xff\xff")&&
        bytes(base,0x137803e,"\xe8\xed\x5c\xff\xff")&&bytes(base,0x13788cd,"\xe8\x5e\x54\xff\xff")&&
        bytes(base,translate,"\x53\x48\x83\xec\x40\x48\x8d\x05\xe4\xf1\xa3\x00")&&
        bytes(base,0x1373cd8,"\x48\x8b\x4c\x28\x20");
}
bool packingMatch(uintptr_t base){
    using site3::bytes;
    return base&&dirtycore::matchesImage(base)&&!memcmp(reinterpret_cast<void*>(base+bodies),bodyHead,sizeof bodyHead)&&
        bytes(base,0x120d714,"\xe8\xd7\x5b\xf7\xff")&&
        bytes(base,0x1184880,"\x49\x69\xc7\xb0\x00\x00\x00\x48\x03\x83\xf0\x5e\x02\x00")&&
        bytes(base,0x1188cae,"\x41\x81\xe5\xff\xff\x7f\x00")&&
        bytes(base,0x1185056,"\x48\x8b\x8c\x24\x28\x01\x00\x00\x48\x8b\x41\x08\x48\x3b\x41\x10")&&
        bytes(base,0x11846ef,"\x48\x89\x84\x24\xd0\x01\x00\x00\x4c\x89\xbc\x24\x58\x02\x00\x00")&&
        bytes(base,0x1188390,"\xc4\xc1\x7a\x6f\x44\x24\x50\xc5\xfa\x7f\x84\x24\xb0\x08\x00\x00")&&
        bytes(base,0x1185bf2,"\x48\x8b\x84\x24\xc8\x01\x00\x00\x8b\x3c\xb0")&&
        bytes(base,0x1184f9f,"\x48\x8b\x84\x24\x38\x01\x00\x00\x48\x83\xc5\x04\x42\x8b\x04\xb8")&&
        bytes(base,0x1185b10,"\x48\x8b\x4c\x24\x70\x48\x83\xc6\x01\x48\x81\xc7\xb0\x00\x00\x00")&&
        bytes(base,0x1185bd6,"\x48\x8b\x83\x20\x5f\x02\x00")&&
        bytes(base,0x1185f52,"\xc7\x44\x24\x30\x00\x00\x00\x00")&&
        bytes(base,packCall-2,callBytes)&&
        bytes(base,packer,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x38")&&
        bytes(base,0x115821f,"\xc5\xfa\x10\xa4\x24\xb0\x01\x00\x00")&&
        bytes(base,0x1157e11,"\x0f\xb6\xb1\x5a\x60\x01\x00")&&
        bytes(base,0x1157e38,"\x48\x8b\x89\x38\x61\x01\x00\x01\xd0\x89\xc0\x48\x8d\x04\xc0")&&
        bytes(base,0x1157e47,"\x48\x8d\x04\xc1\x80\x78\x30\x00")&&
        bytes(base,0x1158588,"\xc5\xfa\x5e\x84\x24\xb0\x01\x00\x00")&&
        bytes(base,wetness,"\xc5\xf8\x57\xc0\xc5\xfa\x10\x4a\x1c\xc5\xfa\x10\x99\xc8\x2d\x00")&&
        bytes(base,0x1372e13,"\x4c\x8b\xb8\x18\x32\x00\x00\xc5\x7a\x10\x90\x7c\x32\x00\x00")&&
        bytes(base,0x1372e63,"\x41\x80\x7f\x40\x00");
}
}
