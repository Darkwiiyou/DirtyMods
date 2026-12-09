// Build 27267753 adapter. Keep native layouts and offsets out of client mods.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>

#include <wincrypt.h>
#include <mutex>
#include "registry.h"
#include "game.h"
#include "log.h"
#include "../sdk/dirtyvehicles.h"
#include "../sdk/dirtymodelpose.h"
#include <cstdarg>

namespace {
struct GameString { char* data; size_t length; union { char small[16]; size_t capacity; }; };
struct Offer { GameString id, tagline; float price; unsigned padding; };
template<class T> struct Vector { T* begin; T* end; T* capacity; };
struct ShipNode { int color, pad; ShipNode *parent, *left, *right; GameString key; Vector<GameString> delivery; };
struct BoardRow { const char *id,*display,*heading; unsigned flags,padding; };
struct BoardSpan { BoardRow* rows; size_t count; };
struct VehicleItem { GameString id, mod, path; uintptr_t definition, owner; };
static_assert(sizeof(VehicleItem)==112 && offsetof(VehicleItem,definition)==96);
static_assert(sizeof(GameString)==32 && sizeof(Offer)==72 && sizeof(ShipNode)==88 && sizeof(BoardRow)==32);
HMODULE self;
HHOOK windowHook;
FILE* logFile;
bool running=false; std::atomic<bool> gradeWanted{false};
std::atomic<bool> nativeReady{false};
uintptr_t image;
void* (*allocate)(size_t);
void (*release)(void*);
bool matches(const GameString& s,const char* text) {
    return s.length==std::strlen(text) && s.data && std::memcmp(s.data,text,s.length)==0;
}
bool copy(GameString& out,const char* text,size_t length) {
    out.length=length;
    out.data=out.small;
    if (length>=sizeof(out.small)) {
        out.data=static_cast<char*>(allocate(length+1));
        if (!out.data) return false;
        out.capacity=length;
    }
    std::memcpy(out.data,text,length); out.data[length]=0;
    return true;
}
void clear(GameString& s) { if(s.data && s.data!=s.small) release(s.data); }
constexpr uintptr_t catalogueRva = 0xDEEF0;
bool buildMatch() {
    image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(image+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->FileHeader.TimeDateStamp!=1796842308 || nt->OptionalHeader.SizeOfImage!=0x212c000) return false;
    return std::memcmp(reinterpret_cast<void*>(image+catalogueRva),"\x56\x53\x48\x81\xec\x88\x00\x00\x00",9)==0 &&
           std::memcmp(reinterpret_cast<void*>(image+0x1287400),"\x41\x57\x41\x56\x57\x56\x53",7)==0 &&
           std::memcmp(reinterpret_cast<void*>(image+0x48BB10),"\x41\x57\x41\x56\x41\x55\x41\x54",8)==0 &&
           std::memcmp(reinterpret_cast<void*>(image+0x1B47440),"\x84\xc9\x4c\x89\x42\x08",6)==0;
}
namespace dirtyvehicles {bool value(const char*,ptrdiff_t,const char*,const char*,float*);}
#include "grade.h"
bool ensureAxisProvider() {
    static const bool available=installGradeSensors();
    return available;
}
#include "vehicles.h"
#include "dt10_tracks.h"
#include "menu.h"
bool isProfileItem(const char* id) {
    const auto registry=reinterpret_cast<const char*(*)()>(image+0x3afcc0)();
    if (!registry) return false;
    const auto items=*reinterpret_cast<const Vector<VehicleItem>*>(registry+0x18);
    if (!items.begin || items.end-items.begin>4096) return false;
    for (auto item=items.begin; item!=items.end; ++item)
        if (item->definition && matches(item->id,id)) return true;
    return false;
}
bool registered(const char* vehicle,bool trailer=false) {
    // Let the game select its Steam profile before consulting its lazy native registry.
    if (!*reinterpret_cast<volatile unsigned char*>(image+0x1EBCC80)) return false;
    BoardSpan board{};
    reinterpret_cast<BoardSpan*(*)(BoardSpan*)>(image+0x48BB10)(&board);
    if (!board.rows || board.count>1024) return false;
    
    for(size_t i=0;i<board.count;i++) {
        auto& row=board.rows[i];
        if (!row.id || std::strcmp(row.id,vehicle)!=0) continue;
        if (trailer) {
            if (!isProfileItem(vehicle)) return false;
            row.flags=(row.flags & ~0xffu) | 2u;
        }
        return true;
    }
    return false;
}
using InsertDelivery=void(*)(bool,ShipNode*,ShipNode*,ShipNode*);
bool mergeDelivery(ShipNode* header,size_t* count,const char* vehicle,InsertDelivery insert) {
    if(!header->parent || *count>4096) return false;
    ShipNode* parent=header;
    bool left=true;
    for(auto n=header->parent;n;) {
        int cmp=std::strcmp(vehicle,n->key.data);
        if (!cmp) return n->delivery.begin && n->delivery.end==n->delivery.begin+1 && matches(*n->delivery.begin,vehicle);
        parent=n; left=cmp<0; n=left?n->left:n->right;
    }
    auto node=static_cast<ShipNode*>(allocate(sizeof(ShipNode)));
    auto item=static_cast<GameString*>(allocate(sizeof(GameString)));
    if(!node||!item) {release(node);release(item);return false;}
    *node={}; *item={};
    if(!copy(node->key,vehicle,strlen(vehicle)) || !copy(*item,vehicle,strlen(vehicle))) {
        clear(node->key); clear(*item); release(item); release(node); return false;
    }
    node->delivery={item,item+1,item+1};
    insert(left,node,parent,header);
    ++*count;
    return true;
}
bool addDelivery(const char* vehicle) {
    auto ship=reinterpret_cast<char*(*)()>(image+0x1287400)();
    if(!ship) return false;
    auto header=reinterpret_cast<ShipNode*>(ship+32);
    auto count=reinterpret_cast<size_t*>(ship+64);
    return mergeDelivery(header,count,vehicle,reinterpret_cast<InsertDelivery>(image+0x1B47440));
}
bool freeProfile() {
    wchar_t exe[MAX_PATH]{};
    if(!GetModuleFileNameW(nullptr,exe,MAX_PATH)) return false;
    auto root=std::filesystem::path(exe).parent_path()/L"mods"/L"DirtyTools";
    auto contents=[](const std::filesystem::path& path) {
        std::ifstream f(path,std::ios::binary|std::ios::ate);
        if(!f||f.tellg()<=0||f.tellg()>65536) return std::string{};
        std::string bytes(static_cast<size_t>(f.tellg()),'\0'); f.seekg(0);
        return f.read(bytes.data(),bytes.size()) ? bytes : std::string{};
    };
    auto active=contents(root/L"override"/L"shop.toml");
    return !active.empty() && (active==contents(root/L"catalogues"/L"free.toml") ||
                                active==contents(root/L"catalogues"/L"expanded-free.toml"));
}
bool mergeOffer(Vector<Offer>* v,const Listing& listing,bool free) {
    if(!v) return false;
    const size_t count=v->begin ? static_cast<size_t>(v->end-v->begin) : 0;
    if(count>1024 || (!v->begin && v->end)) return false;
    const char* vehicle=listing.id.c_str();
    for(size_t i=0;i<count;i++) {
        auto& row=v->begin[i];
        if(matches(row.id,vehicle)) {
            if(free || listing.explicitPrice) row.price=free ? 0.f : listing.price;
            return true;
        }
    }
    const size_t total=count+1;
    auto rows=static_cast<Offer*>(allocate(total*sizeof(Offer)));
    if(!rows) return false;
    std::memset(rows,0,total*sizeof(Offer));
    size_t next=0;
    auto append=[&](const char* id,size_t idSize,const char* tagline,size_t tagSize,float price) {
        auto& row=rows[next++];
        row.price=price;
        return copy(row.id,id,idSize) && copy(row.tagline,tagline,tagSize);
    };
    bool ok=true;
    for(size_t i=0;ok && i<count;i++) {
        auto& old=v->begin[i];
        ok=append(old.id.data,old.id.length,old.tagline.data,old.tagline.length,old.price);
    }
    if(ok) ok=append(vehicle,listing.id.size(),listing.text.c_str(),listing.text.size(),free?0.f:listing.price);
    if(!ok) {for(size_t i=0;i<next;i++){clear(rows[i].id);clear(rows[i].tagline);}release(rows);return false;}
    // An earlier publisher or native UI may retain the old table. Each new ID appends once.
    *v={rows,rows+total,rows+total};
    return true;
}
BOOL CALLBACK gameWindow(HWND wnd,LPARAM data) {
    DWORD pid;DWORD thread=GetWindowThreadProcessId(wnd,&pid);
    if(pid!=GetCurrentProcessId() || GetWindow(wnd,GW_OWNER)) return TRUE;
    wchar_t title[128]{},cls[128]{};
    GetWindowTextW(wnd,title,128); GetClassNameW(wnd,cls,128);
    if(wcscmp(cls,L"SDL_app") || !wcsstr(title,L"Dirt Town")) return TRUE;
    *reinterpret_cast<DWORD*>(data)=thread;return FALSE;
}
#include "runtime.h"
#include "terrain_adapter.h"
void Log(const char* format,...) {
    if(!logFile) return;
    va_list args;
    va_start(args,format);vfprintf(logFile,format,args);va_end(args);
    fputc('\n',logFile);
}
extern "C" __declspec(dllexport) const DirtyVehicleApi* DirtyLib_GetVehicleAPI(uint32_t version) {
    using namespace dirtyvehicles;
    static const DirtyVehicleApi api={sizeof(DirtyVehicleApi),1,enumerate,atSlot,seat,attachment,pose,velocity,wheel,setAxis,clearAxis,position};
    return version==1 ? &api : nullptr;
}
#include "native_families.inl"

extern "C" __declspec(dllexport) uintptr_t DirtyLib_ModelPoseOwner() {
    return dt10tracks::drawingOwner;
}

extern "C" __declspec(dllexport) int DirtyLib_RegisterModelPose(uint32_t abi, int nodes, int primitives,
    int marker, const char* name, DirtyModelPoseCallback callback) {
    return dt10tracks::observe(abi,nodes,primitives,marker,name,callback);
}
