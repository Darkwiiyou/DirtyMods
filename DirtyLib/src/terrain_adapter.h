#pragma once
#include "terrain_batch.h"
#include "terrain_column.h"
#include "game.h"

namespace dirtyterrain {
struct NativeGrid {
    using ReadColumn=const Cell* (*)(uintptr_t,uint32_t);
    using WriteColumn=void (*)(uintptr_t,const int*,const Cell*);
    uintptr_t session{},ground{},levels{},tallies{},table{};
    uint32_t width{},depth{},blockWidth{},materials{};
    double x{},z{},cellArea{};
    ReadColumn reader{};
    WriteColumn writer{};
    bool open(){
        const auto& build=game::B();
        session=game::Session();ground=session+build.ground;
        uintptr_t rows[2]{},ledger[2]{};
        double x1,z1;
        const auto& fields=build.terrain;
        if(!game::MapRect(x,z,x1,z1)||!game::ReadAt(ground+fields.width,width)||!game::ReadAt(ground+fields.depth,depth)||
           !width||!depth||width>16384||depth>16384||!game::ReadAt(ground+fields.blocks_per_row,blockWidth)||
           blockWidth!=(width+31)/32||!game::ReadAt(ground+fields.levels,levels)||
           !game::ReadArray(build.materials,rows,build.material_stride)||!game::ReadArray(build.tally,ledger,8)||
           !rows[0]||rows[1]<=rows[0]||(rows[1]-rows[0])%build.material_stride||
           !ledger[0]||ledger[1]<=ledger[0]||(ledger[1]-ledger[0])%8)return false;
        const double dx=(x1-x)/width,dz=(z1-z)/depth;
        if(!std::isfinite(dx)||!std::isfinite(dz)||std::abs(dx-.25)>1e-6||std::abs(dz-.25)>1e-6)return false;
        cellArea=dx*dz;table=rows[0];tallies=ledger[0];
        materials=uint32_t(std::min({uintptr_t(32),(rows[1]-table)/build.material_stride,(ledger[1]-tallies)/8}));
        reader=reinterpret_cast<ReadColumn>(game::Fn(build.cell_at));
        writer=reinterpret_cast<WriteColumn>(game::Fn(build.put_cell));
        return materials&&reader&&writer;
    }
    bool read(uint32_t cell,Cell& c)const{
        if(cell>=width*depth||!plainColumn(ground,levels,width,blockWidth,cell))return false;
        __try{
            const Cell* column=reader(ground,cell);
            if(!column)return false;
            c=*column;
            return true;
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    bool store(uint32_t cell,const Cell& c)const{
        const int index[]={int(cell),-1,int((cell/width%32)*32+(cell%width)%32)};
        __try{writer(ground,index,&c);return true;}
        __except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    bool readTally(int id,double& out)const{return game::ReadAt(tallies+8ull*id,out);}
    bool writeTally(int id,double value)const{return game::WriteAt(tallies+8ull*id,value);}
};

struct History {
    std::array<Plan,8> entries{};
    uint64_t serial=0;
    void clear(){for(auto& entry:entries)entry.receipt=0;}
    uint64_t remember(const Plan& plan){
        if(++serial==0)++serial;
        auto& entry=entries[serial%entries.size()];
        entry=plan;entry.receipt=serial;return serial;
    }
    Plan* find(uint64_t id){
        auto& p=entries[id%entries.size()];
        return id&&p.receipt==id?&p:nullptr;
    }
};
struct Context {
    NativeGrid grid;
    History history;
    uint64_t site=0;
    uintptr_t path=0,walker=0;
    std::array<char,1024> sitePath{};
    int lastTick=-1;
    bool poisoned=false;
};
inline Context context;
int current(uint64_t expected=0){
    if(GetCurrentThreadId()!=dirtyvehicles::messageThread.load())return DTERR_UNAVAILABLE;
    if(!dirtyvehicles::siteReady()){context.lastTick=-1;return DTERR_UNAVAILABLE;}
    int player=-1,tick=-1;unsigned char network=1,guest=1;
    if(!game::Read(game::B().local_player,player)||player!=0||
       !game::Read(game::B().networked,network)||network||
       !game::Read(game::B().guest,guest)||guest||
       !game::Read(game::B().creative_tick,tick)||tick<0){context.lastTick=-1;return DTERR_UNAVAILABLE;}
    uintptr_t path[2]{};
    if(!game::Read(game::B().site_path,path)||!path[0]||!path[1]||path[1]>=context.sitePath.size())return DTERR_UNAVAILABLE;
    auto walker=game::Walker();
    if(!walker){context.lastTick=-1;return DTERR_UNAVAILABLE;}
    if(!context.site||walker!=context.walker||path[0]!=context.path||game::Session()!=context.grid.session||tick!=context.lastTick){
        NativeGrid fresh;
        if(!fresh.open())return DTERR_UNAVAILABLE;
        std::array<char,1024> sitePath{};
        if(!game::CopyIn(path[0],sitePath.data(),path[1])||std::memchr(sitePath.data(),0,path[1]))return DTERR_UNAVAILABLE;
        if(!context.site||context.lastTick<0||sitePath!=context.sitePath||walker!=context.walker||fresh.session!=context.grid.session||tick<context.lastTick||
           fresh.table!=context.grid.table||fresh.tallies!=context.grid.tallies||fresh.x!=context.grid.x||
           fresh.z!=context.grid.z||fresh.width!=context.grid.width||fresh.depth!=context.grid.depth){
            if(++context.site==0)++context.site;
            context.history.clear();context.poisoned=false;
        }
        context.grid=fresh;context.path=path[0];context.sitePath=sitePath;context.walker=walker;context.lastTick=tick;
    }
    return expected&&expected!=context.site?DTERR_STALE:DTERR_OK;
}
int siteName(uint64_t site,char* out,uint32_t capacity){
    if(!site||!out||!capacity)return DTERR_INVALID;
    int status=current(site);if(status!=DTERR_OK)return status;
    char path[1024];
    uintptr_t parts[2]{};
    if(!game::Read(game::B().site_path,parts)||parts[1]<=5||parts[1]>=sizeof(path)||
       !game::CopyIn(parts[0],path,parts[1]))return DTERR_IO;
    auto end=path+parts[1]-5;
    if(memchr(path,0,parts[1])||memcmp(end,".toml",5))return DTERR_UNAVAILABLE;
    auto begin=end;
    while(begin>path&&begin[-1]!='/'&&begin[-1]!='\\')--begin;
    const size_t len=size_t(end-begin);
    if(!len||len>=capacity)return DTERR_INVALID;
    memcpy(out,begin,len);out[len]=0;
    return DTERR_OK;
}
int gridInfo(DirtyTerrainGrid* out){
    if(!out)return DTERR_INVALID;
    int status=current();if(status!=DTERR_OK)return status;
    const auto& g=context.grid;*out={context.site,g.x,g.z,std::sqrt(g.cellArea),g.width,g.depth};
    return DTERR_OK;
}
int findMaterial(uint64_t site,const char* name,int32_t* out){
    if(!site||!name||!out)return DTERR_INVALID;
    size_t n=strnlen_s(name,128);
    if(dirtyvehicles::currentProfile() && n==7 && !memcmp(name,"roadmix",7)){name="gravel";n=6;}
    if(n==0||n==128)return DTERR_INVALID;
    int status=current(site);if(status!=DTERR_OK)return status;
    const auto& g=context.grid;
    for(uint32_t i=0;i<g.materials;++i){
        uintptr_t entry[2]{};
        if(!game::ReadAt(g.table+game::B().material_stride*i,entry))return DTERR_IO;
        if(entry[1]==n){
            char text[128]{};
            if(!game::CopyIn(entry[0],text,n))return DTERR_IO;
            if(!memcmp(name,text,n)){*out=int32_t(i);return DTERR_OK;}
        }
    }
    return DTERR_UNAVAILABLE;
}
int sample(uint64_t site,uint32_t x,uint32_t z,DirtyTerrainSample* out){
    if(!site||!out)return DTERR_INVALID;
    int status=current(site);if(status!=DTERR_OK)return status;
    const auto& g=context.grid;Cell c;
    if(x>=g.width||z>=g.depth)return DTERR_INVALID;
    if(!g.read(z*g.width+x,c))return DTERR_IO;
    return describe(c,*out);
}
int apply(uint64_t site,const DirtyTerrainEdit* edits,uint32_t count,double* measured,uint64_t* receipt){
    if(!site||!edits||!count||count>DTERR_MAX_EDITS||!measured||!receipt)return DTERR_INVALID;
    int status=current(site);if(status!=DTERR_OK)return status;
    if(context.poisoned)return DTERR_ROLLBACK_FAILED;
    Plan plan{};
    status=prepare(context.grid,edits,count,plan);
    if(status!=DTERR_OK)return status;
    status=execute(context.grid,plan,false);
    if(status==DTERR_ROLLBACK_FAILED)context.poisoned=true;
    if(status!=DTERR_OK)return status;
    for(uint32_t i=0;i<count;++i)measured[i]=plan.steps[i].volume;
    *receipt=context.history.remember(plan);
    return DTERR_OK;
}
int undo(uint64_t site,uint64_t receipt){
    if(!site||!receipt)return DTERR_INVALID;
    int status=current(site);if(status!=DTERR_OK)return status;
    if(context.poisoned)return DTERR_ROLLBACK_FAILED;
    auto* plan=context.history.find(receipt);
    if(!plan)return DTERR_STALE;
    status=execute(context.grid,*plan,true);
    if(status==DTERR_ROLLBACK_FAILED)context.poisoned=true;
    if(status==DTERR_OK)plan->receipt=0;
    return status;
}
}
extern "C" __declspec(dllexport) const DirtyTerrainApi* DirtyLib_GetTerrainAPI(uint32_t version){
    static const DirtyTerrainApi api={sizeof(DirtyTerrainApi),1,dirtyterrain::gridInfo,dirtyterrain::findMaterial,
                                    dirtyterrain::sample,dirtyterrain::apply,dirtyterrain::undo,dirtyterrain::siteName};
    return version==1?&api:nullptr;
}
