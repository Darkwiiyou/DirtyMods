#pragma once
#include "dirtyvehicles.h"
#ifdef __cplusplus
extern "C" {
#endif
/* DirtyLib_GetPackingAPI(1). Solo game thread, seated Format 2 vehicle.
   Submit once per tick. Dimensions in metres. Values are copied. */
enum { DPACK_MAX_BOXES=16 };
typedef struct DirtyDrumBox { float halfWidth,halfHeight,halfDepth; } DirtyDrumBox;
typedef struct DirtyPackingCommand {
    uint32_t size;
    int32_t body;
    char bodyName[81];
    uint32_t boxCount;
    DirtyDrumBox boxes[DPACK_MAX_BOXES]; /* distinct working box sizes */
    float radius,packSeconds,levelSeconds; /* zero levelSeconds disables leveling */
    int32_t vibrating,smoothAsphalt;
} DirtyPackingCommand;
enum DirtyPackingState {
    DPACK_NO_GROUND=0, DPACK_HARD_SURFACE, DPACK_PACKING, DPACK_NEEDS_VIBRATION,
    DPACK_TOO_WET, DPACK_DONE
};
typedef struct DirtyPackingStatus {
    uint32_t size;
    int32_t tick,state,vibrating,material,percent; /* -1 material or percent if absent */
    uint32_t cells;
    float packing,wetness,normalMax,vibratedMax;
    int32_t leveling; /* DirtyTerrainStatus, zero when no edit */
    double movedM3;
} DirtyPackingStatus;
typedef struct DirtyPackingApi {
    uint32_t size,version;
    /* 1 success, 0 unavailable, -1 invalid, -2 owner conflict. */
    int (*submit)(const char* owner,DirtyVehicle vehicle,const DirtyPackingCommand* command);
    int (*clear)(const char* owner,DirtyVehicle vehicle);
    int (*status)(DirtyVehicle vehicle,DirtyPackingStatus* out);
} DirtyPackingApi;
typedef const DirtyPackingApi* (*DirtyGetPackingApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
