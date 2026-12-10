#pragma once
#include "machinery_core.h"
#include <cstddef>
namespace dirtymachinery {
template<class T> struct Span {T* begin;T* end;T* capacity;};
struct String {char* data;size_t length;char storage[16];};
template<class T> inline T& field(char* p,size_t offset){return *reinterpret_cast<T*>(p+offset);}
inline bool matches(const String& s,const char* name){return s.data && s.length==strlen(name) && !memcmp(s.data,name,s.length);}
struct alignas(16) MassProperties {
    float kg,pad[3],inertia[4][4];
};
static_assert(sizeof(MassProperties)==0x50);

// Use the format-2 factory's dynamic-body mass setter on the simulation
// thread, before the physics step. Only this instance's body IDs are used.
inline bool applyPayload(uintptr_t image,char* machine,void* world,const DirtyMachinerySpec& rig,const float* loads){
    const auto def=field<char*>(machine,0x1048);
    if(!def || !valid(rig))return false;
    const auto specs=field<Span<char>>(def,0x20),bodies=field<Span<char>>(machine,0x1058);
    if(!specs.begin||!bodies.begin||specs.end-specs.begin!=ptrdiff_t(rig.bodyCount)*0x130||bodies.end-bodies.begin!=ptrdiff_t(rig.bodyCount)*128)return false;
    const auto springs=field<Span<float>>(machine,0x278),dampers=field<Span<float>>(machine,0x290);
    if(!springs.begin||springs.end-springs.begin!=rig.wheelCount||!dampers.begin||dampers.end-dampers.begin!=rig.wheelCount)return false;
    auto api=reinterpret_cast<char*(*)(void*)>(image+0x3bde20)(world);
    auto manager=api?field<char*>(api,0xd8):nullptr;
    if(!manager)return false;
    char* motion[DMACH_MAX_CARRIERS]{};
    for(unsigned i=0;i<rig.carrierCount;++i){
        const auto& c=rig.carriers[i];
        auto spec=specs.begin+c.body*0x130;
        if(!std::isfinite(loads[i])||loads[i]<0||loads[i]>c.maxKg||!matches(field<String>(spec,0),c.name)||
           !field<uint8_t>(spec,0xb0))return false;
        const uint32_t id=field<uint32_t>(bodies.begin+c.body*128,0),slot=id&0x7fffff;
        if(slot>=field<size_t>(manager,0))return false;
        auto body=field<char**>(manager,0x10)[slot];
        if(!body||(uintptr_t(body)&1)||field<uint32_t>(body,0x80)!=id)return false;
        motion[i]=field<char*>(body,0x58);
        if(!motion[i]||!(field<float>(motion[i],0x58)>0))return false;
    }
    MassProperties properties[DMACH_MAX_CARRIERS]{};
    float gross=0;
    for(auto b=specs.begin;b!=specs.end;b+=0x130)gross+=field<float>(b,0x20);
    for(unsigned i=0;i<rig.carrierCount;++i){
        const auto& c=rig.carriers[i];
        auto spec=specs.begin+c.body*0x130;
        auto& props=properties[i];
        props.kg=field<float>(spec,0x20)+loads[i];
        gross+=loads[i];
        if(!std::isfinite(props.kg)||props.kg<=0)return false;
        const float lengths[]={c.width,c.height,c.length};
        for(int j=0;j<3;++j){
            float a=lengths[(j+1)%3],b=lengths[(j+2)%3];
            props.inertia[j][j]=field<float>(spec,0xa0+4*j)+loads[i]*(a*a+b*b)/12.f;
        }
        for(int j=0;j<3;++j)if(!std::isfinite(props.inertia[j][j])||props.inertia[j][j]<=0)return false;
        props.inertia[3][3]=1.f;
    }
    if(!std::isfinite(gross)||gross<=0)return false;
    for(unsigned i=0;i<rig.carrierCount;++i){
        const auto& props=properties[i];
        if(std::abs(1.f/field<float>(motion[i],0x58)-props.kg)<.02f)continue;
        reinterpret_cast<void(*)(void*,unsigned,const MassProperties*)>(image+0x15dcee0)(motion[i],0x3f,&props);
    }
    // Self-level with the same ride frequency and damping ratio as the factory.

    const float omega=6.2831853f*rig.suspensionHz,corner=gross/rig.wheelCount;
    for(int i=0;i<rig.wheelCount;++i){
        springs.begin[i]=corner*omega*omega;
        dampers.begin[i]=2.f*corner*rig.dampingRatio*omega;
    }
    return true;
}
}
