// Only installed in the disposable copy created by live_drop.py.
#include "../sdk/client.hpp"
#include "../sdk/dirtydrops.h"
#include "../sdk/dirtycapabilities.h"
#include <cmath>
#include <set>
#include <string>
#include <fstream>
struct String {char* data; size_t size; union {char local[16]; size_t capacity;};};
struct Vec {char *begin,*end,*capacity;};
#include "factory_27290801.hpp"
struct BoardRow {const char *id,*display,*heading;unsigned flags,padding;};
struct Board {BoardRow* rows;size_t count;};
DWORD WINAPI test(void*) {
    std::ofstream log("drop-test.txt");
    auto base=uintptr_t(GetModuleHandleW(nullptr));
    if(!dirtyLib())return 1;
    auto query=reinterpret_cast<DirtyDropStatusV1>(GetProcAddress(GetModuleHandleW(L"DirtyLib.dll"),"DirtyLib_DropStatusV1"));
    if(!query)return 2;
    auto wait=[&](auto ready){
        for(int n=0;n<500;n++) {if(ready()) return true; Sleep(20);}
        return false;
    };
    if(!wait([&]{return *reinterpret_cast<volatile unsigned char*>(base+0x1f155c0)!=0;}))return 3;
    auto check=[&](const char* id,int present,float price,bool hidden=false)->char*{
        Board board{};
        reinterpret_cast<Board*(*)(Board*)>(base+0x4d1850)(&board);
        auto registry=reinterpret_cast<char*(*)()>(base+0x3f5aa0)();
        auto& items=*reinterpret_cast<Vec*>(registry+24);
        auto table=reinterpret_cast<Vec*(*)()>(base+0xdf740)();
        char* match=nullptr;
        int imported=0,listed=0,offers=0,ships=0;
        for(auto p=items.begin;p!=items.end;p+=112) if(!strcmp(*reinterpret_cast<char**>(p),id)){
            ++imported; match=p;
        }
        for(size_t i=0;i<board.count;i++) if(!strcmp(board.rows[i].id,id))++listed;
        for(auto p=table->begin;p!=table->end;p+=72) if(!strcmp(*reinterpret_cast<char**>(p),id)){
            ++offers;
            if(*reinterpret_cast<float*>(p+64)!=price)return nullptr;
        }
        auto ship=reinterpret_cast<char*(*)()>(base+0x12d5220)();
        for(auto p=*reinterpret_cast<char**>(ship+40);p;){
            int cmp=strcmp(id,*reinterpret_cast<char**>(p+32));
            if(cmp) {p=*reinterpret_cast<char**>(p+(cmp<0?16:24)); continue;}
            auto& delivery=*reinterpret_cast<Vec*>(p+64);
            if(delivery.end-delivery.begin!=32 || strcmp(*reinterpret_cast<char**>(delivery.begin),id))return nullptr;
            ships++; break;
        }
        log<<id<<" items "<<imported<<" board "<<listed<<" offers "<<offers<<" shipments "<<ships<<std::endl;
        if(imported!=present || listed!=present || offers!=(hidden?0:present) || ships!=present)return nullptr;
        return present ? match : registry;
    };
    bool again=std::filesystem::exists("relaunch");
    if(std::filesystem::exists("xl-installer.fixture")) {
        const char* id="xl_loader_r2";
        if(!again) {
            if(!check(id,false,0))return 21;
            log<<"READY"<<std::endl;
            if(!wait([]{return std::filesystem::exists("refused-live");}) || !check(id,false,0))return 22;
            log<<"PASS"<<std::endl;
            return 0;
        }
        DirtyDropReceipt r{sizeof(r)};
        if(!wait([&]{return dirtyLib()->offerState("XLLoader",id)==2;}))return 22;
        Sleep(1200); // Include the next inbox scan.
        if(query(id,&r) || !check("xl_loader",true,80000,true))return 23;
        auto row=check(id,true,80000);
        if(!row || !checkFactory(base,row,4,log,true,true))return 24;
        log<<"PASS"<<std::endl;
        return 0;
    }
    if(!again){
        if(!check("yard_r3",false,0) || !check("yard_r4",false,0))return 4;
        log<<"READY"<<std::endl;
    }
    auto published=[&](const char* id,int rev){
        DirtyDropReceipt r{sizeof(r)};
        if(!wait([&]{return query(id,&r) && r.state!=DIRTY_DROP_PENDING;}))return false;
        log<<id<<" "<<r.reason<<std::endl;
        return r.state==DIRTY_DROP_PUBLISHED && r.revision==rev && !strcmp(r.owner,"Yard");
    };
    if(!published("yard_r3",3))return 5;
    auto get=reinterpret_cast<DirtyGetCapabilityApi>(GetProcAddress(GetModuleHandleW(L"DirtyLib.dll"),"DirtyLib_GetCapabilityAPI"));
    if(!get || !get(1) || get(2))return 14;
    auto state=[&](uint32_t service,uint32_t expected){
        DirtyCapability cap{sizeof(cap)};
        return get(1)->query(service,&cap) && cap.build==27314317 && cap.state==expected && cap.reason[0];
    };
    if(!state(DIRTY_SERVICE_IMPORT,DIRTY_CAP_READY) || !state(DIRTY_SERVICE_SIMULATION,DIRTY_CAP_UNSUPPORTED) ||
       !state(DIRTY_SERVICE_SAVE_MIGRATION,DIRTY_CAP_UNSUPPORTED))return 15;
    log<<"Capability status checked"<<std::endl;
    if(!again && !check("yard_r4",false,0))return 6;
    auto a=check("yard_r3",true,83000);
    if(!a)return 7;
    auto original=*reinterpret_cast<uintptr_t*>(a+96);
    if(!original)return 8;
    alignas(64) static char site[0x40000]{};
    reinterpret_cast<void(*)(void*)>(base+0xf20260)(site);
    auto world=site+0x4a20;
    reinterpret_cast<void(*)(void*)>(base+0x41cb00)(world);
    for(int i=0;i<3;++i)
        reinterpret_cast<unsigned*>(site+0x11d00)[i]=reinterpret_cast<unsigned(*)(void*)>(base+0x403c10)(world);
    auto& roster=*reinterpret_cast<Vec*>(site+0x15790);
    auto& placements=*reinterpret_cast<Vec*>(site+0x157a8);
    auto order=reinterpret_cast<int(*)(void*,String*)>(base+0xffc8f0);
    auto place=[&](char* row)->char*{
        auto id=reinterpret_cast<String*>(row);
        log<<"Order "<<id->data<<std::endl;
        int slot=order(site,id);
        if(slot<0 || !roster.begin || roster.end-roster.begin<8*(slot+1))return nullptr;
        auto m=reinterpret_cast<char**>(roster.begin)[slot];
        auto key=reinterpret_cast<String**>(placements.begin)[slot];
        if(!m || !key || strcmp(key->data,id->data) ||
           *reinterpret_cast<uintptr_t*>(m+0x1068)!=*reinterpret_cast<uintptr_t*>(row+96))return nullptr;
        log<<"Placement "<<key->data<<" slot "<<slot<<std::endl;
        return m;
    };
    auto first=place(a);
    if(!first)return 11;
    log<<"FIRST PUBLISHED"<<std::endl;
    if(!published("yard_r4",4) || !published("yard_r3",3))return 9;
    auto b=check("yard_r4",true,84000);
    a=check("yard_r3",true,83000);
    if(!a || !b || *reinterpret_cast<uintptr_t*>(a+96)!=original ||
       *reinterpret_cast<uintptr_t*>(b+96)==original)return 10;
    if(*reinterpret_cast<uintptr_t*>(first+0x1068)!=original || !place(b) || !place(a))return 12;
    // Reconstruct from the same placement ID saved by the game, with a fresh request.
    struct Request {void* placement; String item; float pose[4]; String name; Vec slots; uint64_t flags; Vec bodies;};
    static_assert(sizeof(Request)==0x90);
    for(auto row:{a,b}){
        auto expected=reinterpret_cast<String*>(row);
        Request request{};
        request.item.data=request.item.local;
        strcpy_s(request.item.local,expected->data);
        request.item.size=expected->size;
        request.name.data=request.name.local;
        request.flags=2;
        Vec result{};
        reinterpret_cast<Vec*(*)(Vec*,void*,Request*)>(base+0xff8d00)(&result,site,&request);
        if(!result.begin || result.end-result.begin!=8)return 16;
        auto index=*reinterpret_cast<size_t*>(result.begin);
        if(index>=size_t(roster.end-roster.begin)/8 || index>=size_t(placements.end-placements.begin)/8)return 17;
        auto m=reinterpret_cast<char**>(roster.begin)[index];
        auto key=reinterpret_cast<String**>(placements.begin)[index];
        if(!m || !key || strcmp(key->data,expected->data) ||
           *reinterpret_cast<uintptr_t*>(m+0x1068)!=*reinterpret_cast<uintptr_t*>(row+96))return 18;
        log<<"Restored "<<key->data<<" slot "<<index<<std::endl;
    }
    if(!again) {
        for(auto id:{"yard_r5","bad_r1"}) {
            DirtyDropReceipt r{sizeof(r)};
            if(!wait([&]{return query(id,&r)!=0;}) || r.state!=DIRTY_DROP_REJECTED || !check(id,false,0))return 19;
            log<<"Rejected "<<id<<" "<<r.reason<<std::endl;
        }
        DirtyDropReceipt r{sizeof(r)};
        if(query("cancel_r1",&r) || !check("cancel_r1",false,0))return 20;
    }
    if(!checkFactory(base,b,4,log,true,true))return 13;
    log<<"PASS"<<std::endl;
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE mod,DWORD why,void*){
    if(why==DLL_PROCESS_ATTACH){
        DisableThreadLibraryCalls(mod);
        if(auto t=CreateThread(nullptr,0,test,mod,0,nullptr))CloseHandle(t);
    }
    return TRUE;
}
