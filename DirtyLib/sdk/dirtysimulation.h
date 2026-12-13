#pragma once
#include "dirtyvehicles.h"
#include "dirtyterrain.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional Win64 extension. Resolve DirtyLib_GetSimulationAPI(1).
   See SIMULATION.md. There is no fallback between simulation backends. */
enum DirtySimBackend {
    DSIM_UNKNOWN=0, DSIM_PROFILE=1, DSIM_HOOKLIFT, DSIM_LARGE_LOADER,
    DSIM_HAULER, DSIM_DOZER, DSIM_COMPACTOR
};
enum DirtySimResult {
    DSIM_OK=1, DSIM_UNAVAILABLE=0, DSIM_INVALID=-1, DSIM_UNSUPPORTED=-2,
    DSIM_COLLISION=-3, DSIM_SPEC_MISSING=-4, DSIM_STALE=-5, DSIM_OUTSIDE=-6,
    DSIM_PROVIDER_FAILED=-7
};
enum DirtySimFeature {
    DSIM_FAMILY_PHYSICS=1u,       /* complete family, including its terrain response */
    DSIM_PROFILE_BODIES=2u,       /* format-2 assembly. Per-body hull = true in TOML, see SIMULATION_PROFILES.md */
    DSIM_OBSERVED_MOTION=4u,      /* loaded solo site, sampled updates */
    DSIM_SURFACE_SAMPLES=8u,      /* read-only terrain columns */
    DSIM_HUB_LOADS=16u,           /* conditional on ordinary wheel storage */
    DSIM_CAB_AXES=32u,            /* compatible existing cab levers only */
    /* Reserved requests. No 27314317 backend advertises these. */
    DSIM_SOLVER_STEP=64u, DSIM_CONTACT_IMPULSES=128u, DSIM_INDEPENDENT_CHASSIS=256u
};
enum { DSIM_WORLD=-1, DSIM_MAX_POINTS=64 };
typedef struct DirtySimSpec {
    uint32_t size, backend, required;
    const char *owner, *item, *description;
    float price;
    const char* carried;          /* hooklift only, NULL or "" starts empty */
} DirtySimSpec;
typedef struct DirtySimPlan {
    uint32_t size, build, supported, missing, maxItemLength;
    char family[24];              /* empty for a format-2 profile */
} DirtySimPlan;
typedef struct DirtySimInstance {
    uint32_t size, backend, bodyCount, wheelCount;
    DirtyVehicle vehicle;
    int32_t tick, hasVelocity;
    DirtyVehicleVec position, velocity;
    char item[81];                /* current placement key */
    int32_t registered;           /* this SDK has accepted this key and route */
} DirtySimInstance;
typedef struct DirtySimHub {
    uint32_t size;
    int32_t tick, body;
    DirtyVehicleVec center;
    float normalLoadN;            /* last published wheel load, not a body impulse */
} DirtySimHub;
typedef struct DirtySimPoint {
    int32_t body;                 /* DSIM_WORLD for absolute coordinates */
    DirtyVehicleVec at;           /* metres in body space or world space */
} DirtySimPoint;
typedef struct DirtySimSurface {
    DirtyVehicleVec world;
    double clearance;             /* point Y minus elevation of the containing cell */
    uint64_t site;
    int32_t tick;
    uint32_t x,z;
    DirtyTerrainSample column;
} DirtySimSurface;
typedef struct DirtySimulationApi {
    uint32_t size, version;
    /* plan() has no registration side effects. publish() queues one additive
       listing. The caller must still check DirtyApi::offerState and delivery. */
    int (*plan)(const DirtySimSpec* spec, DirtySimPlan* out);
    int (*publish)(const DirtySimSpec* spec);
    /* Game thread, local solo site. Pass inspect().tick for a coherent batch.
       Outputs are valid on DSIM_OK. Initialize each sized output's size. */
    int (*inspect)(DirtyVehicle vehicle, DirtySimInstance* out);
    int (*hub)(DirtyVehicle vehicle, int32_t tick, int32_t wheel, DirtySimHub* out);
    int (*surface)(DirtyVehicle vehicle, int32_t tick, const DirtySimPoint* points,
                   uint32_t count, DirtySimSurface* out);
} DirtySimulationApi;
typedef const DirtySimulationApi* (*DirtyGetSimulationApi)(uint32_t version);

#ifdef __cplusplus
}
#endif
