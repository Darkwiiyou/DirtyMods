#pragma once
#include "dirtyvehicles.h"
#ifdef __cplusplus
extern "C" {
#endif
/* DirtyLib_GetVehiclePanelAPI(1). Publish each solo tick for the seated vehicle.
   DirtyLib copies the rows. Stock rows stay in place. */
enum { DPANEL_MAX_ROWS=8 };
typedef struct DirtyVehiclePanelRow {
    char label[48],value[128]; /* single line UTF-8 */
    int32_t active;
} DirtyVehiclePanelRow;
typedef struct DirtyVehiclePanelApi {
    uint32_t size,version;
    /* Replace this owner's rows. Set includePacking to add Vibration and Ground
       from the latest completed drum pass. Zero rows and zero flags clear.
       1 success, 0 unavailable, -1 invalid, -2 no space. */
    int (*publish)(const char* owner,DirtyVehicle vehicle,const DirtyVehiclePanelRow* rows,
                   uint32_t count,int32_t includePacking);
} DirtyVehiclePanelApi;
typedef const DirtyVehiclePanelApi* (*DirtyGetVehiclePanelApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
