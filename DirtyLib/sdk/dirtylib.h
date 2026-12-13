#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Win64 ABI. All text is UTF-8. IDs use ASCII letters, digits, dot, dash or underscore.
   Process-lifetime clients. All registration strings are copied. Call outside DllMain. */
typedef void (*DirtyAction)(int value);
typedef struct DirtyApi {
    uint32_t size, version;
    /* Same ID in the board, station and delivery. Delivery=0 adds a listing only.
       Existing stock listings keep their game price unless explicitly overridden. */
    int (*offer)(const char* owner,const char* vehicle,const char* description,float price,int delivery);
    int (*price)(const char* owner,const char* vehicle,float price);
    /* initial=-1 for an action, 0/1 for a persistent checkbox. An action host can invoke it. */
    int (*menu)(const char* owner,const char* key,const char* label,int initial,DirtyAction callback);
    int (*setting)(const char* owner,const char* key,int fallback);
    int (*saveSetting)(const char* owner,const char* key,int value);
    void (*openMenu)(void); /* Legacy ABI slot. No-op. */
    int (*gradePanel)(int toggle);
    /* A named control axis declared in the vehicle definition. Set to [-1,1]. */
    int (*axis)(const char* owner,const char* vehicle,const char* control,float value);
    void (*enableDt10Grade)(void);
    /* 0 absent, 1 queued, 2 applied by native station adapter. */
    int (*offerState)(const char* owner,const char* vehicle);
} DirtyApi;
/* Optional export DirtyLib_RegisterTrailerOfferV1. Registers an independently orderable
   profile item in the native station trailer group. Physics is defined by the item. */
typedef int (*DirtyRegisterTrailerOfferV1)(const char* owner,const char* id,const char* description,float price);
typedef const DirtyApi* (*DirtyGetApi)(uint32_t);
#ifdef __cplusplus
}
#endif


