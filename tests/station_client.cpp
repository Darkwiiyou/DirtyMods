// Public SDK probe for an isolated, unsaved game. Never include this client in a release.
#include <windows.h>
#include <cstdio>
#include "../DirtyLib/sdk/dirtylib.h"
#include "../DirtyLib/sdk/dirtyfamilies.h"
#include "../DirtyLib/sdk/dirtymodelpose.h"
#include "../DirtyLib/sdk/dirtymachinery.h"

static const char* registrations() {
    auto mod=GetModuleHandleW(L"DirtyLib.dll");
    auto machine=reinterpret_cast<DirtyRegisterMachineOfferV1>(GetProcAddress(mod,"DirtyLib_RegisterMachineOfferV1"));
    auto loader=reinterpret_cast<DirtyRegisterLargeLoaderV1>(GetProcAddress(mod,"DirtyLib_RegisterLargeLoaderV1"));
    auto hooklift=reinterpret_cast<DirtyRegisterHookliftV1>(GetProcAddress(mod,"DirtyLib_RegisterHookliftV1"));
    auto pose=reinterpret_cast<DirtyRegisterModelPose>(GetProcAddress(mod,"DirtyLib_RegisterModelPose"));
    auto get=reinterpret_cast<DirtyGetMachineryApi>(GetProcAddress(mod,"DirtyLib_GetMachineryAPI"));
    if(!machine || !loader || !hooklift || !pose || !get)return "exports";
    constexpr auto owner="Z-StationProbe";
    if(!machine(owner,"p_dozer","dozer","Probe",1))return "dozer";
    if(!machine(owner,"p_hauler","hauler","Probe",1))return "hauler";
    if(!machine(owner,"p_compactor","compactor","Probe",1))return "compactor";
    if(!loader("p_loader"))return "large loader";
    if(!hooklift("p_hooklift","machines/p_hooklift.toml",""))return "hooklift";
    if(!pose(1,1,1,0,"p_node",[](DirtyModelNode*,int,const DirtyModelPose*,int){}))return "pose";
    auto api=get(1);
    DirtyMachinerySpec rig{sizeof(rig),"p_truck",1,8,1,0,{"travel"},{},2.f,.6f};
    if(!api || api->size<sizeof(*api) || api->registerRig(owner,&rig)!=1)return "rig";
    DirtyRunningGearSpec gear{sizeof(gear),1,"p_truck","p_mod","frame",{},.2f,2.f,.6f};
    for(auto& wheel:gear.wheels)strcpy_s(wheel.bodyName,"frame");
    if(api->registerGear(owner,&gear)!=1)return "running gear";
    return nullptr;
}

static DWORD WINAPI checkStation(void*) {
    if (GetFileAttributesW(L"disposable-station.fixture")==INVALID_FILE_ATTRIBUTES) return 1;
    const DirtyApi* api=nullptr;
    for (int i=0; i<300 && !api; ++i) {
        Sleep(50);
        auto mod=GetModuleHandleW(L"DirtyLib.dll");
        if (!mod) continue;
        auto get=reinterpret_cast<DirtyGetApi>(GetProcAddress(mod,"DirtyLib_GetAPI"));
        if (get) api=get(1);
    }
    constexpr auto owner="StationProbe", id="dozer";
    if (!api || api->size<sizeof(DirtyApi) || api->version!=1 ||
        !api->offer(owner,id,"Disposable station check",12345.f,0)) return 2;
    auto applied=[&](){
        for(int i=0;i<1200;++i){
            Sleep(50);
            if(api->offerState(owner,id)==2) return true;
        }
        return false;
    };
    if (!applied() || !api->price(owner,id,23456.f) || !applied() ||
        api->price("OtherClient",id,34567.f)) return 3;
    const char* failed=GetFileAttributesW(L"disposable-adapters.fixture")!=INVALID_FILE_ATTRIBUTES
        ? registrations() : nullptr;
    FILE* out=nullptr;
    if (fopen_s(&out,"station-result.txt","w")) return 4;
    if(failed)fprintf(out,"FAILED registration of %s\n",failed);
    else fputs("APPLIED\n",out);
    fclose(out);
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID){
    if (reason==DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        if (auto worker=CreateThread(nullptr,0,checkStation,nullptr,0,nullptr)) CloseHandle(worker);
    }
    return TRUE;
}
