#pragma once
#include "material_transfer.h"
// The public outlet reuses the reservation and accounting policy only.
// Raw queue access at the end of this file is for the 27267753 fixture.
namespace dirtydischarge {
struct Request {uint64_t site;int tick;uint32_t material,count;double density;float position[3],velocity[3];};
struct Result {uint32_t reserved=0,accepted=0;double acceptedKg=0;bool recoveryRequired=false;};
class Pump {
    uint64_t site=0;int tick=-1;uint32_t used=0;bool busy=false,blocked=false;
public:
    bool recoveryRequired() const{return blocked;}
    // One shared pump limits all owners to 96 grains/tick. Caller retains any
    // quantity not reserved. A durable reservation precedes every native write.
    // settle commits accepted count and refunds the unaccepted reservation.
    template<class Backend,class Journal>
    int emit(const Request& r,Backend& backend,Journal& journal,Result& out){
        out={};
        if(busy||blocked)return DMAT_UNAVAILABLE;
        if(!r.site||r.tick<0||r.material>=16||!r.count||r.count>4096||!std::isfinite(r.density)||r.density<200||r.density>5000)return DMAT_INVALID;
        for(int i=0;i<3;++i)if(!std::isfinite(r.position[i])||!std::isfinite(r.velocity[i])||std::abs(r.velocity[i])>25)return DMAT_INVALID;
        if(site==r.site&&r.tick<tick)return DMAT_STALE;
        if(site!=r.site||r.tick!=tick){site=r.site;tick=r.tick;used=0;}
        const uint32_t n=std::min(r.count,96-used);if(!n)return DMAT_UNAVAILABLE;
        busy=true;struct Guard {bool& b;~Guard(){b=false;}} guard{busy};
        const double grainKg=dirtymaterials::grainVolume*r.density;
        try{if(!journal.reserve(n,grainKg))return DMAT_COMMIT;}catch(...){return DMAT_COMMIT;}
        out.reserved=n;
        // A thrown native operation is ambiguous. Preserve the reservation and
        // block this pump; never automatically replay or credit it after failure.
        blocked=true;out.recoveryRequired=true;
        try{
            while(out.accepted<n){if(!backend.spawn(r.position,r.velocity,r.material))break;
                ++used;++out.accepted;out.acceptedKg=out.accepted*grainKg;}
            if(!journal.settle(n,out.accepted,grainKg))return DMAT_COMMIT;
        }catch(...){return DMAT_IO;}
        blocked=false;out.recoveryRequired=false;return DMAT_OK;
    }
};
// 27267753 raw append ABI, verified in an isolated native pending-spawn queue.
// This is NOT called by the shipping material intake/paving service.
struct NativeQueue {
    uintptr_t image;void* grains;
    bool spawn(const float* position,const float* velocity,uint32_t material){
        return reinterpret_cast<uint8_t(*)(void*,const float*,const float*,uint32_t)>(image+0x129d1c0)(grains,position,velocity,material)!=0;
    }
};
}
