#pragma once
// Only used after verification of both staging3 files and the site layout.
namespace roller274 {
constexpr uintptr_t panelCaller=0x138dcc8, panelCallerAlt=0x138e551;
constexpr size_t boxesOffset=0x25fb0, maskOffset=0x25fe0, blocksOffset=0x161d8, wetPackOffset=0x329c;
constexpr size_t idsAt=0x138, slotsAt=0x1d0, vectorsAt=0x1d8, endAt=0x260, idLimitAt=0x250, slotLimitAt=0x248;
constexpr char callBytes[]="\x24\x28\xe8\xf9\x0b\xfd\xff\x48";
constexpr uintptr_t panel=0x1383a30,row=0x1382fb0,translate=0x1419730;
constexpr uintptr_t bodies=0x1198330,packer=0x116bb50,packCall=0x119af52,wetness=0x1bb1a00;
constexpr unsigned char panelHead[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0xf8};
constexpr unsigned char bodyHead[]={0x41,0x57,0xb8,0x48,0x4a,0,0,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56};
bool panelMatch(uintptr_t base){
    using site3::bytes;
    return base&&dirtycore::matchesImage(base)&&!memcmp(reinterpret_cast<void*>(base+panel),panelHead,sizeof panelHead)&&
        bytes(base,row,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\xe8")&&
        bytes(base,0x138524e,"\x48\x8b\xbb\xc8\x00\x00\x00")&&
        bytes(base,0x138d9c3,"\xc4\xe3\xd1\x22\xcb\x01")&&
        bytes(base,0x138300c,"\x48\x8b\xbc\x24\x50\x01\x00\x00\x48\x8b\xac\x24\x60\x01\x00\x00")&&
        bytes(base,0x138204c,"\x48\x8b\x42\x08\x48\x8b\x32")&&
        bytes(base,0x1385391,"\xe8\x1a\xdc\xff\xff")&&bytes(base,0x138566a,"\xe8\x41\xd9\xff\xff")&&
        bytes(base,0x138dcc3,"\xe8\x68\x5d\xff\xff")&&bytes(base,0x138e54c,"\xe8\xdf\x54\xff\xff")&&
        bytes(base,translate,"\x53\x48\x83\xec\x40\x48\x8d\x05\x04\x16\xa4\x00")&&
        bytes(base,0x13896e8,"\x48\x8b\x4c\x28\x20");
}
bool packingMatch(uintptr_t base){
    using site3::bytes;
    return base&&dirtycore::matchesImage(base)&&!memcmp(reinterpret_cast<void*>(base+bodies),bodyHead,sizeof bodyHead)&&
        bytes(base,0x1222fb4,"\xe8\x77\x53\xf7\xff")&&
        bytes(base,0x11998c0,"\x49\x69\xc5\xb0\x00\x00\x00\x48\x03\x83\xb0\x5f\x02\x00")&&
        bytes(base,0x119da2e,"\x41\x81\xe5\xff\xff\x7f\x00")&&
        bytes(base,0x119a07f,"\x48\x8b\x8c\x24\x20\x01\x00\x00\x48\x8b\x41\x08\x48\x3b\x41\x10")&&
        bytes(base,0x119972f,"\x48\x89\x84\x24\xd8\x01\x00\x00\x4c\x89\xbc\x24\x60\x02\x00\x00")&&
        bytes(base,0x119d130,"\xc4\xc1\x7a\x6f\x44\x24\x50\xc5\xfa\x7f\x84\x24\xb0\x08\x00\x00")&&
        bytes(base,0x119abb2,"\x48\x8b\x84\x24\xd0\x01\x00\x00\x8b\x3c\xb0")&&
        bytes(base,0x1199fbf,"\x48\x8b\x84\x24\x38\x01\x00\x00\x48\x83\xc5\x04\x42\x8b\x04\xa8")&&
        bytes(base,0x119aaf0,"\x48\x8b\x4c\x24\x70\x48\x83\xc6\x01\x48\x81\xc7\xb0\x00\x00\x00")&&
        bytes(base,0x119ab96,"\x48\x8b\x83\xe0\x5f\x02\x00")&&
        bytes(base,0x119af12,"\xc7\x44\x24\x30\x00\x00\x00\x00")&&
        bytes(base,packCall-2,callBytes)&&
        bytes(base,packer,"\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x38")&&
        bytes(base,0x116bfdf,"\xc5\xfa\x10\xa4\x24\xb0\x01\x00\x00")&&
        bytes(base,0x116bbd1,"\x0f\xb6\xb1\xfa\x60\x01\x00")&&
        bytes(base,0x116bbf8,"\x48\x8b\x89\xd8\x61\x01\x00\x01\xd0\x89\xc0\x48\x8d\x04\xc0")&&
        bytes(base,0x116bc07,"\x48\x8d\x04\xc1\x80\x78\x30\x00")&&
        bytes(base,0x116c348,"\xc5\xfa\x5e\x84\x24\xb0\x01\x00\x00")&&
        bytes(base,wetness,"\xc5\xf8\x57\xc0\xc5\xfa\x10\x4a\x1c\xc5\xfa\x10\x99\xe8\x2d\x00")&&
        bytes(base,0x1388a03,"\x4c\x8b\xb8\x38\x32\x00\x00\xc5\x7a\x10\x90\x9c\x32\x00\x00")&&
        bytes(base,0x1388a53,"\x41\x80\x7f\x40\x00");
}
}
