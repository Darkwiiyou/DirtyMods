#include "earthworks_grade.h"
#include "../game.h"
#include <windows.h>
#include <cmath>
#include <cfloat>

namespace earth::grades {
namespace {
bool points(int area,uintptr_t (&span)[2]) {
    const auto& build=game::B();
    if (area<0 || area>=8 || !game::Session() || !game::OnMainThread() ||
        !build.grade_sticks || !game::Fn(build.grade_surface) ||
        !game::ReadArray(build.grade_sticks+area*32,span,24)) return false;
    return span[0] && span[1]>=span[0] && (span[1]-span[0])%24==0 && (span[1]-span[0])/24<=4096;
}
using Surface=bool(*)(uintptr_t,int,float,float,float*,float*,float*);
bool sample(Surface fn,uintptr_t site,int area,float x,float z,float& y) {
    __try { return fn(site,area,x,z,&y,nullptr,nullptr); }
    __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}
unsigned available() {
    unsigned mask=0;
    for (int area=0;area<8;++area) {
        uintptr_t span[2]{};
        if (points(area,span) && span[1]>span[0]) mask|=1u<<area;
    }
    return mask;
}
int closest(double x,double z) {
    if (!std::isfinite(x) || !std::isfinite(z)) return -1;
    double nearest=DBL_MAX;
    int result=-1;
    for (int area=0;area<8;++area) {
        uintptr_t span[2]{};
        if (!points(area,span)) continue;
        for (auto at=span[0];at<span[1];at+=24) {
            float p[2]{};
            if (!game::ReadAt(at,p) || !std::isfinite(p[0]) || !std::isfinite(p[1])) continue;
            const double distance=(x-p[0])*(x-p[0])+(z-p[1])*(z-p[1]);
            if (distance<nearest) { nearest=distance; result=area; }
        }
    }
    return result;
}
bool height(int area,double x,double z,double& y) {
    uintptr_t span[2]{};
    if (!std::isfinite(x) || !std::isfinite(z) || std::abs(x)>FLT_MAX || std::abs(z)>FLT_MAX ||
        !points(area,span) || span[0]==span[1]) return false;
    const auto fn=reinterpret_cast<Surface>(game::Fn(game::B().grade_surface));
    float value=0;
    if (!fn || !sample(fn,game::Session(),area,float(x),float(z),value) || !std::isfinite(value)) return false;
    y=value;
    return true;
}
}
