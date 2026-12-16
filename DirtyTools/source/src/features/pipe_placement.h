#pragma once
#include "rock_geometry.h"
#include "body_attachments.h"

namespace placement {
struct PipeSize {
    float length, bore;
    double radius() const { return bore*(0.232/0.4); }
    bool valid() const { return length>0.2f && length<100 && bore>0.05f && bore<20; }
};
inline constexpr PipeSize stockPipe[]={{10.67f,1.6f},{7.11f,1.067f}};
inline rocks::Pose upright(game::Vec3 center,float yaw) {
    const float c=std::cos(yaw),s=std::sin(yaw);
    return {{{c,0,-s,0},{0,1,0,0},{s,0,c,0}}, {}, {center.x,center.y,center.z,0}};
}
// The pipe body's end eyes are at local Z = +/-length/2 on build 27236198.
inline game::Vec3 pipePoint(const rocks::Pose& pose,double along,double up=0,double across=0) {
    auto d=pose.worldVector(across,up,along), c=pose.center();
    return {c.x+d.x,c.y+d.y,c.z+d.z};
}
inline float pipeHeading(const rocks::Pose& pose) {
    return std::atan2(pose.axis[2][0],pose.axis[2][2]);
}
struct PipeTarget { game::Vec3 anchor{}; rocks::Pose pose{}; };
inline bool fitPipe(PipeSize size,game::Vec3 target,float yaw,PipeTarget& to) {
    double x0,z0,x1,z1;
    if (!size.valid() || !rocks::finite(target) || !std::isfinite(yaw) || !game::MapRect(x0,z0,x1,z1)) return false;
    auto m=upright(target,yaw);
    const double r=size.radius();
    double base=-1e30;
    // Sample along and across the barrel. Its setter takes a point below the
    // center, then raises the physics body by outer radius plus one centimetre.
    for (int i=0;i<=12;++i) for (int j=-2;j<=2;++j) {
        const double side=j*0.5*r;
        auto sample=pipePoint(m,(i/12.0-0.5)*size.length,0,side);
        double x=sample.x,z=sample.z;
        float ground;
        if (!(x>=x0 && x<x1 && z>=z0 && z<z1) || !game::GroundHeight(x,z,ground) || !std::isfinite(ground)) return false;
        base=std::max(base,ground+std::sqrt(std::max(0.,r*r-side*side))-r);
    }
    to.anchor={target.x,base,target.z};
    m.origin[1]=base+r+0.01;
    to.pose=m;
    return true;
}
struct Pipe {
    size_t slot{};
    uintptr_t machine{};
    int body=-1;
    PipeSize size{};
    rocks::Pose pose{};
};
inline bool readPipe(size_t slot,uintptr_t placeMethod,Pipe& pipe) {
    // The pipe setter reads these fields on 27236198. Other machine classes
    // have a different layout, so verify the virtual method before any reads.
    const auto& b=game::B();
    auto machine=game::Machine(slot);
    uintptr_t vt=0,method=0;
    Pipe p{}; p.slot=slot; p.machine=machine;
    if (!placeMethod || !machine || !game::ReadAt(machine,vt) || !vt ||
        !game::ReadAt(vt+b.creative_pipe_slot*sizeof(uintptr_t),method) || method!=placeMethod ||
        !game::ReadAt(machine+b.creative_pipe_dimensions,p.size) || !p.size.valid() ||
        !game::ReadAt(machine+b.creative_pipe_body,p.body) || p.body==-1 ||
        !game::ReadAt(machine+b.creative_pipe_pose,p.pose) || !rocks::validPose(p.pose)) return false;
    pipe=p; return true;
}
// Intersect the cylindrical barrel in its local frame, clipping at both ends.
inline bool hitPipe(const Pipe& pipe,game::Vec3 eye,game::Vec3 ray,double& nearest) {
    auto o=pipe.pose.localVector(rocks::subtract(eye,pipe.pose.center()));
    auto d=pipe.pose.localVector(ray);
    double enter=0,exit=nearest;
    double half=pipe.size.length*0.5,r=pipe.size.radius();
    if (std::abs(d.z)<1e-9) { if (std::abs(o.z)>half) return false; }
    else {
        double a=(-half-o.z)/d.z,b=(half-o.z)/d.z;
        enter=std::max(enter,std::min(a,b)); exit=std::min(exit,std::max(a,b));
    }
    double a=d.x*d.x+d.y*d.y,b=o.x*d.x+o.y*d.y,c=o.x*o.x+o.y*o.y-r*r;
    if (a<1e-12) { if (c>0) return false; }
    else {
        double disc=b*b-a*c;
        if (disc<0) return false;
        double root=std::sqrt(disc);
        enter=std::max(enter,(-b-root)/a); exit=std::min(exit,(-b+root)/a);
    }
    if (enter>exit || enter>=nearest) return false;
    nearest=enter; return true;
}
inline const char* movePipe(const Pipe& selected,const PipeTarget& target,float yaw) {
    const auto& b=game::B();
    Pipe live{};
    if (!readPipe(selected.slot,game::Fn(b.creative_pipe_setter),live) ||
        live.machine!=selected.machine || live.body!=selected.body || game::Owner(live.slot)>0)
        return "The selected pipe is no longer available.";
    auto held=bodyAttachmentCheck();
    if (!held || held(game::Session(),live.body)) return "Release the pipe before moving it.";
    if (!game::Place(live.slot,target.anchor,yaw)) return "The game refused to move the pipe.";
    return "Moved the selected pipe.";
}
}
