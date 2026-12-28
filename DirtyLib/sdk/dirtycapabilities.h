#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* DirtyLib_GetCapabilityAPI(1). Query returns 1 for a known service, even
   when it is unavailable. Only DIRTY_CAP_READY means ready on this thread.
   Registration or delivery success must still be checked independently. */
enum DirtyService {
    DIRTY_SERVICE_STATION=1, DIRTY_SERVICE_SETTINGS, DIRTY_SERVICE_ACTIONS,
    DIRTY_SERVICE_NATIVE_FAMILIES, DIRTY_SERVICE_RUNNING_GEAR,
    DIRTY_SERVICE_ROSTER, DIRTY_SERVICE_BODY_POSE, DIRTY_SERVICE_ATTACHMENTS,
    DIRTY_SERVICE_WHEELS, DIRTY_SERVICE_INSTANCE_AXES, DIRTY_SERVICE_CLASS_AXES,
    DIRTY_SERVICE_MODEL_POSE, DIRTY_SERVICE_MACHINERY, DIRTY_SERVICE_SIMULATION,
    DIRTY_SERVICE_OBSERVED_LIFECYCLE, DIRTY_SERVICE_TERRAIN, DIRTY_SERVICE_MATERIAL_PROPERTIES,
    DIRTY_SERVICE_MATERIAL_TRANSFER, DIRTY_SERVICE_TIMING, DIRTY_SERVICE_WHEEL_DIAGNOSTICS,
    DIRTY_SERVICE_IMPORT, DIRTY_SERVICE_ADDITIVE_REVISION, DIRTY_SERVICE_SAVE_MIGRATION,
    DIRTY_SERVICE_OUTLET, DIRTY_SERVICE_WHEEL_OWNER,
    DIRTY_SERVICE_SIMULATION_SDK,
    DIRTY_SERVICE_VERSIONED_SAVE,
    DIRTY_SERVICE_CONTROLLER,
    /* 29 remains reserved. */
    DIRTY_SERVICE_ROAD_WHEELS=30,
    DIRTY_SERVICE_TIPPER_CRADLE=31,
    DIRTY_SERVICE_VEHICLE_PANEL=32,
    DIRTY_SERVICE_LAST=DIRTY_SERVICE_VEHICLE_PANEL
};
enum DirtyCapabilityState {
    DIRTY_CAP_STARTING=0, DIRTY_CAP_READY=1, DIRTY_CAP_UNSUPPORTED=2,
    DIRTY_CAP_CONFLICT=3, DIRTY_CAP_GAME_THREAD=4, DIRTY_CAP_SOLO_SITE=5,
    DIRTY_CAP_REGISTER=6, DIRTY_CAP_DISABLED=7
};
typedef struct DirtyCapability {
    uint32_t size, service, version, build, state;
    char reason[160];
} DirtyCapability;
typedef struct DirtyCapabilityApi {
    uint32_t size, version, lastService;
    int (*query)(uint32_t service, DirtyCapability* out);
} DirtyCapabilityApi;
typedef const DirtyCapabilityApi* (*DirtyGetCapabilityApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
