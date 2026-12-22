// Optional ABI. Reuse the station's existing builders, site lifetime, and physics
// providers. No second vehicle step and no terrain writes.
#include "../sdk/dirtysimulation.h"

namespace dirtysimadapter {
struct Backend { unsigned id; const char* family; unsigned limit; };
constexpr Backend backends[]={
    {DSIM_PROFILE,"",80}, {DSIM_HOOKLIFT,"hooklift",64},
    {DSIM_LARGE_LOADER,"large_loader",12}, {DSIM_HAULER,"hauler",12},
    {DSIM_DOZER,"dozer",14}, {DSIM_COMPACTOR,"compactor",14}
};
const Backend* backend(unsigned id) {
    for(const auto& b:backends)if(b.id==id)return &b;
    return nullptr;
}
bool available(){
    return runtimeadapter::initialized && dirtyvehicles::staging && stagingStation();
}
bool reserved(const char* id){
    // Machine IDs and resource stems on staging station builds. The SDK is additive.
    static const char* const stock[]={
        "avatar","walker","bucket","large_bucket","bale_trailer","bandvagn","bandvagn_rig",
        "breaker","compactor","dirtbike","dozer","dozer_rig","excavator","excavator_rig",
        "feeder","feeder_rig","flatrack","forward_station","hauler","hauler_rig","hooklift",
        "large_loader","loader_planing_bucket","loader_rock_bucket","medium_loader","pipe",
        "planing_bucket","rock_bucket","rock_claw","screener","screener_rig","snowmobile",
        "tipper","tipping_trailer","trailers","truck","wheeled_crusher","wheeled_crusher_rig"
    };
    for(auto s:stock)if(!_stricmp(id,s))return true;
    return false;
}
bool validKey(const char* id){
    return identifier(id) && id[0]!='.' && id[strlen(id)-1]!='.';
}
int plan(const DirtySimSpec* s,DirtySimPlan* out){
    if(!out || out->size<sizeof(*out) || !s || s->size<sizeof(*s))return DSIM_INVALID;
    *out={sizeof(*out)};
    if(!runtimeadapter::initialized)return DSIM_UNAVAILABLE;
    out->build=selectedBuild();
    if(!available())return DSIM_UNSUPPORTED;
    auto b=backend(s->backend);
    if(!b || !validKey(s->owner) || !validKey(s->item) || strlen(s->item)>b->limit ||
       !s->description || !*s->description || strlen(s->description)>1024 ||
       !std::isfinite(s->price) || s->price<0 ||
       (s->carried && *s->carried && (b->id!=DSIM_HOOKLIFT || !validKey(s->carried))))return DSIM_INVALID;
    if(reserved(s->item))return DSIM_COLLISION;
    if(dirtyvehicles::currentProfile() && strlen(s->item)>32)return DSIM_INVALID;
    out->maxItemLength=dirtyvehicles::currentProfile()?std::min(b->limit,32u):b->limit;
    strcpy_s(out->family,b->family);
    out->supported=DSIM_OBSERVED_MOTION|DSIM_SURFACE_SAMPLES;
    out->supported|=b->id==DSIM_PROFILE ? (DSIM_PROFILE_BODIES|DSIM_HUB_LOADS|DSIM_CAB_AXES)
                                        : DSIM_FAMILY_PHYSICS;
    out->missing=s->required & ~out->supported;
    return out->missing ? DSIM_UNSUPPORTED : DSIM_OK;
}

struct Declaration {
    std::string owner,description,carried;
    uint32_t backend, required;
    float price;
    bool matchesSpec(const DirtySimSpec& s)const{
        return owner==s.owner && description==s.description && carried==(s.carried?s.carried:"") &&
               backend==s.backend && required==s.required && price==s.price;
    }
};
std::mutex declarationsLock;
std::map<std::string,Declaration,std::less<>> declarations;

int route(const DirtySimSpec& s,const Backend& b){
    using namespace nativefamilies;
    if(aliases.lookup(s.item))return DSIM_COLLISION;
    if(b.id!=DSIM_PROFILE && machinePath(s.item,s.owner).empty())return DSIM_SPEC_MISSING;
    if(b.id==DSIM_DOZER || b.id==DSIM_COMPACTOR || b.id==DSIM_HAULER){
        return DirtyLib_RegisterMachineOfferV1(s.owner,s.item,b.family,s.description,s.price)
               ? DSIM_OK : DSIM_PROVIDER_FAILED;
    }
    // These three providers do not own a listing. Reserve the listing before
    // committing the route so another client cannot publish a partial machine.
    std::lock_guard guard(registryLock);
    auto [row,added]=listings.try_emplace(s.item,Listing{s.owner,s.item,s.description,s.price,true});
    if(!added)return DSIM_COLLISION;
    bool ok=false;
    try {
        switch(b.id){
        case DSIM_PROFILE:
            ok=aliases.reserveProfile(s.item,s.owner);
            break;
        case DSIM_HOOKLIFT: {
            const auto file=std::string("machines/")+s.item+".toml";
            ok=DirtyLib_RegisterHookliftV1(s.item,file.c_str(),s.carried)!=0;
            break;
        }
        case DSIM_LARGE_LOADER:
            ok=DirtyLib_RegisterLargeLoaderV1(s.item)!=0;
            break;
        }
    } catch(...){listings.erase(row);throw;}
    if(!ok)listings.erase(row);
    return ok?DSIM_OK:DSIM_PROVIDER_FAILED;
}
int publish(const DirtySimSpec* s)try{
    DirtySimPlan p{sizeof(p)};
    const auto status=plan(s,&p);
    if(status!=DSIM_OK)return status;
    std::lock_guard guard(declarationsLock);
    auto found=declarations.find(s->item);
    if(found!=declarations.end())return found->second.matchesSpec(*s)?DSIM_OK:DSIM_COLLISION;
    auto row=declarations.emplace(s->item,Declaration{s->owner,s->description,s->carried?s->carried:"",
                                   s->backend,s->required,s->price}).first;
    try{
        const auto result=route(*s,*backend(s->backend));
        if(result!=DSIM_OK)declarations.erase(row);
        return result;
    }catch(...){declarations.erase(row);throw;}
}catch(...){return DSIM_PROVIDER_FAILED;}

bool finiteVec(DirtyVehicleVec v){
    return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);
}
uint32_t count(uintptr_t machine,uintptr_t offset,size_t stride,uint32_t maxCount){
    uintptr_t v[3]{};
    if(!game::ReadArrayAt(machine+offset,v,stride)||!v[0]||v[1]<v[0]||v[2]<v[1])return 0;
    const auto bytes=v[1]-v[0];
    return bytes%stride || bytes>stride*maxCount ? 0 : uint32_t(bytes/stride);
}
struct HubPose {float axes[4][4];double position[4];};
static_assert(sizeof(HubPose)==96);
uint32_t hubCount(uintptr_t m){
    // Same three arrays must describe the same number of wheels. The separate
    // per-wheel owner query resolves the ID in the current body vector.
    const auto n=count(m,dirtyvehicles::contactOffset(),dirtyvehicles::contactStride(),64);
    return n && count(m,0xf8,sizeof(HubPose),64)==n && count(m,dirtyvehicles::loadOffset(),sizeof(float),64)==n ? n : 0;
}
bool hubSample(uintptr_t m,int index,DirtySimHub& result){
    if(index<0 || unsigned(index)>=hubCount(m))return false;
    uintptr_t hub=0,load=0;
    HubPose pose{};
    if(!dirtyvehicles::span(m,0xf8,sizeof(HubPose),index,hub) ||
       !dirtyvehicles::span(m,dirtyvehicles::loadOffset(),sizeof(float),index,load) ||
       !game::ReadAt(hub,pose) || !game::ReadAt(load,result.normalLoadN) ||
       !std::isfinite(result.normalLoadN) || result.normalLoadN<0 || result.normalLoadN>1.e7f)return false;
    for(int i=0;i<3;++i)for(int j=0;j<=i;++j){
        double d=0;
        for(int k=0;k<3;++k)d+=double(pose.axes[i][k])*pose.axes[j][k];
        if(!std::isfinite(d)||std::abs(d-(i==j?1.:0.))>.03)return false;
    }
    result.center={pose.position[0],pose.position[1],pose.position[2]};
    return finiteVec(result.center);
}
int inspect(DirtyVehicle id,DirtySimInstance* out)try{
    if(!id||!out||out->size<sizeof(*out))return DSIM_INVALID;
    if(!available())return DSIM_UNSUPPORTED;
    auto row=dirtyvehicles::resolve(id);
    if(!row)return DSIM_STALE;
    if(row->positionTick!=dirtyvehicles::world.tick||!finiteVec(row->position))return DSIM_UNAVAILABLE;
    DirtySimInstance v{sizeof(v)};
    v.vehicle=id;
    v.tick=row->positionTick;
    v.position=row->position;
    if(row->hasVelocity&&finiteVec(row->velocity)){v.hasVelocity=1;v.velocity=row->velocity;}
    strcpy_s(v.item,row->info.vehicleClass);
    if(row->definition){
        v.backend=DSIM_PROFILE;
        v.bodyCount=count(row->machine,dirtyvehicles::bodyOffset(),dirtyvehicles::bodyStride(),128);
        v.wheelCount=hubCount(row->machine);
    }else{
        // The placement key survives a native order. Only report the registered
        // family route. Never infer a native alias from a matching display name.
        const auto alias=nativefamilies::aliases.lookup(v.item);
        const char* family=alias?alias->family.c_str():v.item;
        uintptr_t table=0;
        if(game::ReadAt(row->machine,table)&&table && table!=dirtyvehicles::profileTable())
            for(const auto& b:backends)if(*b.family&&!strcmp(family,b.family))v.backend=b.id;
    }
    {
        std::lock_guard guard(declarationsLock);
        auto it=declarations.find(v.item);
        v.registered=it!=declarations.end()&&it->second.backend==v.backend;
    }
    *out=v;return DSIM_OK;
}catch(...){return DSIM_UNAVAILABLE;}
int hub(DirtyVehicle id,int32_t tick,int32_t index,DirtySimHub* out)try{
    if(!id||tick<0||index<0||index>=64||!out||out->size<sizeof(*out))return DSIM_INVALID;
    if(!available())return DSIM_UNSUPPORTED;
    auto row=dirtyvehicles::resolve(id);
    if(!row||tick!=dirtyvehicles::world.tick)return DSIM_STALE;
    if(!row->definition)return DSIM_UNSUPPORTED;
    DirtySimHub sample{sizeof(sample),tick};
    if(!hubSample(row->machine,index,sample) ||
       !DirtyLib_GetWheelOwnerV1(id,index,&sample.body))return DSIM_UNAVAILABLE;
    if(tick!=dirtyvehicles::world.tick)return DSIM_STALE;
    *out=sample;return DSIM_OK;
}catch(...){return DSIM_UNAVAILABLE;}

