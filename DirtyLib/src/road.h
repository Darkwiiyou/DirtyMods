#pragma once
#include "../sdk/dirtyroad.h"
#include "machinery_core.h"
#include <array>
#include <atomic>
#include <mutex>

namespace dirtyroad {
using dirtymachinery::name;
inline bool valid(const DirtyRoadTarget& t){
    return t.bodyCount>1&&t.bodyCount<=128&&name(t.vehicleClass)&&name(t.modId)&&name(t.rootName);
}
inline bool same(const DirtyRoadTarget& a,const DirtyRoadTarget& b){
    return a.bodyCount==b.bodyCount&&!strcmp(a.vehicleClass,b.vehicleClass)&&
        !strcmp(a.modId,b.modId)&&!strcmp(a.rootName,b.rootName);
}
inline bool same(const DirtyRoadBody& a,const DirtyRoadBody& b){
    return a.index==b.index&&!strcmp(a.name,b.name);
}
inline bool part(const DirtyRoadTarget& t,const DirtyRoadBody& b){
    return b.index&&b.index<t.bodyCount&&name(b.name)&&strcmp(b.name,t.rootName);
}
inline bool distinct(const DirtyRoadBody& a,const DirtyRoadBody& b){
    return a.index!=b.index&&strcmp(a.name,b.name);
}
inline bool valid(const DirtyRoadSpec& s){
    if(s.size!=sizeof(s)||!valid(s.target)||(s.axleCount!=4&&s.axleCount!=5)||
       !(s.halfTrack>0&&s.halfTrack<=10)||!(s.steeringDegrees>0&&s.steeringDegrees<90))return false;
    bool steering=false;
    for(int i=0;i<8;i++){
        const auto& p=s.pivots[i];
        if(!p.index&&!p.name[0])continue;
        if(!part(s.target,p))return false;
        for(int j=0;j<i;j++)if(!distinct(s.pivots[j],p))return false;
        steering=true;
    }
    for(unsigned i=0;i<s.axleCount;i++){
        if(!(std::abs(s.axleZ[i])<=100))return false;
        for(unsigned j=0;j<i;j++)if(std::abs(s.axleZ[i]-s.axleZ[j])<.001f)return false;
    }
    if(s.axleCount==4)return steering;
    for(int i=0;i<10;i++){
        if(s.nodes[i]<0)return false;
        for(int j=0;j<i;j++)if(s.nodes[i]==s.nodes[j])return false;
    }
    return true;
}
inline bool same(const DirtyRoadSpec& a,const DirtyRoadSpec& b){
    if(!same(a.target,b.target)||a.axleCount!=b.axleCount||a.halfTrack!=b.halfTrack||
       a.steeringDegrees!=b.steeringDegrees)return false;
    for(int i=0;i<8;i++)if(!same(a.pivots[i],b.pivots[i]))return false;
    for(unsigned i=0;i<a.axleCount;i++)if(a.axleZ[i]!=b.axleZ[i])return false;
    if(a.axleCount==5)for(int i=0;i<10;i++)if(a.nodes[i]!=b.nodes[i])return false;
    return true;
}
inline bool valid(const DirtyTipperSpec& s){
    if(s.size!=sizeof(s)||!valid(s.target)||!part(s.target,s.cradle)||!part(s.target,s.arm)||
       !part(s.target,s.jib)||!distinct(s.cradle,s.arm)||!distinct(s.cradle,s.jib)||!distinct(s.arm,s.jib)||
       !(s.foldedDegrees>=.05f&&s.foldedDegrees<=5&&s.alignmentDegrees>=.05f&&s.alignmentDegrees<=10))return false;
    for(int i=0;i<3;i++)if(!(std::abs(s.seat[i])<=100&&s.tolerance[i]>0&&s.tolerance[i]<=.25f))return false;
    return true;
}
inline bool same(const DirtyTipperSpec& a,const DirtyTipperSpec& b){
    for(int i=0;i<3;i++)if(a.seat[i]!=b.seat[i]||a.tolerance[i]!=b.tolerance[i])return false;
    return same(a.target,b.target)&&same(a.cradle,b.cradle)&&same(a.arm,b.arm)&&same(a.jib,b.jib)&&
           a.foldedDegrees==b.foldedDegrees&&a.alignmentDegrees==b.alignmentDegrees;
}
// Publish immutable rows after installation. The physics callbacks never wait on registration.
template<class T> struct Registry {
    struct Row {char owner[81];T spec;};
    std::array<Row,64> rows{};
    std::mutex mutex;
    std::atomic<unsigned> count{0};
    std::atomic<int> provider{0};
    int add(const char* owner,const T* s,bool (*install)()){
        if(!name(owner)||!s||!valid(*s))return -1;
        std::lock_guard guard(mutex);
        unsigned n=count.load();
        for(unsigned i=0;i<n;i++)if(!strcmp(rows[i].spec.target.vehicleClass,s->target.vehicleClass))
            return !strcmp(owner,rows[i].owner)&&same(rows[i].spec,*s)?1:-2;
        if(n==rows.size())return 0;
        if(!provider)provider=install()?1:-1;
        if(provider<0)return -2;
        strcpy_s(rows[n].owner,owner);
        rows[n].spec=*s;
        count=n+1;
        return 1;
    }
};
inline Registry<DirtyRoadSpec> wheels;
inline Registry<DirtyTipperSpec> cradles;
constexpr float radians=.01745329252f;
}
