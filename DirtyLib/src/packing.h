#pragma once
#include "../sdk/dirtypacking.h"
#include "machinery_core.h"
#include "terrain_batch.h"

namespace dirtypacking {
constexpr unsigned maxCells=128;
inline bool valid(const DirtyPackingCommand& c){
    if(c.size!=sizeof(c)||c.body<0||c.body>=128||!dirtymachinery::name(c.bodyName)||
       !c.boxCount||c.boxCount>DPACK_MAX_BOXES||!(c.radius>0&&c.radius<=5)||
       !(c.packSeconds>0&&c.packSeconds<=60)||!(c.levelSeconds>=0&&c.levelSeconds<=60)||
       unsigned(c.vibrating)>1||unsigned(c.smoothAsphalt)>1)return false;
    for(unsigned i=0;i<c.boxCount;++i){
        auto b=c.boxes[i];
        if(!(b.halfWidth>0&&b.halfWidth<=10&&b.halfHeight>0&&b.halfHeight<=c.radius+.001f&&
             b.halfDepth>0&&b.halfDepth<=c.radius+.001f&&b.halfWidth==c.boxes[0].halfWidth))return false;
    }
    return true;
}
inline bool workingBox(const DirtyPackingCommand& c,const DirtyDrumBox& b){
    for(unsigned i=0;i<c.boxCount;++i){
        auto a=c.boxes[i];
        if(std::abs(a.halfWidth-b.halfWidth)<.0005f&&std::abs(a.halfHeight-b.halfHeight)<.0005f&&
           std::abs(a.halfDepth-b.halfDepth)<.0005f)return true;
    }
    return false;
}
struct Contact {
    uint32_t cell;
    bool blocked=false,loaded=false;
};
struct Contacts {
    Contact data[maxCells]{};
    unsigned count=0;
    Contact* find(uint32_t cell){
        for(unsigned i=0;i<count;++i)if(data[i].cell==cell)return &data[i];
        return nullptr;
    }
    bool add(uint32_t cell){
        if(find(cell))return true;
        if(count==maxCells)return false;
        data[count++]={cell};return true;
    }
};
inline void classify(DirtyPackingStatus& s,bool hard,float wetPack){
    if(hard){s.state=DPACK_HARD_SURFACE;return;}
    s.percent=int(std::round(100.f*std::clamp(s.packing/s.vibratedMax,0.f,1.f)));
    if(s.packing>=s.vibratedMax-.03f)s.state=DPACK_DONE;
    else if(!s.vibrating&&s.vibratedMax>s.normalMax&&s.packing>=s.normalMax-.03f)s.state=DPACK_NEEDS_VIBRATION;
    else if(1-(1-wetPack)*std::clamp(s.wetness,0.f,1.f)<.5f)s.state=DPACK_TOO_WET;
    else s.state=DPACK_PACKING;
}
struct Surface {
    DirtyTerrainSample sample;
    uint32_t x,z;
    double height,delta;
    int material;
};
// Measure against the drum axis. Keep the existing cross slope on a tilted pass.
inline bool surface(Surface& p,const DirtyVehiclePose& pose,const DirtyPackingCommand& c,
                    double x,double z){
    auto axis=pose.right;
    double dx=x-pose.origin.x,dz=z-pose.origin.z,dy=p.sample.elevation-pose.origin.y;
    double along=dx*axis.x+dy*axis.y+dz*axis.z;
    double horizontal=std::hypot(axis.x,axis.z);
    if(!(horizontal>.5&&std::abs(along)<=c.boxes[0].halfWidth))return false;
    double across=(dx*axis.z-dz*axis.x)/horizontal;
    double down=(along*axis.y-dy)/horizontal;
    if(!(down>0&&std::abs(across)<=c.radius&&std::abs(std::hypot(down,across)-c.radius)<=.20))return false;
    p.height=dy-(dx*axis.x+dz*axis.z)*axis.y/(horizontal*horizontal);
    return std::isfinite(p.height);
}
// Exchange only between neighboring exposed cells. Use an exact multiple of
// both depth increments so float storage cannot create or lose asphalt.
inline void exchangeDepth(Surface& a,Surface& b,double gain){
    if(a.material!=b.material||std::abs(int(a.x)-int(b.x))+std::abs(int(a.z)-int(b.z))!=1)return;
    const double gap=a.height+a.delta-b.height-b.delta;
    auto& high=gap>0?a:b;
    auto& low=gap>0?b:a;
    const double from=high.sample.depth[high.sample.top]+high.delta;
    const double to=low.sample.depth[low.sample.top]+low.delta;
    const double unit=std::ldexp(1.,std::ilogb(std::max(from,to)+.01)-23);
    const double limit=std::min({std::abs(gap)*.5*gain,from-unit,.01+high.delta,.01-low.delta});
    if(!(limit>=unit))return;
    const double amount=std::floor(limit/unit)*unit;
    high.delta-=amount;low.delta+=amount;
}
template<class Grid>
int level(Grid& grid,Surface* points,unsigned count,float seconds,double& moved){
    const double gain=-std::expm1(-1./(60.*seconds));
    for(unsigned i=0;i<count;++i)
        for(unsigned j=i+1;j<count;++j)exchangeDepth(points[i],points[j],gain);
    DirtyTerrainEdit edits[maxCells]{};
    unsigned n=0;
    for(unsigned i=0;i<count;++i){
        auto& p=points[i];
        if(p.delta!=0)edits[n++]={p.x,p.z,p.material,-1,p.delta,p.sample.revision};
    }
    if(!n)return 0;
    dirtyterrain::Plan plan{};
    int result=dirtyterrain::prepare(grid,edits,n,plan);
    if(result!=DTERR_OK)return result;
    double total=0;
    for(unsigned i=0;i<n;++i){
        const auto& step=plan.steps[i];
        int top=earth::top(step.before);
        if(top<0||earth::top(step.after)!=top||double(step.after.depth[top])-step.before.depth[top]!=edits[i].depth_delta)
            return DTERR_LAYER;
        if(step.volume>0)total+=step.volume;
    }
    result=dirtyterrain::execute(grid,plan,false);
    if(result==DTERR_OK)moved=total;
    return result;
}
}
