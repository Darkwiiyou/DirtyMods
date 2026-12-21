#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Optional Win64 C extension from DirtyLib_GetVehicleAPI(1). Call on the game
   thread in a solo site. Handles identify one loaded lifetime, never serialize them. */
typedef uint64_t DirtyVehicle;
typedef struct DirtyVehicleInfo {
    DirtyVehicle handle;
    int32_t slot;
    char vehicleClass[81], name[128];
} DirtyVehicleInfo;
typedef struct DirtyVehicleVec { double x,y,z; } DirtyVehicleVec;
typedef struct DirtyVehiclePose { DirtyVehicleVec origin,right,up,forward; } DirtyVehiclePose;
typedef struct DirtyWheelContact { int32_t touching; float normalLoad; } DirtyWheelContact;
typedef struct DirtyVehicleApi {
    uint32_t size, version;
    /* Returns count written (capacity 0 queries total), or -1 if no local site. */
    int (*enumerate)(DirtyVehicleInfo* out,uint32_t capacity);
    DirtyVehicle (*atSlot)(int32_t slot);
    DirtyVehicle (*seat)(void);
    /* 0 means no live attachment; direction 0=parent, 1=towed child. */
    DirtyVehicle (*attachment)(DirtyVehicle handle,int32_t direction);
    int (*pose)(DirtyVehicle handle,int32_t body,DirtyVehiclePose* out);
    /* Mean world velocity in m/s over the last two distinct observed simulation ticks. */
    int (*velocity)(DirtyVehicle handle,DirtyVehicleVec* out);
    int (*wheel)(DirtyVehicle handle,int32_t wheelIndex,DirtyWheelContact* out);
    /* Overrides this declared axis on one instance, taking precedence over a same-owner class axis. */
    int (*axis)(const char* owner,DirtyVehicle handle,const char* control,float value);
    int (*clearAxis)(const char* owner,DirtyVehicle handle,const char* control);
    /* World position in metres via the native machine position query, including stock haulers. */
    int (*position)(DirtyVehicle handle,DirtyVehicleVec* out);
} DirtyVehicleApi;
typedef const DirtyVehicleApi* (*DirtyGetVehicleApi)(uint32_t version);
/* Optional DirtyLib_GetWheelOwnerV1 export on 27314317, 27397682, 27427751 and 27535554. Returns 1 and the
   vehicle-local body index for a wheel, or 0 if unavailable or ambiguous.
   This is the body supporting the wheel, independent of ground contact. */
typedef int (*DirtyGetWheelOwnerV1)(DirtyVehicle handle,int32_t wheel,int32_t* body);
#ifdef __cplusplus
}
#endif
