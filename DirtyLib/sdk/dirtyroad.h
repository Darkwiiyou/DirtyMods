#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* DirtyLib_GetRoadAPI(1), builds 27535554 and 27700264. Zero-initialize before filling. */
typedef struct DirtyRoadBody {
    uint32_t index;
    char name[81];
} DirtyRoadBody;
typedef struct DirtyRoadTarget {
    char vehicleClass[81],modId[81],rootName[81];
    uint32_t bodyCount;
} DirtyRoadTarget;
typedef struct DirtyRoadSpec {
    uint32_t size;
    DirtyRoadTarget target;
    /* Four imported axle pairs, in native contact order. Zero means fixed. */
    DirtyRoadBody pivots[8];
    float steeringDegrees;
    /* Axle 5 copies the last pair at a new Z. Supply wheel mesh node indices
       in contact order, including the new pair. Leave nodes zero for 4 axles. */
    uint32_t axleCount;
    float halfTrack, axleZ[5];
    int32_t nodes[10];
} DirtyRoadSpec;
typedef struct DirtyRoadApi {
    uint32_t size,version;
    int (*registerWheels)(const char* owner,const DirtyRoadSpec*);
} DirtyRoadApi;
typedef const DirtyRoadApi* (*DirtyGetRoadApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
