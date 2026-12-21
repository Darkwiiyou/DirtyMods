#pragma once
#include "discharge_prototype.h"
#include "../sdk/dirtyoutlet.h"

namespace dirtyoutlet {
// Same point outlet as the staging earthworks adapter. Native discharge
// accounts for emission. We must not separately increment the site ledger.
struct alignas(16) Outlet {
    float position[4]{},velocity[4]{},lateral[4]{};
    float width=0,surfaceHint=0;
};
static_assert(sizeof(Outlet)==64);
using Discharge=bool(*)(uintptr_t,const Outlet*,int);
inline dirtydischarge::Pump pump;
bool available(uint32_t id){
    const auto& b=game::B();
    uintptr_t span[2]{};
    return b.id&&(!strcmp(b.id,"4b79ec0bbdee")||!strcmp(b.id,game::staging3::profile.id))&&id<16&&b.emitted_ledger&&
        game::ReadArray(b.emitted_ledger,span,sizeof(double))&&span[0]&&span[1]>=span[0]&&
        (span[1]-span[0])%sizeof(double)==0&&(span[1]-span[0])/sizeof(double)>id&&
        game::Fn(b.discharge)&&game::Fn(b.ground_height)&&!pump.recoveryRequired();
}
int invoke(Discharge emit,uintptr_t session,const Outlet& outlet,int id){
    __try{return emit(session,&outlet,id)?1:0;}
    __except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
struct Backend {
    Discharge discharge;
    uint64_t site;
    int tick;
    float surface;
    bool first=true;
    bool spawn(const float* pos,const float* velocity,uint32_t material){
        if(first){
            first=false;
            if(dirtyterrain::current(site)!=DTERR_OK||dirtyterrain::context.lastTick!=tick)return false;
        }
        Outlet out{};
        for(int i=0;i<3;++i){out.position[i]=pos[i];out.velocity[i]=velocity[i];}
        out.surfaceHint=surface;
        int result=invoke(discharge,game::Session(),out,int(material));
        if(result<0)throw DMAT_IO; // Pump preserves an ambiguous reservation.
        return result!=0;
    }
};
struct Journal {
    DirtyOutletRequest request;
    bool reserve(uint32_t count,double kg){return request.reserve(request.context,count,kg)==1;}
    bool settle(uint32_t count,uint32_t accepted,double kg){return request.settle(request.context,count,accepted,kg)==1;}
};
int emit(const DirtyOutletRequest* request,DirtyOutletReceipt* out){
    if(!out||out->size<sizeof(*out))return DMAT_INVALID;
    *out={sizeof(*out)};
    if(!request||request->size<sizeof(*request)||!request->reserve||!request->settle||!request->site||
        !std::isfinite(request->height)||request->height<1||request->height>40)return DMAT_INVALID;
    const auto& r=*request;
    DirtyMaterialProperties mat{sizeof(mat)};
    int status=dirtymaterials::properties(r.material,&mat);
    if(status!=DMAT_OK)return status;
    if(mat.site!=r.site)return DMAT_STALE;
    if(!available(mat.id))return DMAT_UNAVAILABLE;
    const auto& g=dirtyterrain::context.grid;
    if(!(r.x>=g.x&&r.z>=g.z&&r.x<g.x+.25*g.width&&r.z<g.z+.25*g.depth))return DMAT_INVALID;
    float surface=0;
    if(!game::GroundHeight(r.x,r.z,surface)||!std::isfinite(surface))return DMAT_UNAVAILABLE;
    const int tick=dirtyterrain::context.lastTick;
    dirtydischarge::Request job{r.site,tick,mat.id,r.count,mat.kgPerM3,{r.x,surface+r.height,r.z},{0,-1,0}};
    Backend backend{reinterpret_cast<Discharge>(game::Fn(game::B().discharge)),r.site,tick,surface};
    if(!backend.discharge)return DMAT_UNAVAILABLE;
    Journal journal{r};
    dirtydischarge::Result result;
    status=pump.emit(job,backend,journal,result);
    *out={sizeof(*out),result.reserved,result.accepted,uint32_t(result.recoveryRequired),result.acceptedKg};
    return status;
}
}
extern "C" __declspec(dllexport) const DirtyOutletApi* DirtyLib_GetOutletAPI(uint32_t version){
    static const DirtyOutletApi api{sizeof(api),1,dirtyoutlet::emit};
    return version==1?&api:nullptr;
}
