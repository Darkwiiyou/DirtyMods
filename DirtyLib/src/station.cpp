// Native station adapters. Keep game layouts and offsets out of client mods.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <climits>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

#include <wincrypt.h>
#include <mutex>
#include "game.h"
#include "staging3.h"

// Set once at process attach, before clients can queue work. The worker checks
// the revision, code and file hashes before it publishes a build number.
namespace dirtycore {
bool candidate = false;
HANDLE selected=nullptr;
// Older clients register on their own worker as soon as the DLL appears.
// Wait for file verification before making a permanent provider decision.
bool awaitSite(){
    if(!candidate)return true;
    if(selected && WaitForSingleObject(selected,10000)!=WAIT_OBJECT_0)return false;
    return game::staging3::siteEnabled;
}
bool acceptsListings();
const char* failure = "Build selection in progress";

bool matchesImage(uintptr_t base) {
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    return nt->Signature == IMAGE_NT_SIGNATURE &&
           nt->FileHeader.TimeDateStamp == game::staging3::timestamp &&
           nt->OptionalHeader.SizeOfImage == game::staging3::imageSize;
}
}
#include "site_staging3.h"
#include "native_family_dispatch.h"
namespace nativefamilies { namespace { Aliases aliases; bool prepareTrailers(); } }
#include "family_relay.h"
#include "registry.h"
#include "../sdk/actions.h"
#include "log.h"
#include "../sdk/dirtyvehicles.h"
#include "../sdk/dirtymodelpose.h"
#include <cstdarg>
#include "runtime_events.h"
#include "runtime_hook.h"
#include "native_controller.h"
#include "machinery_payload.h"
#include "machinery_gear.h"
#include "timing.h"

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
std::atomic<bool> runningGearReady{false};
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
struct StationLayout {
    DWORD timestamp, imageSize;
    uintptr_t catalogue, shipments, board, insert, items, initialized;
    size_t itemsOffset = 0x18;
    uint32_t build = 0;
    bool counted = false;
};
constexpr StationLayout station67753{1796842308,34783232,0xdeef0,0x1287400,0x48bb10,0x1b47440,0x3afcc0,0x1ebcc80,0x18,27267753};
constexpr StationLayout station90801{1796913938,35074048,0xdf740,0x12c6920,0x4c2d50,0x1b872c0,0x3e6fb0,0x1f03c40,0x18,27290801};
constexpr StationLayout station14317{1796986490,35143680,0xdf740,0x12d5220,0x4d1850,0x1b98c80,0x3f5aa0,0x1f14c40,0x18,27314317};
constexpr StationLayout station45207{1797100152,35631104,0xe5b40,0x133b8e0,0x50bd60,0x1c00880,0x4270f0,0x1f8ac40,0x30,27345207};
constexpr StationLayout stationStaging3{
    game::staging3::timestamp, game::staging3::imageSize, game::staging3::profile.catalogue.rva,
    game::staging3::profile.ship_list.rva, site3::boardEntry, game::staging3::profile.tree_insert.rva,
    site3::itemsEntry, site3::itemsGuard, 0x30, game::staging3::steamBuild, game::staging3::profile.counted_arrays
};
const StationLayout* stationLayout=nullptr;
uint32_t selectedBuild() {
    if (stationLayout) return stationLayout->build;
    return dirtycore::candidate && !dirtycore::failure ? game::staging3::steamBuild : 0;
}
bool stagingStation() {
    return stationLayout==&station45207 || stationLayout==&station14317 || stationLayout==&stationStaging3;
}
bool buildMatch(const StationLayout& layout) {
    image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(image+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->FileHeader.TimeDateStamp!=layout.timestamp ||
       nt->OptionalHeader.SizeOfImage!=layout.imageSize) return false;
    const bool itemsOk=layout.itemsOffset==0x30
        ? std::memcmp(reinterpret_cast<void*>(image+layout.items),"\x53\x48\x83\xec\x40",5)==0
        : std::memcmp(reinterpret_cast<void*>(image+layout.items),"\x41\x57\x41\x56\x57\x56\x53",7)==0;
    return std::memcmp(reinterpret_cast<void*>(image+layout.catalogue),"\x56\x53\x48\x81\xec\x88\x00\x00\x00",9)==0 &&
           std::memcmp(reinterpret_cast<void*>(image+layout.shipments),"\x41\x57\x41\x56\x57\x56\x53",7)==0 &&
           std::memcmp(reinterpret_cast<void*>(image+layout.board),"\x41\x57\x41\x56\x41\x55\x41\x54",8)==0 &&
           std::memcmp(reinterpret_cast<void*>(image+layout.insert),"\x84\xc9\x4c\x89\x42\x08",6)==0 &&
           itemsOk;
}
namespace dirtyvehicles {bool value(const char*,ptrdiff_t,const char*,const char*,float*);}
#include "grade.h"
bool ensureAxisProvider() {
    static const bool available=installGradeSensors();
    return available;
}
template<class T> bool decodeRows(const void*,size_t,Vector<T>&);
#include "vehicles.h"
#include "native_machinery.h"
#include "native_runtime.h"
#include "dt10_tracks.h"
#include "menu.h"
#include "actions.h"
template<class T> bool validRange(const Vector<T>& rows, size_t limit) {
    const auto first = reinterpret_cast<uintptr_t>(rows.begin);
    const auto end = reinterpret_cast<uintptr_t>(rows.end);
    const auto capacity = reinterpret_cast<uintptr_t>(rows.capacity);
    if (!first) return !end && !capacity;
    return first % alignof(T) == 0 && first <= end && end <= capacity &&
           (end - first) % sizeof(T) == 0 && (capacity - first) % sizeof(T) == 0 &&
           (end - first) / sizeof(T) <= limit;
}
// Convert only at the game boundary. All reconciliation uses checked pointer ranges.
template<class T> struct Counted { T* data; size_t count, capacity; };
static_assert(sizeof(Counted<Offer>) == sizeof(Vector<Offer>));
template<class T> bool decodeRows(const void* raw, size_t limit, Vector<T>& rows) {
    if (!raw) return false;
    if (!stationLayout || !stationLayout->counted) {
        memcpy(&rows,raw,sizeof rows);
        return validRange(rows,limit);
    }
    Counted<T> v;
    memcpy(&v,raw,sizeof v);
    auto start=reinterpret_cast<uintptr_t>(v.data);
    if ((!start && v.capacity) || start % alignof(T) || v.count > limit || v.count > v.capacity ||
        v.capacity > (UINTPTR_MAX-start)/sizeof(T)) return false;
    rows={v.data,reinterpret_cast<T*>(start+v.count*sizeof(T)),reinterpret_cast<T*>(start+v.capacity*sizeof(T))};
    return true;
}
template<class T> void encodeRows(void* raw, Vector<T> rows) {
    if (stationLayout && stationLayout->counted) {
        Counted<T> v{rows.begin, rows.begin ? size_t(rows.end-rows.begin) : 0,
                     rows.begin ? size_t(rows.capacity-rows.begin) : 0};
        memcpy(raw,&v,sizeof v);
    } else memcpy(raw,&rows,sizeof rows);
}
Vector<VehicleItem> profileItems() {
#ifdef DIRTYLIB_VEHICLE_FIXTURE
    const auto registry=dirtyvehicles::fixtureRegistry;
#else
    const auto registry=reinterpret_cast<const char*(*)()>(image+stationLayout->items)();
#endif
    if (!registry) return {};
    Vector<VehicleItem> items{};
    return decodeRows(registry+stationLayout->itemsOffset,4096,items) ? items : Vector<VehicleItem>{};
}
bool isProfileItem(const char* id) {
    auto items=profileItems();
    for (auto item=items.begin; item!=items.end; ++item)
        if (item->definition && matches(item->id,id)) return true;
    return false;
}
BoardSpan stationBoard() {
    // Let the game select its Steam profile before consulting its lazy native registry.
    if (!*reinterpret_cast<volatile unsigned char*>(image+stationLayout->initialized)) return {};
    BoardSpan board{};
    reinterpret_cast<BoardSpan*(*)(BoardSpan*)>(image+stationLayout->board)(&board);
    return board.count<=1024 ? board : BoardSpan{};
}
bool registered(const BoardSpan& board,const char* vehicle,bool trailer=false) {
    if (!board.rows) return false;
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
    if(!header->parent || !*count || *count>4096) return false;
    size_t remaining=*count;
    ShipNode* parent=header;
    bool left=true;
    for(auto n=header->parent;n;) {
        if (!remaining-- || !n->key.data || !n->key.length || n->key.length>1024) return false;
        const int cmp=std::string_view(vehicle).compare(std::string_view(n->key.data,n->key.length));
        if (!cmp) {
            Vector<GameString> delivery{};
            return decodeRows(&n->delivery,1,delivery) && delivery.begin &&
                   delivery.end==delivery.begin+1 && matches(*delivery.begin,vehicle);
        }
        parent=n; left=cmp<0; n=left?n->left:n->right;
    }
    if (*count==4096) return false;
    auto node=static_cast<ShipNode*>(allocate(sizeof(ShipNode)));
    auto item=static_cast<GameString*>(allocate(sizeof(GameString)));
    if(!node||!item) {release(node);release(item);return false;}
    *node={}; *item={};
    if(!copy(node->key,vehicle,strlen(vehicle)) || !copy(*item,vehicle,strlen(vehicle))) {
        clear(node->key); clear(*item); release(item); release(node); return false;
    }
    encodeRows(&node->delivery,Vector<GameString>{item,item+1,item+1});
    insert(left,node,parent,header);
    ++*count;
    return true;
}
bool addDelivery(const char* vehicle) {
    auto ship=reinterpret_cast<char*(*)()>(image+stationLayout->shipments)();
    if(!ship) return false;
    auto header=reinterpret_cast<ShipNode*>(ship+32);
    auto count=reinterpret_cast<size_t*>(ship+64);
    return mergeDelivery(header,count,vehicle,reinterpret_cast<InsertDelivery>(image+stationLayout->insert));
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
bool validOffers(const Vector<Offer>* table) {
    return table && validRange(*table,1024);
}
Offer* findOffer(const Vector<Offer>& table,const char* id) {
    for(auto row=table.begin;row!=table.end;++row)
        if(matches(row->id,id)) return row;
    return nullptr;
}
// Keep track of the actual rows we supplied so a client registering late can
// replace its automatic description and price without changing a native offer.
std::map<std::string,const char*> automaticOfferTags;
// Retain the old buffer because the station can hold pointers to its rows.
// A profile reload may withdraw only an entry that this client published.
bool rebuildOffers(Vector<Offer>* v, Listing& listing, bool free, bool automatic, bool ship, Offer* remove) {
    const char* vehicle=listing.id.c_str();
    const size_t count=v->begin ? static_cast<size_t>(v->end-v->begin) : 0;
    if (remove && (!count || remove < v->begin || remove >= v->end || automatic || ship)) return false;
    if (!remove && count>=1024) return false;
    const size_t total=remove ? count-1 : count+1;
    if (!total) {
        *v={};
        listing.publishedTag=nullptr;
        return true;
    }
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
        if (&old == remove) continue;
        ok=old.id.data && old.tagline.data && old.id.length<=1024 && old.tagline.length<=65536 &&
            append(old.id.data,old.id.length,old.tagline.data,old.tagline.length,old.price);
    }
    if(ok && !remove) ok=append(vehicle,listing.id.size(),listing.text.c_str(),listing.text.size(),free?0.f:listing.price);
    if(ok && (automatic || ship)) ok=addDelivery(vehicle);
    if(!ok) {for(size_t i=0;i<next;i++){clear(rows[i].id);clear(rows[i].tagline);}release(rows);return false;}
    for(size_t i=0, dest=0;i<count;++i) {
        auto& old=v->begin[i];
        if (&old == remove) continue;
        if (dirtycore::candidate) {
            auto client=listings.find(old.id.data);
            if(client!=listings.end() && client->second.publishedTag==old.tagline.data)
                client->second.publishedTag=rows[dest].tagline.data;
        } else if (!automaticOfferTags.empty()) {
            auto tag=automaticOfferTags.find(old.id.data);
            if(tag!=automaticOfferTags.end() && tag->second==old.tagline.data) tag->second=rows[dest].tagline.data;
        }
        ++dest;
    }
    if (dirtycore::candidate) listing.publishedTag=remove ? nullptr : rows[count].tagline.data;
    if(automatic) automaticOfferTags[listing.id]=rows[count].tagline.data;
    *v={rows,rows+total,rows+total};
    return true;
}
bool mergeOffer(Vector<Offer>* v,Listing& listing,bool free,bool automatic=false,bool ship=false) {
    if(!validOffers(v)) return false;
    const char* vehicle=listing.id.c_str();
    if(auto row=findOffer(*v,vehicle)) {
        if(automatic) return false;
        auto tag=automaticOfferTags.find(listing.id);
        const bool claimed=tag!=automaticOfferTags.end() && tag->second==row->tagline.data;
        if(claimed) {
            GameString text{};
            if(!copy(text,listing.text.c_str(),listing.text.size())) return false;
            if(ship && !addDelivery(vehicle)) { clear(text); return false; }
            row->tagline=text;
            if(text.data==text.small) row->tagline.data=row->tagline.small;
            automaticOfferTags.erase(tag);
        }
        else if(ship && !addDelivery(vehicle)) return false;
        if(free || listing.explicitPrice || claimed) row->price=free ? 0.f : listing.price;
        return true;
    }
    return rebuildOffers(v,listing,free,automatic,ship,nullptr);
}
bool fileSHA256(const std::filesystem::path&,BYTE (&)[32]);
#include "drops.inl"
#include "profile_offers.h"
#include "station_staging3.inl"
BOOL CALLBACK gameWindow(HWND wnd,LPARAM data) {
    DWORD pid;DWORD thread=GetWindowThreadProcessId(wnd,&pid);
    if(pid!=GetCurrentProcessId() || GetWindow(wnd,GW_OWNER)) return TRUE;
    wchar_t title[128]{},cls[128]{};
    GetWindowTextW(wnd,title,128); GetClassNameW(wnd,cls,128);
    if(wcscmp(cls,L"SDL_app") || !wcsstr(title,L"Dirt Town")) return TRUE;
    dirtycontroller::gameWindow=wnd;
    *reinterpret_cast<DWORD*>(data)=thread;return FALSE;
}
#include "terrain_adapter.h"
#include "native_materials.h"
#include "runtime.h"
bool dirtycore::acceptsListings() {
    // A client may register while the worker hashes the files. Only the
    // verified station thread can apply its queued request.
    return !candidate || !runtimeadapter::initialized || (!failure && stationLayout);
}
extern "C" __declspec(dllexport) const DirtyActionApi* DirtyLib_GetActionAPI(uint32_t version) {
    static const DirtyActionApi api{sizeof(DirtyActionApi), 1, modactions::visit, modactions::queue};
    return version == 1 ? &api : nullptr;
}
#include "native_diagnostics.h"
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
#include "hooklift.inl"
#include "native_tipper.h"
#include "native_vehicle_panel.h"
#include "native_road.h"

