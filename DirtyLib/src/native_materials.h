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
            if(!game::ReadAt(table+i*0x170,text)||!text[0]||!text[1]||text[1]>=sizeof(name)||
               !game::CopyIn(text[0],name,text[1])||memchr(name,0,text[1]))return false;
            names[i]=name;
            if(names[i]=="asphalt"||names[i]=="gravel"||names[i]=="roadmix")continue;
            for(const auto& reference:earth::materials)if(names[i]==reference.name)references.push_back({table+i*0x170,reference.density});
        }
        densityOffset=densityField(references,[](uintptr_t at,float& v){return game::ReadAt(at,v);},matches);
        if(densityOffset<0)return false;
        for(unsigned i=0;i<count&&i<16;++i){float value=0;
            if(game::ReadAt(table+i*0x170+densityOffset,value)&&std::isfinite(value)&&value>=200&&value<=5000)density[i]=value;
        }
        return true;
    }
};
struct Native {
    uintptr_t session,tallies;
    bool view(const NativeGrain*& grains,size_t& count){
        uintptr_t span[2]{};if(!game::ReadAt(session+0x4f18,span)||span[1]<span[0]||
            (span[1]-span[0])%sizeof(NativeGrain)||(span[1]-span[0])/sizeof(NativeGrain)>65536||(!span[0]&&span[1]))return false;
        grains=reinterpret_cast<const NativeGrain*>(span[0]);count=(span[1]-span[0])/sizeof(NativeGrain);return true;
    }
    bool wait(){
        dirtytiming::Scope measured(dirtytiming::meters[DPROF_GPU_WAIT]);
        // Return value means work was pending, not success (27267753).
        reinterpret_cast<bool(*)(uintptr_t)>(image+0xe22a30)(session);
        unsigned char pending=1;return game::ReadAt(session+0x24dd8,pending)&&!pending;
    }
    bool owned(const NativeGrain& g){return reinterpret_cast<int(*)(uintptr_t,const NativeGrain*)>(image+0x10f1030)(session,&g)>=0;}
    bool canDebit(const std::array<uint32_t,16>& amounts){
        for(unsigned i=0;i<16;++i)if(amounts[i]){double value=0;
            if(!game::ReadAt(tallies+8ull*i,value)||!std::isfinite(value)||value+1e-9<amounts[i]*grainVolume)return false;}
        return true;
    }
    void retire(uint32_t slot,uint32_t material){
        reinterpret_cast<void(*)(uintptr_t,unsigned,unsigned)>(image+0x12a2400)(session+0x4a50,slot,material);
        reinterpret_cast<double*>(tallies)[material]-=grainVolume;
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
    // The catalog and ledger follow the terrain profile. Grain ownership,
    // synchronization and retirement have only been verified on 27267753.
    if(!game::B().id || strcmp(game::B().id,"48a77946f76f"))return DMAT_UNAVAILABLE;
    Catalog catalog;if(!readCatalog(catalog))return DMAT_DENSITY;
    Native native{game::Session(),catalog.tallies};
    return transfers.snapshot(native,dirtyterrain::context.site,dirtyterrain::context.lastTick,owner,boxes,n,mask,catalog.density,out,capacity,count,batch);
}
int consume(const char* owner,uint64_t batch,const uint32_t* indices,uint32_t n,DirtyMaterialCommit commit,void* context){
    dirtytiming::Scope measured(dirtytiming::meters[DPROF_MATERIAL_COMMIT]);
    int ready=dirtyterrain::current();if(ready!=DTERR_OK)return ready;
    if(!game::B().id || strcmp(game::B().id,"48a77946f76f"))return DMAT_UNAVAILABLE;
    Native native{game::Session(),dirtyterrain::context.grid.tallies};
    return transfers.consume(native,dirtyterrain::context.site,dirtyterrain::context.lastTick,owner,batch,indices,n,commit,context);
}
}
extern "C" __declspec(dllexport) const DirtyMaterialApi* DirtyLib_GetMaterialAPI(uint32_t version){
    static const DirtyMaterialApi api={sizeof(api),1,dirtymaterials::properties,dirtymaterials::snapshot,dirtymaterials::consume};
    return version==1?&api:nullptr;
}
#include "native_outlet.h"
