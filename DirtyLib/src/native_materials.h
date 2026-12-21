#pragma once
#include "material_transfer.h"
#include "timing.h"
// Included after the terrain adapter. It supplies the same guarded site epoch.
namespace dirtymaterials {
struct Catalog {
    uintptr_t table=0,tallies=0;
    uint32_t count=0,matches=0;
    int densityOffset=-1;
    std::array<std::string,32> names;
    std::array<double,16> density{};
    bool open(){
        const auto& grid=dirtyterrain::context.grid;table=grid.table;tallies=grid.tallies;count=grid.materials;
        std::vector<std::pair<uintptr_t,double>> references;
        for(unsigned i=0;i<count&&i<32;++i){uintptr_t text[2]{};char name[81]{};
            if(!game::ReadAt(table+i*game::B().material_stride,text)||!text[0]||!text[1]||text[1]>=sizeof(name)||
               !game::CopyIn(text[0],name,text[1])||memchr(name,0,text[1]))return false;
            names[i]=name;
            if(names[i]=="asphalt"||names[i]=="gravel"||names[i]=="roadmix")continue;
            for(const auto& reference:earth::materials)if(names[i]==reference.name)references.push_back({table+i*game::B().material_stride,reference.density});
        }
        densityOffset=densityField(references,[](uintptr_t at,float& v){return game::ReadAt(at,v);},matches,game::B().material_stride);
        if(densityOffset<0)return false;
        for(unsigned i=0;i<count&&i<16;++i){float value=0;
            if(game::ReadAt(table+i*game::B().material_stride+densityOffset,value)&&std::isfinite(value)&&value>=200&&value<=5000)density[i]=value;
        }
        return true;
    }
};
struct GrainProfile {
    size_t pool,pending;
    bool (*sync)(uintptr_t);
    int (*owner)(uintptr_t,const NativeGrain*);
    void (*remove)(uintptr_t,uint32_t,uint32_t);
};
inline GrainProfile grainProfile(uintptr_t base,bool current){
    return {current?site3::grainPool:0x4a50,current?site3::grainPending:0x24dd8,
        reinterpret_cast<decltype(GrainProfile::sync)>(base+(current?site3::grainSync:0xe22a30)),
        reinterpret_cast<decltype(GrainProfile::owner)>(base+(current?site3::grainOwner:0x10f1030)),
        reinterpret_cast<decltype(GrainProfile::remove)>(base+(current?site3::grainRetire:0x12a2400))};
}
// The worker binds all three calls before publishing the staging site.
inline GrainProfile stagingGrains{};
inline bool transfersAvailable(){
    if(dirtyvehicles::currentProfile())return dirtyvehicles::staging && stagingGrains.sync && stagingGrains.owner && stagingGrains.remove;
    return game::B().id && !strcmp(game::B().id,"48a77946f76f");
}
struct Native {
    const GrainProfile profile=dirtyvehicles::currentProfile()?stagingGrains:grainProfile(image,false);
    const uintptr_t session=dirtyterrain::context.grid.session,tallies=dirtyterrain::context.grid.tallies;
    uintptr_t slots=0;
    bool range(size_t& count){
        uintptr_t span[3]{};
        if(!game::ReadArrayAt(session+profile.pool+0x4c8,span,sizeof(NativeGrain))||span[1]<span[0]||span[2]<span[1]||
           (!span[0]&&span[2])||span[0]%alignof(NativeGrain)||(span[1]-span[0])%sizeof(NativeGrain))return false;
        slots=span[0];count=(span[1]-span[0])/sizeof(NativeGrain);
        return count<=65536;
    }
    bool view(const NativeGrain*& grains,size_t& count){
        if(!range(count))return false;
        // Reuse one game-thread buffer. Read again after GPU sync and before commit.
        static std::vector<NativeGrain> copy;
        copy.resize(count);
        grains=copy.data();
        return !count||game::CopyIn(slots,copy.data(),count*sizeof(NativeGrain));
    }
    bool idle()const{
        uint8_t pending=1;
        return game::ReadAt(session+profile.pending,pending)&&!pending;
    }
    bool synchronize(){
        // The return value says whether work was pending. Zero can mean success.
        __try{profile.sync(session);return idle();}
        __except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    bool wait(){
        dirtytiming::Scope measured(dirtytiming::meters[DPROF_GPU_WAIT]);
        return synchronize();
    }
    int owner(const NativeGrain& g){
        __try{return profile.owner(session,&g);}
        __except(EXCEPTION_EXECUTE_HANDLER){return INT_MIN;}
    }
    bool owned(const NativeGrain& g){
        const int id=owner(g);
        if(id==INT_MIN)throw DMAT_IO;
        return id>=0;
    }
    bool liveCount(uint32_t material,uint32_t& count)const{
        return game::ReadAt(session+site3::grainCounts+sizeof(uint32_t)*material,count);
    }
    bool canDebit(const std::array<uint32_t,16>& amounts){
        if(!idle())return false;
        for(unsigned i=0;i<16;++i)if(amounts[i]){
            double value=0;
            if(!game::ReadAt(tallies+8ull*i,value)||!std::isfinite(value))return false;
            // On 27397682 the tally tracks signed injections. The outlet increases
            // the pool count and ejected volume while injections can stay at zero.
            if(dirtyvehicles::currentProfile()){
                uint32_t available=0;
                if(!liveCount(i,available)||available<amounts[i])return false;
            }else if(value+1e-9<amounts[i]*grainVolume)return false;
        }
        return true;
    }
    bool removed(uint32_t slot,uint32_t material){
        const bool counted=dirtyvehicles::currentProfile();
        uint32_t before=0,after=0;
        if(counted&&(!liveCount(material,before)||!before))return false;
        __try{profile.remove(session+profile.pool,slot,material);}
        __except(EXCEPTION_EXECUTE_HANDLER){return false;}
        uint32_t state=1;
        return game::ReadAt(slots+sizeof(NativeGrain)*slot+offsetof(NativeGrain,state),state)&&state==0&&
               (!counted||(liveCount(material,after)&&after==before-1));
    }
    void retire(uint32_t slot,uint32_t material){
        double value=0;
        const auto address=tallies+8ull*material;
        if(!game::ReadAt(address,value)||!removed(slot,material)||!game::WriteAt(address,value-grainVolume))throw DMAT_IO;
    }
};
inline Transfer transfers;
inline bool readCatalog(Catalog& catalog){
    // Shared by all property queries and snapshots in this simulation tick.
    static Catalog cached;static uint64_t site=0;static int tick=-1;static bool valid=false;
    const auto& context=dirtyterrain::context;
    if(site!=context.site||tick!=context.lastTick){
        cached={};valid=cached.open();site=context.site;tick=context.lastTick;
    }
    catalog=cached;return valid;
}
int properties(const char* name,DirtyMaterialProperties* out){
    if(!ownerName(name)||!out||out->size<sizeof(*out))return DMAT_INVALID;
    if(dirtyvehicles::currentProfile() && !strcmp(name,"roadmix"))name="gravel";
    int ready=dirtyterrain::current();if(ready!=DTERR_OK)return ready;
    Catalog catalog;if(!readCatalog(catalog))return DMAT_DENSITY;
    for(unsigned i=0;i<catalog.count&&i<16;++i)if(catalog.names[i]==name){
        if(!catalog.density[i])return DMAT_DENSITY;
        *out={sizeof(*out),i,dirtyterrain::context.site,catalog.density[i],grainVolume,catalog.matches};return DMAT_OK;
    }
    return DMAT_UNAVAILABLE;
}
int snapshot(const char* owner,const DirtyMaterialBox* boxes,uint32_t n,uint32_t mask,DirtyLooseMaterial* out,uint32_t capacity,uint32_t* count,uint64_t* batch){
    dirtytiming::Scope measured(dirtytiming::meters[DPROF_MATERIAL_SCAN]);
    int ready=dirtyterrain::current();if(ready!=DTERR_OK)return ready;
    if(!transfersAvailable()||dirtyterrain::context.poisoned)return DMAT_UNAVAILABLE;
    Catalog catalog;if(!readCatalog(catalog))return DMAT_DENSITY;
    Native native;
    try{return transfers.snapshot(native,dirtyterrain::context.site,dirtyterrain::context.lastTick,owner,boxes,n,mask,catalog.density,out,capacity,count,batch);}
    catch(...){return DMAT_IO;}
}
int consume(const char* owner,uint64_t batch,const uint32_t* indices,uint32_t n,DirtyMaterialCommit commit,void* context){
    dirtytiming::Scope measured(dirtytiming::meters[DPROF_MATERIAL_COMMIT]);
    int ready=dirtyterrain::current();if(ready!=DTERR_OK)return ready;
    if(!transfersAvailable()||dirtyterrain::context.poisoned)return DMAT_UNAVAILABLE;
    Native native;
    try{return transfers.consume(native,dirtyterrain::context.site,dirtyterrain::context.lastTick,owner,batch,indices,n,commit,context);}
    catch(...){return DMAT_IO;}
}
}
extern "C" __declspec(dllexport) const DirtyMaterialApi* DirtyLib_GetMaterialAPI(uint32_t version){
    static const DirtyMaterialApi api={sizeof(api),1,dirtymaterials::properties,dirtymaterials::snapshot,dirtymaterials::consume};
    return version==1?&api:nullptr;
}
#include "native_outlet.h"