extern "C" __declspec(dllexport) const DirtyMachineryApi* DirtyLib_GetMachineryAPI(uint32_t version) {
    using namespace machineryadapter;
    static const DirtyMachineryApi api={sizeof(api),1,registerRig,submit,clear,bodyContact,cabToggle,
        +[](const char* owner,const DirtyRunningGearSpec* spec)->int{return dirtycore::awaitSite() && (nativeReady||runningGearReady.load())?dirtygear::registerGear(owner,spec):0;}};
    return version==1?&api:nullptr;
}

extern "C" __declspec(dllexport) const DirtyRuntimeApi* DirtyLib_GetRuntimeAPI(uint32_t version) {
    static const DirtyRuntimeApi api={sizeof(api),1,runtimeadapter::subscribe,runtimeadapter::unsubscribe,runtimeadapter::status};
    return version==1?&api:nullptr;
}

extern "C" __declspec(dllexport) uintptr_t DirtyLib_ModelPoseOwner() {
    return dt10tracks::drawingOwner;
}

extern "C" __declspec(dllexport) int DirtyLib_RegisterModelPose(uint32_t abi, int nodes, int primitives,
    int marker, const char* name, DirtyModelPoseCallback callback) {
    if (dirtycore::candidate && (!dirtycore::awaitSite() || !dt10tracks::profileAvailable())) return 0;
    return dt10tracks::observe(abi,nodes,primitives,marker,name,callback);
}
#include "capabilities.inl"
#include "simulation.inl"
