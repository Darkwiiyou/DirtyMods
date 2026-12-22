#pragma once
#include "wheel_sample.h"
#include "timing.h"
namespace dirtydiagnostics {
int timing(uint32_t phase,DirtyTiming* out){
    if(!out||out->size<sizeof(*out)||phase>=DPROF_PHASE_COUNT)return -1;
    dirtytiming::meters[phase].read(*out);return 1;
}
bool available(){
    return nativeReady || (dirtyvehicles::staging && dirtyvehicles::currentProfile() && site3::diagnosticsEnabled);
}
int wheelMotion(DirtyVehicle handle,int32_t index,DirtyWheelMotion* out){
    if(!out||out->size<sizeof(*out))return -1;
    if(!available())return 0;
    auto row=dirtyvehicles::resolve(handle);if(!row||!row->definition)return 0;
    const auto layout=dirtyvehicles::currentProfile()
        ? dirtywheels::Layout{site3::contacts,site3::bodies,site3::bodyStride,game::B().counted_arrays,
                              site3::springArray,site3::damperArray,site3::touchArray,site3::contactStride,site3::loadArray} : dirtywheels::legacy;
    return dirtywheels::sample(row->machine,index,dirtyvehicles::world.tick,
        [](uintptr_t at,auto& value){return game::ReadAt(at,value);},*out,layout)?1:0;
}
}
extern "C" __declspec(dllexport) const DirtyDiagnosticsApi* DirtyLib_GetDiagnosticsAPI(uint32_t version){
    static const DirtyDiagnosticsApi api{sizeof(api),1,dirtydiagnostics::timing,dirtydiagnostics::wheelMotion};
    return version==1?&api:nullptr;
}
