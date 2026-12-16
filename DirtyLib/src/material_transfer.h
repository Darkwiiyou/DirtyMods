#pragma once
#include "../sdk/dirtymaterials.h"
#include <array>
#include <cmath>
#include <cstring>
#include <cstddef>
#include <string>
#include <vector>
#include <algorithm>
namespace dirtymaterials {
inline constexpr double grainVolume=0.0012500000884756446;
struct NativeGrain {float x,y,z;uint32_t material;float velocity[3];uint32_t state,extra[4];};
static_assert(sizeof(NativeGrain)==48 && offsetof(NativeGrain,material)==12 &&
              offsetof(NativeGrain,state)==28 && offsetof(NativeGrain,extra)==32);
inline bool ownerName(const char* name){
    if(!name||!*name)return false;
    for(size_t i=0;i<81;++i){char c=name[i];if(!c)return true;
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return false;}
    return false;
}
inline bool validBox(const DirtyMaterialBox& b){
    for(double v:{b.minX,b.minY,b.minZ,b.maxX,b.maxY,b.maxZ})if(!std::isfinite(v))return false;
    return b.minX<=b.maxX&&b.minY<=b.maxY&&b.minZ<=b.maxZ&&
        b.maxX-b.minX<=100&&b.maxY-b.minY<=100&&b.maxZ-b.minZ<=100;
}
inline bool inside(const NativeGrain& g,const DirtyMaterialBox* boxes,uint32_t count,uint32_t mask){
    if(g.state!=1||g.material>=16||!(mask&(1u<<g.material)))return false;
    for(unsigned i=0;i<count;++i){const auto& b=boxes[i];
        if(g.x>=b.minX&&g.x<=b.maxX&&g.y>=b.minY&&g.y<=b.maxY&&g.z>=b.minZ&&g.z<=b.maxZ)return true;}
    return false;
}
// Production transfer policy with a native-storage backend; fixture backends
// exercise stale slots, source ownership and commit failure without a game save.
class Transfer {
    struct Selected {uint32_t slot;NativeGrain grain;};
    std::vector<Selected> selected;
    std::string owner;
    uint64_t serial=0,lease=0,site=0;
    int tick=-1;
    bool busy=false;
    size_t cursor=0;
public:
    template<class Backend>
    int snapshot(Backend& b,uint64_t epoch,int now,const char* who,const DirtyMaterialBox* boxes,uint32_t n,
                 uint32_t mask,const std::array<double,16>& densities,DirtyLooseMaterial* out,uint32_t capacity,
                 uint32_t* count,uint64_t* batch){
        if(busy)return DMAT_UNAVAILABLE;
        lease=0;selected.clear();
        if(!ownerName(who)||!boxes||!n||n>DMAT_MAX_BOXES||!mask||(mask>>16)||!out||!capacity||capacity>DMAT_MAX_GRAINS||!count||!batch)return DMAT_INVALID;
        *count=0;*batch=0;
        for(unsigned i=0;i<n;++i)if(!validBox(boxes[i]))return DMAT_INVALID;
        for(unsigned i=0;i<16;++i)if((mask&(1u<<i))&&(!std::isfinite(densities[i])||densities[i]<200||densities[i]>5000))return DMAT_DENSITY;
        const NativeGrain* grains=nullptr;size_t length=0;
        if(!b.view(grains,length))return DMAT_IO;
        bool potential=false;for(size_t i=0;i<length&&!potential;++i)potential=inside(grains[i],boxes,n,mask);
        if(potential){
            if(!b.wait()||!b.view(grains,length))return DMAT_IO;
            // Rotate bounded snapshots so rejected/full receivers cannot starve
            // later slots. Each slot appears at most once in a snapshot.
            const size_t start=length?cursor%length:0;
            for(size_t scanned=0;scanned<length&&selected.size()<capacity;++scanned){
                const auto i=uint32_t((start+scanned)%length);cursor=i+1;
                if(!inside(grains[i],boxes,n,mask)||b.owned(grains[i]))continue;
                const auto& g=grains[i];const auto index=uint32_t(selected.size());
                out[index]={g.x,g.y,g.z,g.material,1,index,grainVolume,densities[g.material]};selected.push_back({i,g});
            }
        }
        site=epoch;tick=now;owner=who;lease=++serial;if(!lease)lease=++serial;
        *count=uint32_t(selected.size());*batch=lease;return DMAT_OK;
    }
    template<class Backend>
    int consume(Backend& b,uint64_t epoch,int now,const char* who,uint64_t batch,const uint32_t* indices,
                uint32_t n,DirtyMaterialCommit commit,void* context){
        if(busy)return DMAT_UNAVAILABLE;
        if(!ownerName(who)||!indices||!n||n>DMAT_MAX_GRAINS||!commit)return DMAT_INVALID;
        if(!lease||batch!=lease||site!=epoch||tick!=now||owner!=who)return DMAT_STALE;
        const NativeGrain* grains=nullptr;size_t length=0;if(!b.view(grains,length))return DMAT_IO;
        // A client can reuse its index buffer inside commit. Keep the checked selection.
        std::array<uint16_t,DMAT_MAX_GRAINS> accepted{};
        std::array<bool,DMAT_MAX_GRAINS> seen{};std::array<uint32_t,16> debit{};
        for(unsigned i=0;i<n;++i){
            auto index=indices[i];if(index>=selected.size()||seen[index])return DMAT_INVALID;seen[index]=true;
            accepted[i]=uint16_t(index);
            const auto& s=selected[index];
            if(s.slot>=length||memcmp(&grains[s.slot],&s.grain,sizeof(NativeGrain))||b.owned(grains[s.slot]))return DMAT_STALE;
            ++debit[s.grain.material];
        }
        if(!b.canDebit(debit))return DMAT_IO;
        busy=true;struct Guard {bool& busy;~Guard(){busy=false;}} guard{busy};
        try{if(commit(context)!=1)return DMAT_COMMIT;}catch(...){return DMAT_COMMIT;}
        // Never replay a prepared batch, including after a partial native failure.
        lease=0;
        try{for(unsigned i=0;i<n;++i){const auto& s=selected[accepted[i]];b.retire(s.slot,s.grain.material);}}
        catch(...){return DMAT_IO;}
        return DMAT_OK;
    }
};
// Every reference comparison must agree on one unique field. No nominal
// fallback is used for requested materials when calibration is unavailable.
template<class Read> int densityField(const std::vector<std::pair<uintptr_t,double>>& refs,Read read,unsigned& matches,size_t stride=0x170){
    matches=0;int best=-1;bool unique=false;
    for(int at=0x20;size_t(at)+4<=stride;at+=4){unsigned hits=0;
        for(const auto& r:refs){float value=0;if(read(r.first+at,value)&&value==r.second)++hits;}
        if(hits>matches){matches=hits;best=at;unique=true;}else if(hits==matches)unique=false;
    }
    return unique&&matches>=3?best:-1;
}
}
