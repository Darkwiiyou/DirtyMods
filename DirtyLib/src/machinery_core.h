#pragma once
#include "../sdk/dirtymachinery.h"
#include <cmath>
#include <cstring>
#include <initializer_list>
namespace dirtymachinery {
inline bool name(const char* s,size_t n=81){
    if(!s || !*s)return false;
    for(size_t i=0;i<n;++i){if(!s[i])return true;
        if(!((s[i]>='a'&&s[i]<='z')||(s[i]>='A'&&s[i]<='Z')||(s[i]>='0'&&s[i]<='9')||s[i]=='_'||s[i]=='-'||s[i]=='.'))return false;}
    return false;
}
inline bool valid(const DirtyMachinerySpec& s){
    if(s.size!=sizeof(s)||!name(s.vehicleClass)||!s.bodyCount||s.bodyCount>128||!s.wheelCount||s.wheelCount>64||
       s.axisCount>DMACH_MAX_AXES||s.carrierCount>DMACH_MAX_CARRIERS||
       !std::isfinite(s.suspensionHz)||s.suspensionHz<.1f||s.suspensionHz>10||
       !std::isfinite(s.dampingRatio)||s.dampingRatio<0||s.dampingRatio>2)return false;
    for(unsigned i=0;i<s.axisCount;++i){
        if(!name(s.axes[i]))return false;
        for(unsigned j=0;j<i;++j)if(!strcmp(s.axes[i],s.axes[j]))return false;
    }
    for(unsigned i=0;i<s.carrierCount;++i){const auto& c=s.carriers[i];
        if(c.body<0||unsigned(c.body)>=s.bodyCount||!name(c.name))return false;
        for(float v:{c.width,c.height,c.length,c.maxKg})if(!std::isfinite(v)||v<=0)return false;
        if(c.width>100||c.height>100||c.length>100||c.maxKg>1000000)return false;
        for(unsigned j=0;j<i;++j)if(c.body==s.carriers[j].body||!strcmp(c.name,s.carriers[j].name))return false;
    }
    return true;
}
inline bool valid(const DirtyMachinerySpec& s,const DirtyMachineryCommand& c){
    if(c.size!=sizeof(c)||c.applyPayload>1||(c.axisMask>>s.axisCount))return false;
    for(unsigned i=0;i<s.axisCount;++i)if((c.axisMask&(1u<<i))&&(!std::isfinite(c.axes[i])||std::abs(c.axes[i])>1))return false;
    if(c.applyPayload)for(unsigned i=0;i<s.carrierCount;++i)if(!std::isfinite(c.kg[i])||c.kg[i]<0||c.kg[i]>s.carriers[i].maxKg)return false;
    return true;
}
inline bool same(const DirtyMachinerySpec& a,const DirtyMachinerySpec& b){
    if(strcmp(a.vehicleClass,b.vehicleClass)||a.bodyCount!=b.bodyCount||a.wheelCount!=b.wheelCount||
       a.axisCount!=b.axisCount||a.carrierCount!=b.carrierCount||a.suspensionHz!=b.suspensionHz||a.dampingRatio!=b.dampingRatio)return false;
    for(unsigned i=0;i<a.axisCount;++i)if(strcmp(a.axes[i],b.axes[i]))return false;
    for(unsigned i=0;i<a.carrierCount;++i){const auto& x=a.carriers[i];const auto& y=b.carriers[i];
        if(x.body!=y.body||strcmp(x.name,y.name)||x.width!=y.width||x.height!=y.height||x.length!=y.length||x.maxKg!=y.maxKg)return false;}
    return true;
}
struct CabInput {char base[0x50];float levers[32];char tail[0x14];};
static_assert(sizeof(CabInput)==0xe4);
inline bool apply(CabInput& out,const DirtyMachinerySpec& spec,const DirtyMachineryCommand& cmd,const int* channels){
    if(!valid(spec,cmd))return false;
    for(unsigned i=0;i<spec.axisCount;++i)if(channels[i]<0||channels[i]>=32)return false;
    for(unsigned i=0;i<spec.axisCount;++i)if(cmd.axisMask&(1u<<i))out.levers[channels[i]]=cmd.axes[i];
    return true;
}
inline bool fresh(int now,int issued){return issued>=0&&now>=issued&&now-issued<=2;}
}
