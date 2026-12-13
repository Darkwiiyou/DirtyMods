#pragma once
#include "wheel_sample.h"
#include "timing.h"
namespace dirtydiagnostics {
int timing(uint32_t phase,DirtyTiming* out){
    if(!out||out->size<sizeof(*out)||phase>=DPROF_PHASE_COUNT)return -1;
    dirtytiming::meters[phase].read(*out);return 1;
}
int wheelMotion(DirtyVehicle handle,int32_t index,DirtyWheelMotion* out){
    if(!out||out->size<sizeof(*out))return -1;
    if(dirtyvehicles::staging)return 0;
    auto row=dirtyvehicles::resolve(handle);if(!row||!row->definition)return 0;
    return dirtywheels::sample(row->machine,index,dirtyvehicles::world.tick,
        [](uintptr_t at,auto& value){return game::ReadAt(at,value);},*out)?1:0;
}
}
extern "C" __declspec(dllexport) const DirtyDiagnosticsApi* DirtyLib_GetDiagnosticsAPI(uint32_t version){
    static const DirtyDiagnosticsApi api{sizeof(api),1,dirtydiagnostics::timing,dirtydiagnostics::wheelMotion};
    return version==1?&api:nullptr;
}
