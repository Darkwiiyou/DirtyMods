#pragma once
#include <stdint.h>
#include "dirtyvehicles.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Optional extension. DirtyLib_GetAPI(1) is unchanged. No engine pointers or
   persistent identities cross this interface. All callbacks run on the game
   thread; only TICK is delivered from the native post-springs phase. */
enum DirtyRuntimeFlags {
    DIRTY_RUNTIME_ENTER=1, DIRTY_RUNTIME_LEAVE=2, DIRTY_RUNTIME_REWIND=4,
    DIRTY_RUNTIME_TICK=8, DIRTY_RUNTIME_ROSTER=16, DIRTY_RUNTIME_SEAT=32,
    DIRTY_RUNTIME_FOCUS=64,
    /* DirtyLib_GetObservedRuntimeAPI(1) only. A changed simulation tick
       sampled on the game message thread. Intermediate ticks can be missed.
       This never implies a post-springs callback or a physics write phase. */
    DIRTY_RUNTIME_OBSERVED=128
};
enum DirtyRuntimeState {
    DIRTY_RUNTIME_STARTING=0, DIRTY_RUNTIME_READY=1,
    DIRTY_RUNTIME_UNSUPPORTED=2, DIRTY_RUNTIME_CONFLICT=3
};
typedef struct DirtyRuntimeEvent {
    uint32_t size, flags;
    uint64_t epoch; /* loaded lifetime; changes on site switch/reload/rewind */
    int64_t tick, deltaTicks; /* 60 Hz; first sample has delta 0; no catch-up loop */
    uint64_t rosterRevision;
    DirtyVehicle seat;
    int32_t active, focused;
} DirtyRuntimeEvent;
typedef void (*DirtyRuntimeCallback)(const DirtyRuntimeEvent*,void* context);
typedef struct DirtyRuntimeStatus {
    uint32_t size, state;
    uint64_t epoch, dispatches, callbackFailures, maxCallbackMicros;
    int64_t tick;
    int32_t active, focused;
    char reason[160];
} DirtyRuntimeStatus;
typedef struct DirtyRuntimeApi {
    uint32_t size, version;
    /* Thread-safe. Same owner/id/callback/context registration is idempotent.
       0 rejects an invalid/conflicting/full registration. Modules are pinned. */
    uint64_t (*subscribe)(const char* owner,const char* id,DirtyRuntimeCallback,void* context);
    /* Waits for an in-flight callback. May be called by that callback. Do not
       block a callback waiting for another thread to unsubscribe. */
    int (*unsubscribe)(const char* owner,uint64_t token);
    int (*status)(DirtyRuntimeStatus* out); /* out->size >= sizeof(*out) */
} DirtyRuntimeApi;
typedef const DirtyRuntimeApi* (*DirtyGetRuntimeApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
