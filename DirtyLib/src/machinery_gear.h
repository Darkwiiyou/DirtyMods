#pragma once
#include "../shared/arrays.h"
#include <windows.h>
#include <array>
#include <map>
#include <mutex>
#include <string>
#include <vector>
#include "machinery_core.h"
namespace dirtygear {
struct alignas(16) Center {float x,y,z,w;};
template<class T> struct Span {T* begin;T* end;T* capacity;};
struct String {char* data;size_t length;char storage[16];};
struct Item {String id,mod,path;char* definition;void* owner;};
template<class T> inline T& field(char* p,size_t offset){return *reinterpret_cast<T*>(p+offset);}
inline bool matches(const String& s,const char* name){return s.data&&s.length==strlen(name)&&!memcmp(s.data,name,s.length);}
using Assemble=void(*)(char*,void*,uint32_t,Span<Center>*,Span<Center>*,void*);
using Finish=void(*)(char*,Span<uint32_t>*);
using Registry=const char*(*)();
inline Assemble nativeAssemble;inline Finish nativeFinish;inline Registry registry;
struct Registration {std::string owner;DirtyRunningGearSpec spec;};
inline std::mutex mutex;
inline std::map<std::string,Registration> specs;
inline bool installed=false;
inline bool conflict=false;
// Imported format-2 definitions and instantiated bodies have separate strides.
struct Layout { size_t definitionBody, body, spring, tune;
    size_t definitionOffset=0x1048, bodiesOffset=0x1058, contactsOffset=0xef8, itemsOffset=0x18; bool counted=false; size_t contactStride=0x1a0; };
inline Layout layout{0x130,128,0x84,0x564};
inline bool valid(const DirtyRunningGearSpec& s){
    if(s.size!=sizeof(s)||!s.bodyCount||s.bodyCount>128||!dirtymachinery::name(s.vehicleClass)||
       !dirtymachinery::name(s.modId)||!dirtymachinery::name(s.rootName)||
       !std::isfinite(s.travel)||s.travel<=0||s.travel>2||!std::isfinite(s.hz)||s.hz<.1||s.hz>10||
       !std::isfinite(s.damping)||s.damping<0||s.damping>2)return false;
    for(const auto& w:s.wheels){
        if(w.body<0||unsigned(w.body)>=s.bodyCount||!dirtymachinery::name(w.bodyName))return false;
        for(float p:{w.x,w.y,w.z})if(!std::isfinite(p)||std::abs(p)>100)return false;
    }
    return true;
}
inline bool same(const DirtyRunningGearSpec& a,const DirtyRunningGearSpec& b){
    if(a.bodyCount!=b.bodyCount||strcmp(a.vehicleClass,b.vehicleClass)||strcmp(a.modId,b.modId)||strcmp(a.rootName,b.rootName)||
       a.travel!=b.travel||a.hz!=b.hz||a.damping!=b.damping)return false;
    for(int i=0;i<8;++i){const auto& x=a.wheels[i];const auto& y=b.wheels[i];
        if(x.x!=y.x||x.y!=y.y||x.z!=y.z||x.body!=y.body||strcmp(x.bodyName,y.bodyName))return false;}
    return true;
}
inline bool identify(char* def,DirtyRunningGearSpec& out){
    auto reg=registry();if(!reg||!def)return false;
    auto rows=*reinterpret_cast<const Span<Item>*>(reg+layout.itemsOffset);
    if(!game::NormalizeArray(rows,layout.counted,sizeof(Item))||!rows.begin||rows.end<rows.begin||rows.end-rows.begin>4096)return false;
    std::lock_guard lock(mutex);
    for(auto i=rows.begin;i!=rows.end;++i)if(i->definition==def){
        for(const auto& entry:specs){const auto& s=entry.second.spec;
            if(!matches(i->id,s.vehicleClass)||!matches(i->mod,s.modId))continue;
            auto bodies=field<Span<char>>(def,0x20);
            if(!game::NormalizeArray(bodies,layout.counted,layout.definitionBody)||!bodies.begin||size_t(bodies.end-bodies.begin)!=s.bodyCount*layout.definitionBody||!matches(field<String>(bodies.begin,0),s.rootName))return false;
            for(const auto& w:s.wheels)if(!matches(field<String>(bodies.begin+w.body*layout.definitionBody,0),w.bodyName))return false;
            out=s;return true;
        }
    }
    return false;
}
struct Pending {char* machine;char* definition;uint32_t root;DirtyRunningGearSpec spec;};
inline thread_local std::vector<Pending> pending;
inline bool fourCenters(Span<Center> centers){
    return game::NormalizeArray(centers,layout.counted,sizeof(Center)) && centers.begin &&
        uintptr_t(centers.end)-uintptr_t(centers.begin)==4*sizeof(Center);
}
inline void rear(char* machine,void* world,uint32_t root,Span<Center>* a,Span<Center>* b,void* tune){
    auto def=field<char*>(machine,layout.definitionOffset);
    for(auto it=pending.begin();it!=pending.end();++it)if(it->machine==machine){pending.erase(it);break;}
    DirtyRunningGearSpec s{};
    if(identify(def,s)&&a&&b&&fourCenters(*a)&&fourCenters(*b)&&tune==def+layout.tune){
        auto spring=def+layout.spring;
        field<float>(spring,0)=0;field<float>(spring,4)=s.travel;field<float>(spring,8)=s.hz;field<float>(spring,12)=s.damping;
        field<uint8_t>(spring,16)=field<uint8_t>(spring,17)=0;
        const auto omega=6.28318530718f*s.hz;
        for(int i=0;i<8;++i){const auto& w=s.wheels[i];
            (i<4?a:b)->begin[i%4]={w.x,w.y+s.travel-9.80665f/(omega*omega),w.z,w.z};}
        pending.push_back({machine,def,root,s});
    }
    nativeAssemble(machine,world,root,a,b,tune);
}
inline void finish(char* machine,Span<uint32_t>* ids){
    for(auto it=pending.begin();it!=pending.end();++it)if(it->machine==machine){
        const auto row=*it;pending.erase(it);
        auto bodies=field<Span<char>>(machine,layout.bodiesOffset),contacts=field<Span<char>>(machine,layout.contactsOffset);
        if(!game::NormalizeArray(bodies,layout.counted,layout.body)||!game::NormalizeArray(contacts,layout.counted,layout.contactStride)||
           field<char*>(machine,layout.definitionOffset)!=row.definition||!bodies.begin||size_t(bodies.end-bodies.begin)!=row.spec.bodyCount*layout.body||
           field<uint32_t>(bodies.begin,0)!=row.root||!contacts.begin||contacts.end-contacts.begin!=8*layout.contactStride)break;
        for(int i=0;i<8;++i){
            const auto body=field<uint32_t>(bodies.begin,row.spec.wheels[i].body*layout.body);
            if(body!=UINT32_MAX&&field<uint32_t>(contacts.begin,i*layout.contactStride)==row.root)field<uint32_t>(contacts.begin,i*layout.contactStride)=body;
        }
        break;
    }
    nativeFinish(machine,ids);
}
inline bool (*installProfile)()=nullptr;
inline bool install(){
    if(installProfile)return installProfile();
    auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(image+dos->e_lfanew);
    const bool latest=nt->FileHeader.TimeDateStamp==1796986490 && nt->OptionalHeader.SizeOfImage==35143680;
    const bool current=nt->FileHeader.TimeDateStamp==1796913938 && nt->OptionalHeader.SizeOfImage==35074048;
    // 27345207 station attaches; running-gear call sites are not remapped yet.
    if(nt->FileHeader.TimeDateStamp==1797100152 && nt->OptionalHeader.SizeOfImage==35631104)return false;
    if(nt->Signature!=IMAGE_NT_SIGNATURE || (!latest && !current && (nt->FileHeader.TimeDateStamp!=1796842308 ||
       nt->OptionalHeader.SizeOfImage!=0x212c000)))return false;
    struct Call {uintptr_t block;int offset;std::array<uint8_t,8> bytes;const void* target;};
    // Both full instructions fit in naturally aligned eight-byte words.
    Call sites[]={{0x1b4810,0,{0xe8,0x1b,0x0d,0x16,0,0x48,0x8b,0x8c},reinterpret_cast<void*>(&finish)},
                  {0x1b4e48,3,{0x44,0x24,0x20,0xe8,0xf0,0x8c,0x0f,0},reinterpret_cast<void*>(&rear)}};
    if(latest){
        sites[0]={0x1d03c0,1,{0xf9,0xe8,0xaa,0x00,0x18,0x00,0x48,0x8b},reinterpret_cast<void*>(&finish)};
        sites[1]={0x1d0f08,1,{0xfa,0xe8,0xf2,0x7b,0x11,0x00,0x44,0x8b},reinterpret_cast<void*>(&rear)};
    } else if(current){
        sites[0]={0x1cbb40,1,{0xf9,0xe8,0xea,0x91,0x17,0x00,0x48,0x8b},reinterpret_cast<void*>(&finish)};
        sites[1]={0x1cc370,2,{0x89,0xf2,0xe8,0x49,0x10,0x11,0x00,0x44},reinterpret_cast<void*>(&rear)};
    }
    for(const auto& site:sites)if(std::memcmp(reinterpret_cast<void*>(image+site.block),site.bytes.data(),8))return false;
    SYSTEM_INFO info{};GetSystemInfo(&info);
    const uintptr_t mask=info.dwAllocationGranularity-1;
    uint8_t* relay=nullptr;
    for(uintptr_t p=(image+nt->OptionalHeader.SizeOfImage+mask)&~mask;p<image+0x70000000;){
        MEMORY_BASIC_INFORMATION region{};
        if(!VirtualQuery(reinterpret_cast<void*>(p),&region,sizeof(region)))break;
        if(region.State==MEM_FREE && region.RegionSize>=4096){
            relay=static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(p),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
            if(relay)break;
            p+=info.dwAllocationGranularity;continue;
        }
        auto next=(reinterpret_cast<uintptr_t>(region.BaseAddress)+region.RegionSize+mask)&~mask;
        if(next<=p)break;
        p=next;
    }
    if(!relay)return false;
    for(size_t i=0;i<2;++i){
        uint8_t jump[6]={0xff,0x25,0,0,0,0}; // RIP-relative indirect jump
        std::memcpy(relay+16*i,jump,sizeof(jump));
        std::memcpy(relay+16*i+6,&sites[i].target,8);
    }
    DWORD old;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return false;}
    FlushInstructionCache(GetCurrentProcess(),relay,32);
    if(latest)layout={0x190,224,0x94,0x704,0x1068,0x1078,0xf18};
    else if(current)layout={0x190,224,0x94,0x6d4};
    nativeAssemble=reinterpret_cast<Assemble>(image+(latest?0x2e8b00:current?0x2dd3c0:0x2adb40));
    nativeFinish=reinterpret_cast<Finish>(image+(latest?0x350470:current?0x344d30:0x315530));
    registry=reinterpret_cast<Registry>(image+(latest?0x3f5aa0:current?0x3e6fb0:0x3afcc0));
    // Install completion first. Until the root route is active it is an
    // exact passthrough; any in-flight completion can safely retain its relay.
    for(size_t i=0;i<2;++i){
        auto& site=sites[i];
        auto* block=reinterpret_cast<LONG64*>(image+site.block);
        int32_t distance=static_cast<int32_t>(reinterpret_cast<uintptr_t>(relay+16*i)-(image+site.block+site.offset+5));
        LONG64 expected,replacement;
        std::memcpy(&expected,site.bytes.data(),8);
        std::memcpy(site.bytes.data()+site.offset+1,&distance,4);
        std::memcpy(&replacement,site.bytes.data(),8);
        if(!VirtualProtect(block,8,PAGE_EXECUTE_READWRITE,&old))return false;
        bool ok=InterlockedCompareExchange64(block,replacement,expected)==expected;
        DWORD ignored;VirtualProtect(block,8,old,&ignored);
        FlushInstructionCache(GetCurrentProcess(),block,8);
        if(!ok)return false;
    }
    return true;
}
inline int registerGear(const char* owner,const DirtyRunningGearSpec* spec){
    if(!dirtymachinery::name(owner)||!spec||!valid(*spec))return -1;
    std::lock_guard lock(mutex);
    auto found=specs.find(spec->vehicleClass);
    if(found!=specs.end())return found->second.owner==owner&&same(found->second.spec,*spec)?1:-2;
    if(specs.size()>=64)return 0;
    if(!installed){if(!install()){conflict=true;return -2;}installed=true;conflict=false;}
    specs.emplace(spec->vehicleClass,Registration{owner,*spec});return 1;
}
}
