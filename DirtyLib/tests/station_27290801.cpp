// Isolated importer and station check. The runner supplies a disposable profile
// and verifies both Steam file hashes before starting the game.
#include "../sdk/client.hpp"
#include "../sdk/dirtyruntime.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <fstream>
#include <iterator>

struct String {char* data; size_t size; union {char local[16]; size_t capacity;};};
struct Vec {char *begin,*end,*capacity;};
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
    if(!std::filesystem::exists("station-27290801.fixture"))return 1;
    auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto pe=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    if(pe->FileHeader.TimeDateStamp!=1796913938 || pe->OptionalHeader.SizeOfImage!=35074048)return 2;
    auto api=dirtyLib();
    if(!api)return 3;
    std::ofstream log("station-result.txt");
    auto root=std::filesystem::absolute("profile/mods").string();
    String path{};path.data=root.data();path.size=path.capacity=root.size();
    Vec paths{reinterpret_cast<char*>(&path),reinterpret_cast<char*>(&path+1),reinterpret_cast<char*>(&path+1)};
    alignas(32) Vec parsed[16]{};
    reinterpret_cast<void(*)(Vec*,Vec*)>(base+0x3e2a70)(parsed,&paths);
    if(parsed[2].begin!=parsed[2].end || parsed[1].end-parsed[1].begin!=112 ||
       strcmp(*reinterpret_cast<char**>(parsed[1].begin),"da612c"))return 5;
    log<<"Imported da612c definition"<<std::endl;
    auto definition=*reinterpret_cast<uintptr_t*>(parsed[1].begin+96);
    if(!namedRows(definition,0x20,26,0x190,{"frame","receiver","auger"}))return 14;
    if(!namedRows(definition,0x690,32,0xb0,{"travel","turn","service_brake"}))return 15;
    log<<"Verified DA-612C layout: 26 bodies and 32 controls"<<std::endl;
    struct Board {void* rows;size_t count;};
    Board board{};
    reinterpret_cast<Board*(*)(Board*)>(base+0x4c2d50)(&board);
    if(!api->offer("StationTest","da612c","Station test",790000,1))return 6;
    WNDCLASSW cls{};cls.lpfnWndProc=DefWindowProcW;cls.hInstance=(HMODULE)instance;
    cls.lpszClassName=L"SDL_app";RegisterClassW(&cls);
    HWND window=CreateWindowW(cls.lpszClassName,L"Dirt Town station test",0,0,0,32,32,nullptr,nullptr,cls.hInstance,nullptr);
    if(!window)return 7;
    for(int price:{790000,12345}){
        if(price!=790000&&!api->price("StationTest","da612c",float(price)))return 8;
        for(unsigned i=0;i<500 && api->offerState("StationTest","da612c")!=2;++i){
            PostMessageW(window,WM_NULL,0,0);MSG msg;
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))DispatchMessageW(&msg);
            Sleep(10);
        }
        auto offers=reinterpret_cast<Vec*(*)()>(base+0xdf740)();int seen=0;
        for(auto r=offers->begin;r!=offers->end;r+=72)if(!strcmp(*reinterpret_cast<char**>(r),"da612c")){
            if(*reinterpret_cast<float*>(r+64)!=price)return 9;
            ++seen;
        }
        if(seen!=1||api->offerState("StationTest","da612c")!=2)return 10;
        log<<"One offer at "<<price<<std::endl;
    }
    auto ship=reinterpret_cast<char*(*)()>(base+0x12c6920)();
    char* node=*reinterpret_cast<char**>(ship+40);
    while(node){
        int cmp=strcmp("da612c",*reinterpret_cast<char**>(node+32));
        if(!cmp)break;
        node=*reinterpret_cast<char**>(node+(cmp<0?16:24));
    }
    if(!node)return 11;
    auto delivery=reinterpret_cast<Vec*>(node+64);
    if(delivery->end-delivery->begin!=sizeof(String)||strcmp(*reinterpret_cast<char**>(delivery->begin),"da612c"))return 12;
    log<<"One same-ID shipment"<<std::endl;
    auto lib=GetModuleHandleW(L"DirtyLib.dll");
    auto runtime=reinterpret_cast<DirtyGetRuntimeApi>(GetProcAddress(lib,"DirtyLib_GetRuntimeAPI"))(1);
    DirtyRuntimeStatus status{sizeof(status)};
    if(!runtime||!runtime->status(&status)||status.state!=DIRTY_RUNTIME_UNSUPPORTED)return 13;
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
