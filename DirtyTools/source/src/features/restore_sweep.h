#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <map>

namespace earth {
struct BrushGrid {
    uint32_t width,height;
    double x0,z0,dx,dz;
    bool operator==(const BrushGrid&) const = default;
};

// A held stroke owns cell coordinates only. Resolve all live terrain and ledger
// pointers again when consuming a block, including after the button is released.
struct RestoreSweep {
    using Rows=std::array<uint32_t,32>;
    std::deque<uint32_t> order;
    std::map<uint32_t,Rows> blocks;
    BrushGrid grid{};
    double lastX=0,lastZ=0,lastRadius=0,lastFull=-1;
    void endSegment() { lastRadius=0; }
    void clear() { blocks.clear(); order.clear(); endSegment(); }

    struct Span { int first,end; };
    Span span(double x,double z,double radius,int row) const {
        const double oz=grid.z0+(row+0.5)*grid.dz-z;
        const double width2=radius*radius-oz*oz;
        if (width2<=0) return {};
        const double half=std::sqrt(width2);
        // Include just the centres strictly inside the circle, including when
        // the square root rounds to a grid coordinate at a tangency.
        int first=std::clamp(int(std::floor((x-half-grid.x0)/grid.dx-0.5)),0,int(grid.width));
        int end=std::clamp(int(std::ceil((x+half-grid.x0)/grid.dx-0.5))+1,0,int(grid.width));
        const auto inside=[&](int col) {
            const double ox=grid.x0+(col+0.5)*grid.dx-x;
            return ox*ox+oz*oz<radius*radius;
        };
        while (first<end && !inside(first)) ++first;
        while (end>first && !inside(end-1)) --end;
        return {first,end};
    }
    void addSpan(int row,int first,int end) {
        const unsigned across=(grid.width+31)/32;
        while (first<end) {
            const int stop=std::min(end,(first|31)+1);
            const uint32_t mask=(UINT32_MAX<<(first&31)) & (UINT32_MAX>>(31-((stop-1)&31)));
            const uint32_t key=(row/32)*across+first/32;
            auto [it,added]=blocks.try_emplace(key,Rows{});
            if (added) order.push_back(key);
            it->second[row&31]|=mask;
            first=stop;
        }
    }
    void add(BrushGrid site,double x,double z,double radius,double now) {
        if (!(site==grid)) { clear(); grid=site; }
        const bool overlap=lastRadius==radius && now>=lastFull && now-lastFull<0.25;
        if (!overlap) lastFull=now;
        const int first=std::max(0,int(std::floor((z-radius-grid.z0)/grid.dz)));
        const int end=std::min(int(grid.height),int(std::ceil((z+radius-grid.z0)/grid.dz)));
        for (int row=first; row<end; ++row) {
            const auto current=span(x,z,radius,row);
            const auto prior=overlap ? span(lastX,lastZ,radius,row) : Span{};
            if (prior.end<=current.first || prior.first>=current.end) {
                addSpan(row,current.first,current.end);
            } else {
                addSpan(row,current.first,std::min(current.end,prior.first));
                addSpan(row,std::max(current.first,prior.end),current.end);
            }
        }
        lastX=x; lastZ=z; lastRadius=radius;
    }
};
}
