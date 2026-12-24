// Run from the staged game folder with both real client DLLs and DirtyLib present.
#include "../sdk/vehicle_client.hpp"
#include "../sdk/tipper_client.hpp"
#include <cassert>
#include <cstdio>
#ifdef DIRTYLIB_NATIVE_CLIENT_TEST
DWORD WINAPI checkInstalledClients(void*) {
    bool ready=false;
    for (int i=0;i<200 && !ready;++i) {
        if (GetModuleHandleW(L"MJDT10Station.dll") && GetModuleHandleW(L"NativeAsphaltStation.dll") &&
            GetModuleHandleW(L"DirtyLib.dll")) {
            auto api=dirtyLib();
            ready=api && api->offerState("MJDT10","dozer_dt10")>0 && api->offerState("MJDT10","dozer")>0 &&
                api->offerState("NativeAsphalt","hooklift_paving")>0 &&
                api->price("MJDT10","dozer_dt10",980000) && !api->price("MJDT10","hooklift_paving",10);
        }
        if(!ready) Sleep(10);
    }
    FILE* receipt=fopen("clients-result.txt","w");
    if(receipt) { fputs(ready?"PASS":"FAIL",receipt); fclose(receipt); }
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        if(auto worker=CreateThread(nullptr,0,checkInstalledClients,nullptr,0,nullptr)) CloseHandle(worker);
    }
    return TRUE;
}
#else
int wmain(int argc,wchar_t** argv) {
    auto base=std::filesystem::path(argv[0]).parent_path()/L"mods";
    const bool early=argc>1;
    if(early) assert(dirtyLib());
    auto mj=LoadLibraryW((base/L"MJDT10"/L"MJDT10Station.dll").c_str());
    auto asphalt=LoadLibraryW((base/L"NativeAsphalt"/L"NativeAsphaltStation.dll").c_str());
    assert(mj && asphalt);
    for(int i=0;i<200 && !GetModuleHandleW(L"DirtyLib.dll");i++) Sleep(10);
    auto api=dirtyLib(); assert(api);
    auto vehicles=dirtyVehicles();
    assert(vehicles && vehicles->enumerate(nullptr,0)==-1 && !vehicles->seat());
    auto tipper=dirtyTipper();
    assert(tipper && !tipper->carried(0));
    for(int i=0;i<200 && !api->offerState("MJDT10","dozer_dt10");i++) Sleep(10);
    assert(api->offerState("MJDT10","dozer_dt10")==1);
    assert(api->offerState("MJDT10","dozer")==1);
    // Native-family clients require a supported executable before advertising a delivery.
    assert(api->offerState("NativeAsphalt","hooklift_paving")==0);
    assert(api->price("MJDT10","dozer_dt10",10));
    assert(!api->price("MJDT10","hooklift_paving",10));
    assert(api->saveSetting("Harness","Price",1234));
    assert(api->setting("Harness","Price",0)==1234);
    auto grade=reinterpret_cast<int(*)(bool)>(GetProcAddress(mj,"MJDT10GradePanel"));
    assert(grade && grade(false)==0);
    puts(early?"Library-first DLL integration passed.":"Client-first DLL integration passed.");
}
#endif