DirtyVehicleVec transform(const DirtyVehiclePose& p,DirtyVehicleVec v){
    return {p.origin.x+p.right.x*v.x+p.up.x*v.y+p.forward.x*v.z,
            p.origin.y+p.right.y*v.x+p.up.y*v.y+p.forward.y*v.z,
            p.origin.z+p.right.z*v.x+p.up.z*v.y+p.forward.z*v.z};
}
template<class Pose,class Read>
int project(const DirtyTerrainGrid& g,int32_t tick,const DirtySimPoint* points,uint32_t n,
            DirtySimSurface* values,Pose pose,Read read){
    if(!g.site||!std::isfinite(g.cell_size)||g.cell_size<=0)return DSIM_UNAVAILABLE;
    for(uint32_t i=0;i<n;++i){
        const auto& p=points[i];
        if(!finiteVec(p.at)||p.body<DSIM_WORLD||p.body>=128)return DSIM_INVALID;
        auto& v=values[i]; v.world=p.at;
        if(p.body!=DSIM_WORLD){
            DirtyVehiclePose basis{};
            if(!pose(p.body,basis))return DSIM_UNAVAILABLE;
            v.world=transform(basis,p.at);
        }
        if(!finiteVec(v.world))return DSIM_UNAVAILABLE;
        double x=std::floor((v.world.x-g.origin_x)/g.cell_size);
        double z=std::floor((v.world.z-g.origin_z)/g.cell_size);
        if(!(x>=0&&x<g.width&&z>=0&&z<g.depth))return DSIM_OUTSIDE;
        v.x=uint32_t(x);v.z=uint32_t(z);v.tick=tick;v.site=g.site;
        const auto rc=read(g.site,v.x,v.z,&v.column);
        if(rc==DTERR_STALE)return DSIM_STALE;
        if(rc!=DTERR_OK||!std::isfinite(v.column.elevation))return DSIM_UNAVAILABLE;
        v.clearance=v.world.y-v.column.elevation;
        if(!std::isfinite(v.clearance))return DSIM_UNAVAILABLE;
    }
    return DSIM_OK;
}
int surface(DirtyVehicle id,int32_t tick,const DirtySimPoint* points,uint32_t n,DirtySimSurface* out)try{
    if(!id||tick<0||!points||!out||!n||n>DSIM_MAX_POINTS)return DSIM_INVALID;
    if(!available())return DSIM_UNSUPPORTED;
    auto row=dirtyvehicles::resolve(id);
    if(!row||tick!=dirtyvehicles::world.tick)return DSIM_STALE;
    DirtyTerrainGrid grid{};
    if(dirtyterrain::gridInfo(&grid)!=DTERR_OK)return DSIM_UNAVAILABLE;
    DirtySimSurface scratch[DSIM_MAX_POINTS]{};
    const auto rc=project(grid,tick,points,n,scratch,[&](int i,DirtyVehiclePose& pose){
        return row->definition && dirtyvehicles::readPose(row->machine,i,pose);
    },dirtyterrain::sample);
    if(rc!=DSIM_OK)return rc;
    if(!dirtyvehicles::resolve(id)||tick!=dirtyvehicles::world.tick||
       dirtyterrain::current(grid.site)!=DTERR_OK)return DSIM_STALE;
    std::copy_n(scratch,n,out);return DSIM_OK;
}catch(...){return DSIM_UNAVAILABLE;}
}

extern "C" __declspec(dllexport) const DirtySimulationApi* DirtyLib_GetSimulationAPI(uint32_t version){
    using namespace dirtysimadapter;
    static const DirtySimulationApi api{sizeof(api),1,plan,publish,inspect,hub,surface};
    return version==1?&api:nullptr;
}
