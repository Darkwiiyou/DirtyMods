#pragma once
#include "../sdk/dirtyterrain.h"
#include "features/earthworks_math.h"
#include <array>
#include <cstring>
#include <limits>

namespace dirtyterrain {
using Cell=earth::Cell;
inline bool same(const Cell& a,const Cell& b){return std::memcmp(&a,&b,sizeof a)==0;}
inline uint64_t revision(const Cell& c){
    uint64_t hash=14695981039346656037ull;
    const auto* bytes=reinterpret_cast<const unsigned char*>(&c);
    for(size_t i=0;i<sizeof c;++i){hash^=bytes[i];hash*=1099511628211ull;}
    return hash?hash:1;
}
inline int describe(const Cell& c,DirtyTerrainSample& out){
    const int top=earth::top(c);
    float bed;
    std::memcpy(&bed,c.geometry,sizeof bed);
    if(top < -1 || !std::isfinite(bed))return DTERR_LAYER;
    out={};
    out.top=top;out.elevation=bed;out.revision=revision(c);
    std::memcpy(&out.packing,c.geometry+8,2);
    for(int i=0;i<4;++i){
        out.depth[i]=c.depth[i];out.elevation+=c.depth[i];
        out.material[i]=i<=top?int(c.material[i]&31):-1;
    }
    return DTERR_OK;
}
struct Step {
    uint32_t cell;int material;
    Cell before,after;
    double prior,next,volume;
};
struct Plan {
    std::array<Step,DTERR_MAX_EDITS> steps;
    uint32_t size=0;
    uint64_t receipt=0;
};
// The public call runs on one simulation thread. The count and linear scans are
// capped, so neither a huge brush nor a malformed client can allocate unbounded work.
template<class Grid>
int prepare(Grid& grid,const DirtyTerrainEdit* edits,uint32_t count,Plan& plan){
    if(!edits||!count||count>DTERR_MAX_EDITS)return DTERR_INVALID;
    plan.size=0;
    for(uint32_t n=0;n<count;++n){
        const auto& e=edits[n];auto& s=plan.steps[n];
        if(e.x>=grid.width||e.z>=grid.depth||e.material<0||unsigned(e.material)>=grid.materials||
           e.packing < -1 || e.packing>65535 || !e.revision ||
           !std::isfinite(e.depth_delta)||std::abs(e.depth_delta)>1)return DTERR_INVALID;
        s.cell=e.z*grid.width+e.x;s.material=e.material;
        const Step* first=nullptr;const Step* previous=nullptr;const Step* ledger=nullptr;
        for(uint32_t k=0;k<n;++k){
            const auto& old=plan.steps[k];
            if(old.cell==s.cell){if(!first)first=&old;previous=&old;}
            if(old.material==s.material)ledger=&old;
        }
        if(previous)s.before=previous->after;
        else if(!grid.read(s.cell,s.before))return DTERR_IO;
        if(revision(first?first->before:s.before)!=e.revision)return DTERR_STALE;
        DirtyTerrainSample sample{};
        if(describe(s.before,sample)!=DTERR_OK)return DTERR_LAYER;
        if(ledger)s.prior=ledger->next;
        else if(!grid.readTally(e.material,s.prior)||!std::isfinite(s.prior))return DTERR_IO;
        // Packing is a column-wide channel. Never compact an unrelated exposed material.
        int layer=earth::slot(s.before,e.material,e.depth_delta<=0);
        if(layer<0)return DTERR_LAYER;
        s.after=s.before;
        float before=s.before.depth[layer];
        float after=float(std::max(0.,double(before)+e.depth_delta));
        if(!std::isfinite(after))return DTERR_INVALID;
        s.after.depth[layer]=after;
        s.after.material[layer]=static_cast<unsigned char>((s.before.material[layer]&0xe0) | (after>0?e.material:0));
        if(e.packing>=0){
            if(after<=0)return DTERR_LAYER;
            uint16_t bits=static_cast<uint16_t>(e.packing);
            std::memcpy(s.after.geometry+8,&bits,sizeof bits);
        }
        s.volume=(double(after)-double(before))*grid.cellArea;
        s.next=s.prior+s.volume;
        if(!std::isfinite(s.next))return DTERR_INVALID;
        ++plan.size;
    }
    return DTERR_OK;
}
template<class Grid>
bool matches(Grid& grid,uint32_t cell,const Cell& want){
    Cell view;
    return grid.read(cell,view)&&same(view,want);
}
// A native setter can adjust the ledger itself or leave it for the caller.
// Accept exactly either outcome and verify the final value.
template<class Grid>
bool write(Grid& grid,const Step& s,bool reverse){
    const Cell& old=reverse?s.after:s.before;
    const Cell& want=reverse?s.before:s.after;
    const double from=reverse?s.next:s.prior,to=reverse?s.prior:s.next;
    if(!same(old,want) && (!grid.store(s.cell,want)||!matches(grid,s.cell,want)))return false;
    double actual;
    if(!grid.readTally(s.material,actual))return false;
    if(actual==to)return true;
    // Native add and subtract may round one ULP differently on undo.
    const double tolerance=4*std::numeric_limits<double>::epsilon()*std::max({1.,std::abs(to),std::abs(from)});
    if(!std::isfinite(actual)||(actual!=from&&std::abs(actual-to)>tolerance)||!grid.writeTally(s.material,to))return false;
    return grid.readTally(s.material,actual)&&actual==to;
}
template<class Grid>
bool restore(Grid& grid,const Step& s,bool reverse){
    const Cell& origin=reverse?s.after:s.before;
    const Cell& changed=reverse?s.before:s.after;
    const double from=reverse?s.next:s.prior,to=reverse?s.prior:s.next;
    Cell actual;double tally;
    if(!grid.read(s.cell,actual)||!grid.readTally(s.material,tally))return false;
    if((!same(actual,origin)&&!same(actual,changed))||(tally!=from&&tally!=to))return false;
    if(!same(actual,origin)&&(!grid.store(s.cell,origin)||!matches(grid,s.cell,origin)))return false;
    // Restoration can undo a partially written step, including a native setter
    // that already moved the ledger in response to the compensating column write.
    if(!grid.readTally(s.material,tally))return false;
    if(tally==from)return true;
    if(!grid.writeTally(s.material,from))return false;
    return grid.readTally(s.material,tally)&&tally==from;
}
template<class Grid>
int execute(Grid& grid,const Plan& plan,bool reverse){
    auto step=[&](uint32_t i)->const Step&{return plan.steps[reverse?plan.size-i-1:i];};
    // Compare all initially visible cells and ledgers before the first mutation.
    for(uint32_t i=0;i<plan.size;++i){
        const auto& s=step(i);bool seenCell=false,seenTally=false;
        for(uint32_t j=0;j<i;++j){
            seenCell|=step(j).cell==s.cell;seenTally|=step(j).material==s.material;
        }
        if(!seenCell&&!matches(grid,s.cell,reverse?s.after:s.before))return DTERR_STALE;
        if(!seenTally){
            double ledger;
            if(!grid.readTally(s.material,ledger))return DTERR_IO;
            if(ledger!=(reverse?s.next:s.prior))return DTERR_STALE;
        }
    }
    for(uint32_t i=0;i<plan.size;++i){
        if(write(grid,step(i),reverse))continue;
        bool recovered=true;
        for(int j=int(i);j>=0;--j)if(!restore(grid,step(unsigned(j)),reverse))recovered=false;
        return recovered?DTERR_IO:DTERR_ROLLBACK_FAILED;
    }
    return DTERR_OK;
}
}
