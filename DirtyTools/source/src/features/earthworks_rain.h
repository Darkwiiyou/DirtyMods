#pragma once
#include "../game.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace earth {
// Loose volume of one grain in the supported staging simulation (cubic metres).
inline constexpr double grainVolume=0.0012500000884756446;
inline constexpr int maxRainGrainsPerFrame=32768;
struct alignas(16) Outlet {
    float position[4]{}, velocity[4]{}, lateral[4]{};
    float width=0, surfaceHint=0;
};
static_assert(sizeof(Outlet)==64);

struct RainStroke {
    uint64_t emitted=0;
    double fraction=0;
    // Bound per-frame work, discard excess whole grains after a long frame,
    // and never accumulate time spent pointing off the map or in menus.
    int due(double dt, double rate, double tonnes, double density) {
        const double perGrain=grainVolume*density/1000.0;
        if (!(std::isfinite(dt) && dt>=0 && std::isfinite(rate) && rate>0 && std::isfinite(tonnes) &&
              (tonnes==-1 || tonnes>0) && std::isfinite(perGrain) && perGrain>0)) return 0;
        const double accumulated=fraction+std::min(dt,0.1)*rate/perGrain;
        const double whole=std::floor(accumulated);
        fraction=std::isfinite(accumulated) ? accumulated-whole : 0;
        const double remaining=tonnes==-1 ? maxRainGrainsPerFrame : std::floor(tonnes/perGrain+1e-10)-double(emitted);
        return int(std::clamp(std::min(remaining,whole),0.0,double(maxRainGrainsPerFrame)));
    }
};

struct View {
    game::Vec3 eye, right, up, forward;
    double width, height, focal;
    static View camera(game::Vec3 eye,float yaw,float pitch,float fov,double w,double h) {
        const double s=std::sin(yaw),c=std::cos(yaw),p=std::sin(pitch),q=std::cos(pitch);
        return {eye,{c,0,s},{-s*p,q,c*p},{s*q,p,-c*q},w,h,h*0.5/std::tan(fov*0.008726646259971648)};
    }
    game::Vec3 ray(double x,double y) const {
        const double u=(x-width*0.5)/focal,v=(height*0.5-y)/focal;
        double n=std::sqrt(1+u*u+v*v);
        return {(forward.x+u*right.x+v*up.x)/n,(forward.y+u*right.y+v*up.y)/n,(forward.z+u*right.z+v*up.z)/n};
    }
    bool project(game::Vec3 p,float& x,float& y) const {
        game::Vec3 d{p.x-eye.x,p.y-eye.y,p.z-eye.z};
        auto dot=[&](game::Vec3 axis){return d.x*axis.x+d.y*axis.y+d.z*axis.z;};
        double depth=dot(forward);
        if (!(depth>0.1)) return false;
        x=float(width*0.5+dot(right)*focal/depth);
        y=float(height*0.5-dot(up)*focal/depth);
        return std::isfinite(x)&&std::isfinite(y);
    }
};
bool DrawBrushCanvas();
bool BrushCanvasActive();
bool BackFromCanvas();
void DrawToolControls();
}
