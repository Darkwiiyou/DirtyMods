// Optional example DLL. Copy it to mods/ControllerExample only when testing.
// Select the first XInput slot by default. See CONTROLLERS.md.
#include "controller_client.hpp"
#include "vehicle_client.hpp"
#include "dirtyruntime.h"
#include <algorithm>

namespace {
constexpr char owner[]="ControllerExample";
constexpr uint32_t slot=0;
const DirtyControllerApi* pad=nullptr;
const DirtyVehicleApi* vehicles=nullptr;

void testPulse(int){
    DirtyControllerState state{sizeof(state)};
    if(pad->read(slot,&state)==1)
        pad->rumble(owner,slot,0.35f,0.22f,180);
}

// Observe the load on wheel zero without changing the cab or the physics.
void sample(const DirtyRuntimeEvent* e,void*){
    static DirtyVehicle previousSeat=0;
    static float previousLoad=0;
    if(!e->active || !e->focused || !e->seat || e->seat!=previousSeat ||
       (e->flags & (DIRTY_RUNTIME_LEAVE|DIRTY_RUNTIME_REWIND|DIRTY_RUNTIME_ENTER))){
        if(previousSeat)pad->stop(owner,slot);
        previousSeat=0;
    }
    if(!e->active || !e->focused || !e->seat || !(e->flags&DIRTY_RUNTIME_TICK))return;
    DirtyWheelContact contact{};
    if(vehicles->wheel(e->seat,0,&contact)!=1){
        previousSeat=0;
        return;
    }
    const float load=contact.touching ? contact.normalLoad : 0;
    if(previousSeat && e->deltaTicks==1 && load>previousLoad+5000.f){
        // Illustrative tuning for a heavy hauler. Avoid a continuous buzz at rest.
        const float strength=std::min(0.55f,(load-previousLoad)/100000.f);
        pad->rumble(owner,slot,strength,strength*0.5f,70);
    }
    previousSeat=e->seat;
    previousLoad=load;
}

#ifndef DIRTY_CONTROLLER_EXAMPLE_TEST
DWORD WINAPI start(void*){
    pad=dirtyController();
    vehicles=dirtyVehicles();
    if(!pad || !vehicles)return 0; // Older DirtyLib without the extension
    dirtyLib()->menu(owner,"pulse","Test controller rumble",-1,testPulse);
    auto lib=GetModuleHandleW(L"DirtyLib.dll");
    auto get=lib ? reinterpret_cast<DirtyGetRuntimeApi>(GetProcAddress(lib,"DirtyLib_GetRuntimeAPI")) : nullptr;
    auto runtime=get ? get(1) : nullptr;
    if(runtime && runtime->version==1 && runtime->size>=sizeof(*runtime))
        runtime->subscribe(owner,"wheel",sample,nullptr);
    return 0;
}
#endif
}
#ifndef DIRTY_CONTROLLER_EXAMPLE_TEST
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH){
        DisableThreadLibraryCalls(module);
        if(HANDLE thread=CreateThread(nullptr,0,start,nullptr,0,nullptr))CloseHandle(thread);
    }
    return TRUE;
}
#endif
