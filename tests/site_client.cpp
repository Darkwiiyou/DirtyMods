// Read-only SDK observations for the disposable hauler test, never a release DLL.
#include <windows.h>
#include <cstdio>
#include <cstring>
#include "../DirtyLib/sdk/dirtyruntime.h"
#include "../DirtyLib/sdk/dirtydiagnostics.h"
#include "../DirtyLib/sdk/dirtyterrain.h"

static const DirtyVehicleApi* vehicles;
static const DirtyDiagnosticsApi* diagnostics;
static const DirtyTerrainApi* terrain;
static void observe(const DirtyRuntimeEvent* e,void*) {
    static int64_t next=0;
    if(!(e->flags & (DIRTY_RUNTIME_ENTER|DIRTY_RUNTIME_LEAVE|DIRTY_RUNTIME_REWIND|
                     DIRTY_RUNTIME_ROSTER|DIRTY_RUNTIME_SEAT)) && e->tick<next)return;
    // Four samples per second also cover short drives between seat changes.
    next=e->tick+15;
    FILE* log=nullptr;
    if(fopen_s(&log,"site-check.txt","a"))return;
    fprintf(log,"epoch %llu tick %lld flags %x active %d",e->epoch,e->tick,e->flags,e->active);
    if(e->active){
        DirtyTerrainGrid grid{};
        DirtyTerrainSample sample{};
        const int status=terrain->grid(&grid);
        fprintf(log," grid %d",status);
        if(status==DTERR_OK)fprintf(log," center sample %d",terrain->sample(grid.site,grid.width/2,grid.depth/2,&sample));
        static DirtyVehicleInfo list[1024];
        int n=vehicles->enumerate(list,1024);
        fprintf(log," roster %d",n);
        for(int i=0;i<n && i<1024;++i){
            if(strcmp(list[i].vehicleClass,"yard_hauler_r1"))continue;
            auto h=list[i].handle;
            DirtyVehiclePose body{};
            DirtyWheelMotion wheel{sizeof(wheel)};
            DirtyVehicleVec v{};
            int pose=vehicles->pose(h,0,&body), motion=diagnostics->wheelMotion(h,0,&wheel);
            fprintf(log," hauler slot %d seated %d pose %d wheel %d",list[i].slot,e->seat==h,pose,motion);
            if(motion==1)fprintf(log," contact %d load %.1f spring %.1f damping %.1f",
                wheel.touching,wheel.normalLoad,wheel.springNPerM,wheel.damperNsPerM);
            if(motion==1){
                DirtyWheelContact contact{};
                const int ok=vehicles->wheel(h,0,&contact);
                fprintf(log," wheelAgreement %d",ok==1 && contact.normalLoad==wheel.normalLoad &&
                    contact.touching==wheel.touching);
            }
            if(vehicles->velocity(h,&v)==1)fprintf(log," velocity %.2f %.2f %.2f",v.x,v.y,v.z);
        }
    }
    fputc('\n',log);
    fclose(log);
}
static DWORD WINAPI start(void*) {
    if(GetFileAttributesW(L"disposable-site.fixture")==INVALID_FILE_ATTRIBUTES)return 1;
    for(int i=0;i<300;++i){
        Sleep(50);
        auto mod=GetModuleHandleW(L"DirtyLib.dll");
        if(!mod)continue;
        auto runtime=reinterpret_cast<DirtyGetRuntimeApi>(GetProcAddress(mod,"DirtyLib_GetRuntimeAPI"));
        auto v=reinterpret_cast<DirtyGetVehicleApi>(GetProcAddress(mod,"DirtyLib_GetVehicleAPI"));
        auto d=reinterpret_cast<DirtyGetDiagnosticsApi>(GetProcAddress(mod,"DirtyLib_GetDiagnosticsAPI"));
        auto t=reinterpret_cast<DirtyGetTerrainApi>(GetProcAddress(mod,"DirtyLib_GetTerrainAPI"));
        if(!runtime||!v||!d||!t)return 2;
        vehicles=v(1); diagnostics=d(1); terrain=t(1);
        auto api=runtime(1);
        if(!api||!vehicles||!diagnostics||!terrain)return 3;
        const auto token=api->subscribe("YardCheck","hauler",observe,nullptr);
        FILE* log=nullptr;
        if(!fopen_s(&log,"site-check.txt","a")){
            fprintf(log,"Simulation listener %s\n",token?"registered":"unavailable");
            fclose(log);
        }
        return token?0:4;
    }
    return 5;
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH){
        DisableThreadLibraryCalls(module);
        if(auto worker=CreateThread(nullptr,0,start,nullptr,0,nullptr))CloseHandle(worker);
    }
    return TRUE;
}
