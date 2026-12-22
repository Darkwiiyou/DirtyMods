#pragma once
#include "../shared/arrays.h"
#include "../sdk/dirtydiagnostics.h"
#include <cmath>
#include <algorithm>
namespace dirtywheels {
struct Span {uintptr_t begin,end,capacity;};
struct Pose {float axes[4][4];double pos[4];};
static_assert(sizeof(Pose)==96);
struct Layout {size_t contacts,bodies,bodyStride;bool counted=false;
    size_t springs=0x278,dampers=0x290,flags=0x418,contactStride=0x1a0,loads=0x128;};
constexpr Layout legacy{0xef8,0x1058,128};

// A wheel carries a physics ID. Only a unique match identifies a vehicle body.
template<class Read> int bodyIndex(uintptr_t at,size_t stride,uint32_t owner,Read read,uintptr_t& entry,bool counted=false){
    Span bodies{};
    if(owner==UINT32_MAX||!read(at,bodies)||!game::NormalizeArray(bodies,counted,stride)||!bodies.begin||bodies.end<bodies.begin||
       bodies.capacity<bodies.end||(bodies.end-bodies.begin)%stride||(bodies.end-bodies.begin)/stride>128)return -1;
    int index=-1;
    for(auto p=bodies.begin;p<bodies.end;p+=stride){
        uint32_t id=0;
        if(!read(p,id))return -1;
        if(id!=owner)continue;
        if(index!=-1)return -1;
        index=int((p-bodies.begin)/stride);
        entry=p;
    }
    return index;
}
inline bool validPose(const Pose& pose){
    for(int i=0;i<3;++i){
        if(!std::isfinite(pose.pos[i]))return false;
        for(int j=0;j<=i;++j){
            double dot=0;
            for(int k=0;k<3;++k)dot+=double(pose.axes[i][k])*pose.axes[j][k];
            if(!std::isfinite(dot)||std::abs(dot-(i==j?1.:0.))>.03)return false;
        }
    }
    return true;
}
template<class Read> bool sample(uintptr_t machine,int index,int tick,Read read,DirtyWheelMotion& out,Layout layout=legacy){
    if(index<0||index>=64)return false;
    size_t wheels=0;
    auto at=[&](size_t offset,size_t stride,uintptr_t& result){
        Span s{};
        if(!read(machine+offset,s)||!game::NormalizeArray(s,layout.counted,stride)||!s.begin||s.end<s.begin||s.capacity<s.end||(s.end-s.begin)%stride)return false;
        const size_t count=(s.end-s.begin)/stride;
        if(count>64||size_t(index)>=count||(wheels&&wheels!=count))return false;
        wheels=count;
        result=s.begin+stride*index;
        return true;
    };
    uintptr_t contact=0,poseAt=0,loadAt=0,springAt=0,damperAt=0,flagAt=0;
    if(!at(layout.contacts,layout.contactStride,contact)||!at(0xf8,sizeof(Pose),poseAt)||!at(layout.loads,4,loadAt)||
       !at(layout.springs,4,springAt)||!at(layout.dampers,4,damperAt)||!at(layout.flags,1,flagAt))return false;
    DirtyWheelMotion next{};next.size=sizeof(next);next.tick=tick;Pose wheel{},body{};uint8_t touching=0;
    if(!read(contact,next.bodyId)||!read(poseAt,wheel)||!read(loadAt,next.normalLoad)||!read(springAt,next.springNPerM)||
       !read(damperAt,next.damperNsPerM)||!read(flagAt,touching)||touching>1)return false;
    uintptr_t entry=0;
    next.body=bodyIndex(machine+layout.bodies,layout.bodyStride,next.bodyId,read,entry,layout.counted);
    if(next.body<0||!read(entry+0x20,body)||!validPose(wheel)||!validPose(body))return false;
    for(float v:{next.normalLoad,next.springNPerM,next.damperNsPerM})if(!std::isfinite(v)||v<0)return false;
    double s=0,c=0;
    for(int j=0;j<3;++j){s+=wheel.axes[1][j]*body.axes[2][j];c+=wheel.axes[1][j]*body.axes[1][j];
        next.hubHeight+=(wheel.pos[j]-body.pos[j])*body.axes[1][j];}
    if(!std::isfinite(next.hubHeight)||s*s+c*c<1.e-12)return false;
    next.rollRadians=std::atan2(s,c);next.touching=touching!=0;
    next.hub={wheel.pos[0],wheel.pos[1],wheel.pos[2]};next.forward={body.axes[2][0],body.axes[2][1],body.axes[2][2]};
    out=next;return true;
}
struct Rolling {
    bool have=false;DirtyWheelMotion prior{};
    // Kinematic slip estimate, not a direct engine tire-force channel.
    bool observe(const DirtyWheelMotion& now,double radius,double& ground,double& tread,double& ratio){
        if(!std::isfinite(radius)||radius<=0)return false;
        if(have&&now.tick==prior.tick)return false;
        bool valid=have&&now.tick==prior.tick+1&&now.bodyId==prior.bodyId&&now.touching&&prior.touching;
        if(valid){
            ground=60*((now.hub.x-prior.hub.x)*now.forward.x+(now.hub.y-prior.hub.y)*now.forward.y+(now.hub.z-prior.hub.z)*now.forward.z);
            const double delta=now.rollRadians-prior.rollRadians;
            tread=60*radius*std::atan2(std::sin(delta),std::cos(delta));
            ratio=(tread-ground)/std::max({.25,std::abs(ground),std::abs(tread)});
            valid=std::isfinite(ratio)&&std::abs(ground)<100&&std::abs(tread)<100;
        }
        prior=now;have=true;return valid;
    }
};
}
