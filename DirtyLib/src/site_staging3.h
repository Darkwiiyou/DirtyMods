#pragma once
#ifdef DIRTYLIB_27489676
#include "site_27489676.h"
#elif defined(DIRTYLIB_27397682)
#include "site_27397682.h"
#else
#include "site_27427751.h"
#endif

namespace site3 {
#ifdef DIRTYLIB_27489676
constexpr size_t controlStride=0xd0, controlValue=0xc8, modelResource=0x5b8;
constexpr size_t spring=0x2a8, damper=0x2c0, wheelTouch=0x448;
constexpr size_t trailerList=0x380, loaderBucket=0x1080, loaderDefinition=0x11f0;
constexpr size_t hookliftSize=0x9e0;
constexpr unsigned char hookliftStack=0x78;
#else
constexpr size_t controlStride=0xb0, controlValue=0xa8, modelResource=0x588;
constexpr size_t spring=0x278, damper=0x290, wheelTouch=0x418;
constexpr size_t trailerList=0x370, loaderBucket=0x1040, loaderDefinition=0x11b0;
constexpr size_t hookliftSize=0x9d0;
constexpr unsigned char hookliftStack=0x68;
#endif
}
