#pragma once
#include "dirtyvehicles.h"
#ifdef __cplusplus
extern "C" {
#endif

/* DirtyLib_GetTipperAPI(1), Win64. Zero-initialize all records. Distances
   are metres, angles are degrees. All targets use the cradle body's axes. */
enum { DTIP_MAX_GUARDS = 4 };
enum DirtyTipperAxis { DTIP_FORWARD=0, DTIP_LEFT, DTIP_UP };
typedef struct DirtyTipperGuard {
    char body[33];
    /* A zero target means the matching axis of the cradle. */
    float target[3], maxDegrees;
    /* Optional distance check on this body's origin. Zero disables it. */
    float origin[3], radius;
    /* Body axis to check against target. Defaults to forward (+Z). */
    uint32_t axis;
} DirtyTipperGuard;

typedef struct DirtyTipperCradle {
    uint32_t size;
    char modId[33], vehicleClass[33], cradle[33];
    float seat[3], tolerance[3], alignmentDegrees;
    /* Supply at least one guard or a maintained control. All must agree. */
    char lockControl[33];
    uint32_t guardCount;
    DirtyTipperGuard guards[DTIP_MAX_GUARDS];
    /* Optional press control. Toggles the attached Tipper's own tailgate. */
    char tailgateControl[33];
} DirtyTipperCradle;

typedef struct DirtyTipperApi {
    uint32_t size, version;
    /* Startup worker. 1 accepted or identical, 0 unavailable/full,
       -1 invalid input, -2 ownership, spec or provider conflict. */
    int (*registerCradle)(const char* owner, const DirtyTipperCradle* spec);
    /* Solo game thread. Returns only the Tipper held by this service. */
    DirtyVehicle (*carried)(DirtyVehicle carrier);
} DirtyTipperApi;
typedef const DirtyTipperApi* (*DirtyGetTipperApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
