#pragma once
#include "dirtymaterials.h"
#ifdef __cplusplus
extern "C" {
#endif
/* DirtyLib_GetOutletAPI(1). Vertical discharge from a point 1..40 metres
   above the terrain, on the solo game thread. Quantities are grain counts.
   Reserve must durably debit the full reservation before returning 1.
   Settle returns 1 after refunding unaccepted grains. Both run synchronously.
   Do not change sites or advance the game in either callback. */
typedef struct DirtyOutletRequest {
    uint32_t size, count;
    uint64_t site;
    float x,z,height;
    const char* material;
    void* context;
    int (*reserve)(void* context,uint32_t reserved,double kgPerGrain);
    int (*settle)(void* context,uint32_t reserved,uint32_t accepted,double kgPerGrain);
} DirtyOutletRequest;
typedef struct DirtyOutletReceipt {
    uint32_t size,reserved,accepted,recoveryRequired;
    double acceptedKg;
} DirtyOutletReceipt;
typedef struct DirtyOutletApi {
    uint32_t size,version;
    /* DMAT_OK allows zero or partial acceptance. A recoveryRequired receipt
       blocks further emissions for the process. Never replay it automatically. */
    int (*emit)(const DirtyOutletRequest*,DirtyOutletReceipt*);
} DirtyOutletApi;
typedef const DirtyOutletApi* (*DirtyGetOutletApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
