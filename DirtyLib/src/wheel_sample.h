#pragma once
#include "../sdk/dirtydiagnostics.h"
#include <cmath>
#include <algorithm>
namespace dirtywheels {
struct Span {uintptr_t begin,end,capacity;};
struct Pose {float axes[4][4];double pos[4];};
static_assert(sizeof(Pose)==96);
template<class Read> bool sample(uintptr_t machine,int index,int tick,Read read,DirtyWheelMotion& out){
    if(index<0||index>=64)return false;
    auto at=[&](size_t offset,size_t stride,int i,uintptr_t& result){Span s{};
        if(!read(machine+offset,s)||!s.begin||s.end<s.begin||(s.end-s.begin)%stride||(s.end-s.begin)/stride>128||
           size_t(i)>=(s.end-s.begin)/stride)return false;result=s.begin+stride*i;return true;};
    uintptr_t contact=0,poseAt=0,loadAt=0,springAt=0,damperAt=0,flagAt=0;
    if(!at(0xef8,0x1a0,index,contact)||!at(0xf8,96,index,poseAt)||!at(0x128,4,index,loadAt)||
       !at(0x278,4,index,springAt)||!at(0x290,4,index,damperAt)||!at(0x418,1,index,flagAt))return false;
    DirtyWheelMotion next{};next.size=sizeof(next);next.tick=tick;Pose wheel{},body{};uint8_t touching=0;
    if(!read(contact,next.bodyId)||!read(poseAt,wheel)||!read(loadAt,next.normalLoad)||!read(springAt,next.springNPerM)||
       !read(damperAt,next.damperNsPerM)||!read(flagAt,touching))return false;
    Span bodies{};if(!read(machine+0x1058,bodies)||!bodies.begin||bodies.end<bodies.begin||
        (bodies.end-bodies.begin)%128||(bodies.end-bodies.begin)/128>128)return false;
    next.body=-1;
    for(auto p=bodies.begin;p<bodies.end;p+=128){uint32_t id=0;
        if(!read(p,id))return false;
        if(id==next.bodyId){next.body=int((p-bodies.begin)/128);if(!read(p+32,body))return false;break;}}
    if(next.body<0)return false;
    for(const auto* p:{&wheel,&body}){
        for(int i=0;i<3;++i){if(!std::isfinite(p->pos[i]))return false;double len=0;
            for(int j=0;j<3;++j){if(!std::isfinite(p->axes[i][j]))return false;len+=p->axes[i][j]*p->axes[i][j];}
            if(std::abs(len-1)>.03)return false;}}
    for(float v:{next.normalLoad,next.springNPerM,next.damperNsPerM})if(!std::isfinite(v)||v<0)return false;
    double s=0,c=0;
    for(int j=0;j<3;++j){s+=wheel.axes[1][j]*body.axes[2][j];c+=wheel.axes[1][j]*body.axes[1][j];
        next.hubHeight+=(wheel.pos[j]-body.pos[j])*body.axes[1][j];}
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
