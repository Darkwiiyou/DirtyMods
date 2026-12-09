#pragma once
#include "../game.h"
#include <algorithm>
#include <cmath>
#include <DirectXMath.h>

namespace rocks {
using game::Vec3;
struct Face { float x,y,z,d; };
struct alignas(32) Pose {
    float axis[3][4], padding[4];
    double origin[4];
    Vec3 center() const { return {origin[0],origin[1],origin[2]}; }
    Vec3 localVector(Vec3 v) const {
        auto component=[&](int i){return axis[i][0]*v.x+axis[i][1]*v.y+axis[i][2]*v.z;};
        return {component(0),component(1),component(2)};
    }
    Vec3 worldVector(double x,double y,double z) const {
        auto component=[&](int i){return axis[0][i]*x+axis[1][i]*y+axis[2][i]*z;};
        return {component(0),component(1),component(2)};
    }
};
static_assert(sizeof(Pose)==0x60 && offsetof(Pose,origin)==0x40);
inline Vec3 subtract(Vec3 a,Vec3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline double dot(Vec3 a,Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline bool finite(Vec3 a) { return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z); }

// The game's transform contains three world-space basis vectors. DirectXMath
// takes those same vectors as rows for its row-vector rotation convention.
inline bool validPose(const Pose& m) {
    if (!finite(m.center())) return false;
    const auto& a=m.axis;
    auto row=[&](int i)->Vec3 { return {a[i][0],a[i][1],a[i][2]}; };
    for (int i=0;i<3;++i) {
        if (!(std::abs(dot(row(i),row(i))-1)<0.002)) return false;
        if (!(std::abs(dot(row(i),row((i+1)%3)))<0.002)) return false;
    }
    Vec3 cross{a[0][1]*a[1][2]-a[0][2]*a[1][1],a[0][2]*a[1][0]-a[0][0]*a[1][2],
               a[0][0]*a[1][1]-a[0][1]*a[1][0]};
    return dot(cross,row(2))>0.998;
}
inline DirectX::XMFLOAT4 orientation(const Pose& m) {
    using namespace DirectX;
    const auto& a=m.axis;
    auto matrix=XMMatrixSet(a[0][0],a[0][1],a[0][2],0, a[1][0],a[1][1],a[1][2],0,
                            a[2][0],a[2][1],a[2][2],0, 0,0,0,1);
    XMFLOAT4 q;
    XMStoreFloat4(&q,XMQuaternionNormalize(XMQuaternionRotationMatrix(matrix)));
    return q;
}

// Clip a ray against the same local half-spaces the crusher uses for point containment.
inline bool hullHit(const Face* planes,int count,Vec3 start,Vec3 direction,double& nearest) {
    if (count<4 || count>64) return false;
    double enter=0, leave=nearest;
    for (int i=0;i<count;++i) {
        const auto& f=planes[i];
        Vec3 normal{f.x,f.y,f.z};
        double distance=f.d-dot(normal,start), slope=dot(normal,direction);
        if (!std::isfinite(distance)||!std::isfinite(slope)) return false;
        if (std::abs(slope)<1e-12) { if (distance<0) return false; continue; }
        double t=distance/slope;
        if (slope<0) enter=std::max(enter,t); else leave=std::min(leave,t);
        if (enter>leave) return false;
    }
    if (enter>=nearest) return false;
    nearest=enter;
    return true;
}
inline bool nearRay(Vec3 centerFromEye,Vec3 unit,double end,double radius) {
    double t=std::clamp(dot(centerFromEye,unit),0.,end);
    Vec3 offset=subtract(centerFromEye,{t*unit.x,t*unit.y,t*unit.z});
    return dot(offset,offset)<=radius*radius;
}
}
