#pragma once
#include "dirtyvehicles.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { DMACH_MAX_AXES=16, DMACH_MAX_CARRIERS=8 };
typedef struct DirtyPayloadCarrier {
    int32_t body;
    char name[81];
    float width,height,length,maxKg;
} DirtyPayloadCarrier;
typedef struct DirtyMachinerySpec {
    uint32_t size;
    char vehicleClass[81];
    uint32_t bodyCount,wheelCount,axisCount,carrierCount;
    char axes[DMACH_MAX_AXES][81];
    DirtyPayloadCarrier carriers[DMACH_MAX_CARRIERS];
    float suspensionHz,dampingRatio;
} DirtyMachinerySpec;
typedef struct DirtyMachineryCommand {
    uint32_t size,axisMask,applyPayload;
    float axes[DMACH_MAX_AXES],kg[DMACH_MAX_CARRIERS];
} DirtyMachineryCommand;
typedef struct DirtyMachineryWheel {
    float x,y,z; /* CAD metres at design ride height */
    int32_t body;
    char bodyName[81];
} DirtyMachineryWheel;
typedef struct DirtyRunningGearSpec {
    uint32_t size,bodyCount;
    char vehicleClass[81],modId[81],rootName[81];
    DirtyMachineryWheel wheels[8]; /* first four native left stations, then right */
    float travel,hz,damping;
} DirtyRunningGearSpec;
/* Optional Win64 extension. Definitions are copied and immutable per class.
   Registration is thread-safe; live operations require the solo game thread.
   No native pointers are accepted. Commands expire after two simulation ticks.
   Return 1=success, 0=unavailable, -1=invalid, -2=ownership/schema conflict. */
typedef struct DirtyMachineryApi {
    uint32_t size,version;
    int (*registerRig)(const char* owner,const DirtyMachinerySpec*);
    int (*submit)(const char* owner,DirtyVehicle,const DirtyMachineryCommand*);
    int (*clear)(const char* owner,DirtyVehicle);
    int (*bodyContact)(DirtyVehicle,int32_t body,int32_t* touching);
    int (*cabToggle)(DirtyVehicle,const char* control,int32_t* pressed);
    int (*registerGear)(const char* owner,const DirtyRunningGearSpec*);
} DirtyMachineryApi;
typedef const DirtyMachineryApi* (*DirtyGetMachineryApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
