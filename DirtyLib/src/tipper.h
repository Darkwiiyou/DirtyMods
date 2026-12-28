#pragma once
#include "../sdk/dirtytipper.h"
#include "machinery_core.h"
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstring>
#include <mutex>

namespace dirtytipper {
inline double dot(const float* a,const float* b) {
    return double(a[0])*b[0]+double(a[1])*b[1]+double(a[2])*b[2];
}
inline bool unit(const float* v) { return std::abs(dot(v,v)-1)<.001; }
inline bool valid(const DirtyTipperCradle& s) {
    using dirtymachinery::name;
    if(s.size!=sizeof(s) || !name(s.modId,33) || !name(s.vehicleClass,33) ||
       !name(s.cradle,33) || s.guardCount>DTIP_MAX_GUARDS ||
       (!s.lockControl[0] && !s.guardCount) || (s.lockControl[0] && !name(s.lockControl,33)) ||
       (s.tailgateControl[0] && (!name(s.tailgateControl,33) || !strcmp(s.tailgateControl,s.lockControl))) ||
       !(s.alignmentDegrees>=.05f && s.alignmentDegrees<=10))return false;
    for(int i=0;i<3;++i)
        if(!std::isfinite(s.seat[i]) || !(s.tolerance[i]>0 && s.tolerance[i]<=.25f))return false;
    for(unsigned i=0;i<s.guardCount;++i){
        const auto& g=s.guards[i];
        if(!name(g.body,33) || !strcmp(g.body,s.cradle) || g.axis>DTIP_UP ||
           !(g.radius>=0 && g.radius<=.25f) || (!g.radius && !g.maxDegrees) ||
           (g.maxDegrees && !(g.maxDegrees>=.05f && g.maxDegrees<=90)) ||
           (dot(g.target,g.target)!=0 && !unit(g.target)) ||
           !std::isfinite(dot(g.origin,g.origin)))return false;
        for(unsigned j=0;j<i;++j)if(!strcmp(s.guards[j].body,g.body))return false;
    }
    return true;
}
inline bool same(const DirtyTipperCradle& a,const DirtyTipperCradle& b) {
    auto equal=[](const float* u,const float* v){return std::equal(u,u+3,v);};
    if(strcmp(a.modId,b.modId) || strcmp(a.vehicleClass,b.vehicleClass) ||
       strcmp(a.cradle,b.cradle) || strcmp(a.lockControl,b.lockControl) ||
       strcmp(a.tailgateControl,b.tailgateControl) ||
       !equal(a.seat,b.seat) || !equal(a.tolerance,b.tolerance) ||
       a.alignmentDegrees!=b.alignmentDegrees || a.guardCount!=b.guardCount)return false;
    for(unsigned i=0;i<a.guardCount;++i){
        const auto& x=a.guards[i];const auto& y=b.guards[i];
        if(strcmp(x.body,y.body) || x.maxDegrees!=y.maxDegrees || x.radius!=y.radius ||
           x.axis!=y.axis || !equal(x.target,y.target) || !equal(x.origin,y.origin))return false;
    }
    return true;
}

// The startup worker publishes immutable rows. Physics only reads the published prefix.
struct Registry {
    struct Row {char owner[81];DirtyTipperCradle spec;};
    Row rows[64]{};
    std::mutex mutex;
    std::atomic<unsigned> count{0};
    std::atomic<int> provider{0};

    int add(const char* owner,const DirtyTipperCradle& s,bool (*install)()) {
        std::lock_guard guard(mutex);
        const auto n=count.load();
        for(unsigned i=0;i<n;++i){
            const auto& row=rows[i];
            if(!strcmp(row.spec.vehicleClass,s.vehicleClass))
                return !strcmp(row.owner,owner) && same(row.spec,s) ? 1 : -2;
        }
        if(n==std::size(rows))return 0;
        if(!provider)provider=install()?1:-1;
        if(provider<0)return -2;
        strcpy_s(rows[n].owner,owner);
        rows[n].spec=s;
        count=n+1;
        return 1;
    }
};

struct alignas(32) Pose {
    float axis[3][4], pad[4];
    double p[4];
};
static_assert(sizeof(Pose)==96 && offsetof(Pose,p)==64);
inline bool rigid(const Pose& pose) {
    for(int i=0;i<3;++i)
        if(!unit(pose.axis[i]) || !std::isfinite(pose.p[i]) ||
           std::abs(dot(pose.axis[i],pose.axis[(i+1)%3]))>.001)return false;
    const auto& x=pose.axis[0];const auto& y=pose.axis[1];
    const float z[]={x[1]*y[2]-x[2]*y[1], x[2]*y[0]-x[0]*y[2], x[0]*y[1]-x[1]*y[0]};
    return dot(z,pose.axis[2])>.998;
}
inline Pose relative(const Pose& a,const Pose& b) {
    Pose out{};
    for(int i=0;i<3;++i)for(int k=0;k<3;++k){
        out.p[i]+=a.axis[i][k]*(b.p[k]-a.p[k]);
        for(int j=0;j<3;++j)out.axis[j][i]+=a.axis[i][k]*b.axis[j][k];
    }
    return out;
}
inline Pose compose(const Pose& a,const Pose& b) {
    Pose out{};
    for(int i=0;i<3;++i){
        out.p[i]=a.p[i];
        for(int k=0;k<3;++k){
            out.p[i]+=a.axis[k][i]*b.p[k];
            for(int j=0;j<3;++j)out.axis[j][i]+=a.axis[k][i]*b.axis[j][k];
        }
    }
    out.p[3]=out.p[2];
    return out;
}
inline bool aligned(const float* a,const float* b,float degrees) {
    constexpr double radians=0.017453292519943295;
    return dot(a,b)>=std::cos(degrees*radians)*std::sqrt(dot(a,a)*dot(b,b));
}
inline constexpr float axes[3][3]={{1,0,0},{0,1,0},{0,0,1}};
inline bool home(const DirtyTipperGuard& g,const Pose& local) {
    if(g.maxDegrees){
        const auto axis=g.axis==DTIP_LEFT ? 0 : g.axis==DTIP_UP ? 1 : 2;
        const auto target=dot(g.target,g.target)==0 ? axes[axis] : g.target;
        if(!aligned(local.axis[axis],target,g.maxDegrees))return false;
    }
    if(!g.radius)return true;
    double distance2=0;
    for(int i=0;i<3;++i){
        const double d=local.p[i]-g.origin[i];
        distance2+=d*d;
    }
    return distance2<=double(g.radius)*g.radius;
}
inline bool seated(const DirtyTipperCradle& s,const Pose& local) {
    for(int i=0;i<3;++i)
        if(!(std::abs(local.p[i]-s.seat[i])<=s.tolerance[i]) ||
           !aligned(local.axis[i],axes[i],s.alignmentDegrees))return false;
    return true;
}
}
