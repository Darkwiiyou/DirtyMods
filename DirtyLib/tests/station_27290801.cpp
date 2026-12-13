// Isolated importer and station check. The runner supplies a disposable profile
// and verifies both Steam file hashes before starting the game.
#include "../sdk/client.hpp"
#include "../sdk/dirtyruntime.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <fstream>
#include <iterator>
#include <set>
#include <vector>
#include <cmath>

struct String {char* data; size_t size; union {char local[16]; size_t capacity;};};
struct Vec {char *begin,*end,*capacity;};
#include "factory_27290801.hpp"
#include "loader_27314317.hpp"
#include "spawn_identity_27314317.hpp"
#include "trailers_27314317.hpp"
bool namedRows(uintptr_t definition,size_t offset,size_t count,size_t stride,
               std::initializer_list<const char*> firstNames) {
    uintptr_t span[3]{};
    SIZE_T copied=0;
    if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(definition+offset),
                          span,sizeof(span),&copied) || copied!=sizeof(span) ||
       !span[0] || span[1]<span[0] || span[2]<span[1] || span[1]-span[0]!=count*stride)return false;
    auto row=span[0];
    for(const auto name:firstNames){
        String text{};
        char data[32]{};
        if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(row),&text,sizeof(text),&copied)
            || copied!=sizeof(text) || text.size!=strlen(name) || text.size>=sizeof(data)
            || !ReadProcessMemory(GetCurrentProcess(),text.data,data,text.size,&copied)
            || copied!=text.size || memcmp(data,name,text.size))return false;
        row+=stride;
    }
    return true;
}
DWORD WINAPI check(void* instance) {
    const bool latest=std::filesystem::exists("station-27314317.fixture");
    if(!latest && !std::filesystem::exists("station-27290801.fixture"))return 1;
    auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto pe=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    if(pe->FileHeader.TimeDateStamp!=(latest?1796986490:1796913938) || pe->OptionalHeader.SizeOfImage!=(latest?35143680:35074048))return 2;
    auto api=dirtyLib();
    if(!api)return 3;
    const bool scan=std::filesystem::exists("station-profile-scan.fixture");
    const bool free=std::filesystem::exists("station-free.fixture");
    std::ofstream log("station-result.txt");
    auto read=reinterpret_cast<uintptr_t(*)(String*,String*)>(base+(latest?0x12cf5c0:0x12c0cc0));
    const std::initializer_list<const char*> stationFiles={"machines/wheeled_crusher.toml","machines/feeder.toml","machines/feeder.mesh","machines/feeder.coarse"};
    const std::initializer_list<const char*> asphaltFiles={"machines/hooklift_paving.toml","machines/hooklift_paving.mesh",
        "machines/hooklift_paving.coarse","machines/screener.toml","materials/materials.toml","sites/valley/valley.toml"};
    for(auto name:latest?asphaltFiles:stationFiles){
        std::string src=std::string("./Dirt Town/data/")+name;
        String path{},result{};path.data=src.data();path.capacity=path.size=src.size();result.data=result.local;
        std::string mod=latest?"NativeAsphalt":!strcmp(name,"machines/wheeled_crusher.toml")?"CrusherYield":"GreenHopperFeeder";
        std::ifstream disk("mods/"+mod+"/override/"+name,std::ios::binary);
        std::string expected((std::istreambuf_iterator<char>(disk)),{});
        if(expected.empty()||!(read(&path,&result)&255)||result.size!=expected.size()||
           memcmp(result.data,expected.data(),result.size))return 4;
        log<<"Read "<<name<<" "<<result.size<<" bytes"<<std::endl;
    }
    auto root=std::filesystem::absolute("profile/mods").string();
    String path{};path.data=root.data();path.size=path.capacity=root.size();
    Vec paths{reinterpret_cast<char*>(&path),reinterpret_cast<char*>(&path+1),reinterpret_cast<char*>(&path+1)};
    alignas(32) Vec parsed[16]{};
    reinterpret_cast<void(*)(Vec*,Vec*)>(base+(latest?0x3f1370:0x3e2a70))(parsed,&paths);
    std::set<std::string> pending{"dozer_dt10","k1m_dozer","k1m_hauler","da612c"};
    if(latest)pending.insert({"hooklift_paving","xl_loader"});
    const bool xlStartup=latest && std::filesystem::exists("station-xl-r2.fixture");
    if(xlStartup)pending.insert("xl_loader_r2");
    pending.insert({"compactor_wp12","compactor_wp20","compactor_wp25","compactor_wg20"});
    const bool mj=latest && std::filesystem::exists("station-mj.fixture");
    if(mj)pending.insert({"mj_dl50","mj_da45s","mjlb150","mjsd50","mjpt14"});
    log<<"Imported rows "<<(parsed[1].end-parsed[1].begin)/112<<" error bytes "<<(parsed[2].end-parsed[2].begin)<<std::endl;
    for(auto row=parsed[2].begin;row && parsed[2].end-row>=ptrdiff_t(sizeof(String));row+=sizeof(String)){
        const auto& field=*reinterpret_cast<String*>(row);
        char text[1024]{};
        if(field.size && field.size<sizeof(text) && ReadProcessMemory(GetCurrentProcess(),field.data,text,field.size,nullptr))
            log<<"Import error: "<<text<<std::endl;
    }
    if(parsed[2].begin!=parsed[2].end || parsed[1].end-parsed[1].begin!=112*pending.size())return 5;
    for(auto row=parsed[1].begin;row!=parsed[1].end;row+=112) {
        auto id=*reinterpret_cast<char**>(row);
        auto definition=*reinterpret_cast<uintptr_t*>(row+96);
        log<<"Checking "<<id<<std::endl;
        if(!definition || !pending.erase(id))return 5;
        if(latest && (!strcmp(id,"xl_loader") || !strcmp(id,"xl_loader_r2"))){
            if(!namedRows(definition,0x20,4,0x190,{"chassis","front","boom","bucket"}) ||
               !namedRows(definition,0x6c0,5,0xb0,{"travel","turn","brake","lift","tilt"}))return 31;
        }
        if(!strcmp(id,"da612c")){
            if(!namedRows(definition,0x20,26,0x190,{"frame","receiver","auger"}))return 14;
            if(!namedRows(definition,(latest?0x6c0:0x690),32,0xb0,{"travel","turn","service_brake"}))return 15;
        }
        log<<"Imported "<<id<<std::endl;
    }
    struct BoardRow {const char *id,*display,*heading;unsigned flags,padding;};
    struct Board {BoardRow* rows;size_t count;};
    Board board{};
    reinterpret_cast<Board*(*)(Board*)>(base+(latest?0x4d1850:0x4c2d50))(&board);
    WNDCLASSW cls{};cls.lpfnWndProc=DefWindowProcW;cls.hInstance=(HMODULE)instance;
    cls.lpszClassName=L"SDL_app";RegisterClassW(&cls);
    HWND window=CreateWindowW(cls.lpszClassName,L"Dirt Town station test",0,0,0,32,32,nullptr,nullptr,cls.hInstance,nullptr);
    if(!window)return 7;
    auto waitForOffer=[&](const char* owner,const char* id){
        for(unsigned i=0;i<500 && api->offerState(owner,id)!=2;++i){
            PostMessageW(window,WM_NULL,0,0); MSG msg;
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))DispatchMessageW(&msg);
            Sleep(10);
        }
        return api->offerState(owner,id)==2;
    };
    auto offersFor=[&](const char* id,float price,const char* description=nullptr){
        auto offers=reinterpret_cast<Vec*(*)()>(base+0xdf740)();
        int seen=0;
        for(auto row=offers->begin;row!=offers->end;row+=72){
            if(strcmp(*reinterpret_cast<char**>(row),id))continue;
            if(*reinterpret_cast<float*>(row+64)!=price ||
               (description && strcmp(*reinterpret_cast<char**>(row+32),description)))return -1;
            ++seen;
        }
        return seen;
    };
    for(int price:{790000,12345}){
        if(price!=790000&&!api->price("DirtyAsphalt","da612c",float(price)))return 8;
        if(!waitForOffer("DirtyAsphalt","da612c"))return 10;
        if(offersFor("da612c",free?0:price)!=1)return 9;
        log<<"One offer at "<<(free?0:price)<<std::endl;
    }
    auto ship=reinterpret_cast<char*(*)()>(base+(latest?0x12d5220:0x12c6920))();
    auto shipmentFor=[&](const char* id)->Vec*{
        auto node=*reinterpret_cast<char**>(ship+40);
        while(node){
            int cmp=strcmp(id,*reinterpret_cast<char**>(node+32));
            if(!cmp)return reinterpret_cast<Vec*>(node+64);
            node=*reinterpret_cast<char**>(node+(cmp<0?16:24));
        }
        return nullptr;
    };
    auto sameIdShipment=[&](const char* id){
        auto items=shipmentFor(id);
        return items && items->end-items->begin==sizeof(String) && !strcmp(*reinterpret_cast<char**>(items->begin),id);
    };
    if(!sameIdShipment("da612c"))return 12;
    log<<"One same-ID shipment"<<std::endl;
    struct Expected { const char* owner;const char* id;int price; };
    std::vector<Expected> clients={{"MJDT10","dozer_dt10",980000},{"K1MLabs","k1m_dozer",120000},
        {"K1MLabs","k1m_hauler",150000},{"NativeAsphalt","hooklift_paving",150000},{"XLLoader","xl_loader",80000},
        {"MJWalce","compactor_wp12",320000},{"MJWalce","compactor_wp20",520000},
        {"MJWalce","compactor_wp25",650000},{"MJWalce","compactor_wg20",480000}};
    if(xlStartup) for(auto& client:clients)
        if(!strcmp(client.id,"xl_loader"))client.id="xl_loader_r2";
    if(mj)clients.insert(clients.end(),{
        {"MJDL50","mj_dl50",1450000},{"MJDA45S","mj_da45s",450000},{"MJDA45S","mjlb150",300000},
        {"MJDA45S","mjsd50",170000},{"MJDA45S","mjpt14",110000}});
    for(auto client:clients){
        if(!latest && (!strcmp(client.owner,"NativeAsphalt") || !strcmp(client.owner,"XLLoader")))continue;
        log<<"Checking station "<<client.id<<std::endl;
        if(!waitForOffer(client.owner,client.id) || offersFor(client.id,free?0:client.price)!=1)return 17;
        if(!sameIdShipment(client.id))return 19;
        if(!strcmp(client.owner,"MJDA45S") && strcmp(client.id,"mj_da45s")){
            // A live XL import can replace the board while waitForOffer pumps messages.
            // Read the board the station now uses, after registration and categorization.
            const auto* priorRows=board.rows;
            reinterpret_cast<Board*(*)(Board*)>(base+0x4d1850)(&board);
            unsigned matches=0,category=0;
            for(size_t i=0;i<board.count;++i){
                const auto& row=board.rows[i];
                if(row.id && !strcmp(row.id,client.id)){
                    ++matches;
                    category=row.flags & 0xff;
                }
            }
            log<<client.id<<" board changed "<<(priorRows!=board.rows)<<" rows "<<matches
               <<" category "<<category<<std::endl;
            if(matches!=1 || category!=2)return 32;
        }
        log<<client.id<<" client offer "<<(free?0:client.price)<<" and same-ID shipment"<<std::endl;
    }
    if(xlStartup){
        reinterpret_cast<Board*(*)(Board*)>(base+0x4d1850)(&board);
        unsigned current=0,legacy=0;
        for(size_t i=0;i<board.count;i++){
            auto id=board.rows[i].id;
            if(!id)continue;
            if(!strcmp(id,"xl_loader"))++legacy;
            if(!strcmp(id,"xl_loader_r2"))++current;
        }
        if(current!=1 || legacy!=1 || offersFor("xl_loader",0) || !sameIdShipment("xl_loader"))return 39;
        log<<"Only XL R2 visible with legacy shipment preserved"<<std::endl;
    }
    if(latest){
        // Exercise the real game reader with an empty, previously saved truck.
        alignas(32) char placement[0x240]{};
        auto& variant=*reinterpret_cast<String*>(placement+0x150);
        strcpy_s(variant.local,"hooklift_paving");
        variant.data=variant.local;
        variant.size=strlen(variant.local);
        auto& carried=*reinterpret_cast<String*>(placement+0x110);
        carried.data=carried.local;
        struct Spec { void *object, *owner; } spec{};
        using Reader=void*(*)(void*,const String*);
        using Finder=Spec*(*)(Spec*,void*,Spec*,const char*,void*,Reader);
        const auto find=reinterpret_cast<Finder>(base+0x1a015f0);
        const auto reader=*reinterpret_cast<Reader*>(base+0x1daf650);
        log<<"Reading saved paving truck"<<std::endl;
        find(&spec,nullptr,nullptr,"hooklift",placement,reader);
        if(!spec.object || !spec.owner || carried.size ||
           *reinterpret_cast<uintptr_t*>(spec.owner)!=base+0x1de1690)return 29;
        bool mesh=false;
        for(size_t i=0; i+sizeof(String)<=0x9c0; i+=8){
            const auto& field=*reinterpret_cast<String*>(static_cast<char*>(spec.object)+i);
            constexpr char name[]="hooklift_paving.mesh";
            if(field.size<sizeof(name)-1 || field.size>32768 || !field.data)continue;
            char suffix[sizeof(name)]{};
            if(ReadProcessMemory(GetCurrentProcess(),field.data+field.size-(sizeof(name)-1),suffix,sizeof(name)-1,nullptr)
               && !strcmp(suffix,name)){mesh=true;break;}
        }
        if(!mesh)return 30;
        log<<"Native hooklift_paving.mesh, saved empty carried state preserved"<<std::endl;
        if(mj){
            strcpy_s(variant.local,"mj_da45s");
            variant.size=strlen(variant.local);
            Spec tractor{};
            const auto hauler=reinterpret_cast<Finder>(base+0x19feeb0);
            const auto readHauler=*reinterpret_cast<Reader*>(base+0x1daf5e0);
            hauler(&tractor,nullptr,nullptr,"hauler",placement,readHauler);
            if(!tractor.object || !tractor.owner)return 33;
            const auto& model=*reinterpret_cast<String*>(static_cast<char*>(tractor.object)+0x720);
            const bool ok=model.data && model.size<32768 &&
                std::filesystem::path(std::string(model.data,model.size)).filename()=="mj_da45s.mesh";
            reinterpret_cast<void(*)(void*)>(base+0x1b18110)(tractor.owner);
            if(!ok)return 34;
            log<<"Native mj_da45s.mesh from the shared hauler reader"<<std::endl;
            if(!checkLoader(base,log))return 36;
        }
    }
    api->openMenu();
    PostMessageW(window,WM_KEYDOWN,VK_F10,0);
    MSG key{};
    if(!PeekMessageW(&key,window,WM_KEYDOWN,WM_KEYDOWN,PM_REMOVE) || key.message!=WM_KEYDOWN || key.wParam!=VK_F10)return 20;
    log<<"F10 passed through with legacy openMenu called"<<std::endl;
    if(offersFor("dl_profile_unlisted",0) || offersFor("dl_profile_missing",0) ||
       shipmentFor("dl_profile_unlisted") || shipmentFor("dl_profile_missing"))return 21;
    if(scan){
        log<<"Checking per-vehicle INI price and shipment"<<std::endl;
        if(offersFor("dl_profile_scan",free?0:24680)!=1 || !sameIdShipment("dl_profile_scan"))return 22;
        log<<"Checking default INI price and shipment"<<std::endl;
        if(offersFor("dl_profile_default",free?0:145000)!=1 || !sameIdShipment("dl_profile_default"))return 23;
        log<<"Checking native shop and delivery overrides"<<std::endl;
        auto existing=shipmentFor("dl_profile_existing");
        if(offersFor("dl_profile_existing",65432,"Native override")!=1 || !existing ||
           existing->end-existing->begin!=2*sizeof(String) || strcmp(*reinterpret_cast<char**>(existing->begin),"dozer") ||
           strcmp(*reinterpret_cast<char**>(existing->begin+sizeof(String)),"hauler"))return 24;
        auto conflict=shipmentFor("dl_profile_conflict");
        if(offersFor("dl_profile_conflict",0) || !conflict || conflict->end-conflict->begin!=sizeof(String) ||
           strcmp(*reinterpret_cast<char**>(conflict->begin),"dozer"))return 25;
        log<<"Checking explicit client takeover"<<std::endl;
        if(offersFor("dl_profile_late",free?0:145000)!=1 || !sameIdShipment("dl_profile_late"))return 26;
        if(!api->offer("LateClient","dl_profile_late","Late takeover",76543,1) || !waitForOffer("LateClient","dl_profile_late") ||
           offersFor("dl_profile_late",free?0:76543,"Late takeover")!=1 || !sameIdShipment("dl_profile_late"))return 27;
        log<<"Drop-in offers and same-ID shipments, INI prices, ignored unresolved items, preserved overrides and late client ownership (free="<<free<<")"<<std::endl;
    } else {
        if(offersFor("dl_profile_scan",0) || shipmentFor("dl_profile_scan"))return 28;
        log<<"Baseline before adding the profile mod"<<std::endl;
    }
    auto lib=GetModuleHandleW(L"DirtyLib.dll");
    auto runtime=reinterpret_cast<DirtyGetRuntimeApi>(GetProcAddress(lib,"DirtyLib_GetRuntimeAPI"))(1);
    DirtyRuntimeStatus status{sizeof(status)};
    if(!runtime||!runtime->status(&status)||status.state!=DIRTY_RUNTIME_UNSUPPORTED)return 13;
    auto registry=reinterpret_cast<char*(*)()>(base+(latest?0x3f5aa0:0x3e6fb0))();
    auto vehicles=reinterpret_cast<Vec*>(registry+0x18);
    int tested=0;
    for(auto row=vehicles->begin;row!=vehicles->end;row+=112){
        auto id=*reinterpret_cast<char**>(row);
        bool loader=latest && !strcmp(id,xlStartup?"xl_loader_r2":"xl_loader");
        if(!loader && strcmp(id,"da612c") && strcmp(id,"dozer_dt10"))continue;
        if(!checkFactory(base,row,loader?4:!strcmp(id,"da612c")?26:4,log,latest,loader && xlStartup))return 16;
        ++tested;
    }
    if(tested!=(latest?3:2))return 16;
    // checkFactory initializes the physics world before we build trailer shapes.
    if(mj && !checkTrailers(base,log))return 35;
    if(mj && !checkSpawnIdentity(base,log))return 37;
    log<<"PASS"<<std::endl;
    DestroyWindow(window);return 0;
}
BOOL WINAPI DllMain(HINSTANCE mod,DWORD why,void*){
    if(why==DLL_PROCESS_ATTACH){
        DisableThreadLibraryCalls(mod);
        if(auto thread=CreateThread(nullptr,0,check,mod,0,nullptr))CloseHandle(thread);
    }
    return TRUE;
}
