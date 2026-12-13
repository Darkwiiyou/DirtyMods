#pragma once
#include "earthworks_math.h"
#include <array>
#include <cfloat>
#include <cstring>

namespace earth::shape {
using Densities=std::array<double,32>;

inline double height(const Cell& cell) {
    float base;
    std::memcpy(&base,cell.geometry,sizeof base);
    double result=base;
    for (float depth:cell.depth) result+=depth;
    return result;
}

// Cut any known exposed layer. Fill with the chosen material. Never cut bedrock.
inline double level(const Cell& before,Cell& after,double target,int material,
                    double budget,double area,const Densities& densities) {
    after=before;
    if (top(before)<-1 || !std::isfinite(target) || !std::isfinite(height(before)) ||
        !(budget>0 && area>0) || material<0 || material>=32 || densities[material]<=0) return 0;
    double distance=std::clamp(target-height(before),-256.0,256.0), used=0;
    if (distance>1e-6) {
        const int layer=slot(before,material,false);
        if (layer<0) return 0;
        const double cost=mass(area,densities[material]);
        const double goal=before.depth[layer]+std::min(distance,budget/cost);
        float depth=float(goal);
        if (depth>goal) depth=std::nextafter(depth,before.depth[layer]);
        if (!std::isfinite(depth) || depth<=before.depth[layer]) return 0;
        after.depth[layer]=depth;
        if (!before.depth[layer]) after.material[layer]=static_cast<unsigned char>(material);
        return (double(depth)-before.depth[layer])*cost;
    }
    distance=-distance;
    for (int j=top(before);j>=0 && distance>1e-6 && used<budget;--j) {
        const double density=densities[before.material[j]&31];
        if (!(density>0)) break;
        const double cost=mass(area,density);
        const double goal=std::max(0.0,before.depth[j]-std::min(distance,(budget-used)/cost));
        float depth=float(goal);
        if (depth<goal) depth=std::nextafter(depth,before.depth[j]);
        const double removed=double(before.depth[j])-depth;
        after.depth[j]=depth;
        if (!depth) after.material[j]=0;
        used+=removed*cost;
        distance-=removed;
        if (depth>0) break;
    }
    return used;
}

// Use one depth step that both floats can hold, so a move keeps exact volume.
inline double move(const Cell& source,const Cell& target,Cell& from,Cell& to,
                   int material,bool all,double budget,double area,const Densities& densities) {
    from=source; to=target;
    const int a=top(source);
    if (a<0 || !(budget>0 && area>0)) return 0;
    const int id=source.material[a]&31, b=slot(target,id,false);
    if ((!all && id!=material) || b<0 || densities[id]<=0 ||
        !std::isfinite(height(source)) || !std::isfinite(height(target))) return 0;
    const float oldFrom=source.depth[a], oldTo=target.depth[b];
    const double unit=std::max(double(std::nextafter(oldFrom,FLT_MAX))-oldFrom,
                               double(std::nextafter(oldTo,FLT_MAX))-oldTo);
    if (!(unit>0)) return 0;
    const double cost=mass(area,densities[id]);
    const double depth=std::floor(std::min({double(oldFrom),budget/cost,256.0})/unit)*unit;
    if (!(depth>0)) return 0;
    from.depth[a]=float(oldFrom-depth);
    to.depth[b]=float(oldTo+depth);
    const double removed=double(oldFrom)-from.depth[a], added=double(to.depth[b])-oldTo;
    if (removed!=added || removed<=0 || removed*cost>budget) { from=source; to=target; return 0; }
    if (!from.depth[a]) from.material[a]=0;
    if (!oldTo) to.material[b]=static_cast<unsigned char>(id);
    return removed*cost;
}

inline double work(const Cell& before,const Cell& after,double area,const Densities& densities) {
    std::array<double,32> delta{};
    for (int j=0;j<4;++j) {
        delta[before.material[j]&31]-=before.depth[j];
        delta[after.material[j]&31]+=after.depth[j];
    }
    double result=0;
    for (int id=0;id<32;++id) result+=mass(std::abs(delta[id])*area,densities[id]);
    return result;
}
}
