#pragma once
#include "dirtyvehicles.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { DPROF_MACHINE_STEP, DPROF_PAYLOAD, DPROF_MATERIAL_SCAN, DPROF_GPU_WAIT,
       DPROF_MATERIAL_COMMIT, DPROF_PHASE_COUNT };
typedef struct DirtyTiming {
    uint32_t size,recentCount;
    uint64_t calls;
    double totalUs,maxUs,p50Us,p95Us; /* percentiles of last 256 calls */
} DirtyTiming;
typedef struct DirtyWheelMotion {
    uint32_t size,bodyId;
    int32_t tick,body,touching;
    float normalLoad,springNPerM,damperNsPerM;
    double hubHeight,rollRadians;
    DirtyVehicleVec hub,forward;
} DirtyWheelMotion;
/* Read-only, solo simulation-thread queries. Roll is wheel rotation relative
   to its owning body; hubHeight is relative to the same body's origin.
   A first/repeated/skipped tick is not a valid slip sample. No tire slip or
   engine power is inferred by the native reader. */
typedef struct DirtyDiagnosticsApi {
    uint32_t size,version;
    int (*timing)(uint32_t phase,DirtyTiming* out);
    int (*wheelMotion)(DirtyVehicle,int32_t wheel,DirtyWheelMotion* out);
} DirtyDiagnosticsApi;
typedef const DirtyDiagnosticsApi* (*DirtyGetDiagnosticsApi)(uint32_t);
#ifdef __cplusplus
}
#endif
