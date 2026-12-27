#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include "game.h"
#include "staging3.h"
namespace dirtycore {bool matchesImage(uintptr_t){return false;}}
#include "../src/site_staging3.h"
#include "../src/terrain_batch.h"
namespace dirtyvehicles {
bool currentProfile(){return !strcmp(game::B().id,game::staging3::profile.id);}
std::atomic<bool> staging{false};
std::atomic<DWORD> messageThread{GetCurrentThreadId()};
bool siteReady(){return true;}
}
static uintptr_t image=0;
namespace {
alignas(16) unsigned char memory[0x25000]{},rows[6*0x170]{};
double tallies[6]{};const char path[]="sites/materials.toml";
template<class T>void set(uintptr_t at,const T& v){memcpy((void*)at,&v,sizeof(v));}
}
namespace game {
uintptr_t Session(){return uintptr_t(memory);}uintptr_t Walker(){return 1;}
bool CopyIn(uintptr_t at,void* dest,size_t size){__try{memcpy(dest,(void*)at,size);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool CopyOut(uintptr_t at,const void* src,size_t size){memcpy((void*)at,src,size);return true;}
bool MapRect(double& x,double& z,double& xx,double& zz){x=z=0;xx=zz=2;return true;}
Build& fixture(){static Build b=[](){Build v{};v.id="48a77946f76f";v.ground=256;v.materials=16;v.tally=32;v.local_player=64;v.guest=68;v.networked=69;v.creative_tick=72;v.site_path=80;return v;}();return b;}
const Build& B(){return fixture();}
bool GroundHeight(double,double,float& y){y=3;return true;}
uintptr_t discharge=0;
uintptr_t Fn(const Code& c){return &c==&B().discharge?discharge:1;}
}
#include "../src/terrain_adapter.h"
#include "../src/native_materials.h"
// Exercise the public API with the staging pool and session offsets. The game
// calls below only change fixture storage.
void stagingIntake(const DirtyMaterialApi* api){
    using namespace dirtymaterials;
    const auto base=game::Session();
    const auto mapped=grainProfile(0x140000000,true);
#ifdef DIRTYLIB_27700264
    assert(mapped.pool==0x2d08&&mapped.pending==0x13678&&
        uintptr_t(mapped.sync)==0x140e0f450&&uintptr_t(mapped.owner)==0x1410d9700&&uintptr_t(mapped.remove)==0x1412aaf70);
#elif defined(DIRTYLIB_27678834)
    assert(mapped.pool==0x2cc8&&mapped.pending==0x13688&&
        uintptr_t(mapped.sync)==0x140e9bb50&&uintptr_t(mapped.owner)==0x1411a07c0&&uintptr_t(mapped.remove)==0x14137f1b0);
#elif defined(DIRTYLIB_27634278)
    assert(mapped.pool==0x2db8&&mapped.pending==0x14288&&
        uintptr_t(mapped.sync)==0x140e93400&&uintptr_t(mapped.owner)==0x1411a2910&&uintptr_t(mapped.remove)==0x141382830);
#elif defined(DIRTYLIB_27601761)
    assert(mapped.pool==0x4308&&mapped.pending==0x227e8&&
        uintptr_t(mapped.sync)==0x140ead800&&uintptr_t(mapped.owner)==0x141174d90&&uintptr_t(mapped.remove)==0x1413607f0);
#elif defined(DIRTYLIB_27535554)
    assert(mapped.pool==0x4ac8&&mapped.pending==0x24ea8&&
        uintptr_t(mapped.sync)==0x140f222e0&&uintptr_t(mapped.owner)==0x1411e9140&&uintptr_t(mapped.remove)==0x1413d3730);
#elif defined(DIRTYLIB_27397682)
    assert(mapped.pool==0x4b00&&mapped.pending==0x24398&&
        uintptr_t(mapped.sync)==0x140f3fcf0&&uintptr_t(mapped.owner)==0x141221130&&uintptr_t(mapped.remove)==0x1413f7e00);
#else
    assert(mapped.pool==0x4b18&&mapped.pending==0x247a8&&
        uintptr_t(mapped.sync)==0x140f50830&&uintptr_t(mapped.owner)==0x14123b4b0&&uintptr_t(mapped.remove)==0x141419700);
#endif

    static NativeGrain records[5]{};
    static int waits=0,retired=0,commits=0;
    static bool stuck=false,fail=false,claimed=false,skipCount=false;
    auto span=[&](uintptr_t begin,uintptr_t bytes){
        const auto count=bytes/sizeof(NativeGrain);
        set(base+site3::grainPool+0x4c8,begin);
        set(base+site3::grainPool+0x4d0,game::B().counted_arrays?count+(bytes%sizeof(NativeGrain)!=0):begin+bytes);
        set(base+site3::grainPool+0x4d8,game::B().counted_arrays?count:begin+bytes);
    };
    auto sync=+[](uintptr_t session){
        assert(session==game::Session());++waits;
        bool pending=memory[site3::grainPending]!=0;
        if(pending&&!stuck){memory[site3::grainPending]=0;records[0].y=.75f;}
        return pending;
    };
    auto owner=+[](uintptr_t session,const NativeGrain* g){
        assert(session==game::Session());
        return claimed||g->extra[3]?0:-1;
    };
    auto remove=+[](uintptr_t pool,uint32_t slot,uint32_t mat){
        assert(pool==game::Session()+site3::grainPool&&slot<5&&records[slot].material==mat&&records[slot].state==1);
        if(fail)return;
        records[slot].state=0;++retired;
        uint32_t available=0;
        const auto at=pool+0xc14+4*mat;
        assert(game::ReadAt(at,available)&&available);
        if(!skipCount)set(at,available-1);
    };
    stagingGrains={mapped.pool,mapped.pending,sync,owner,remove};
    DirtyMaterialBox box{0,0,0,1,1,1};DirtyLooseMaterial out[5]{};
    uint32_t count=0,ids[]={0u,1u};uint64_t batch=0;
    auto snap=[&](){return api->snapshot("Test",&box,1,(1u<<3)|(1u<<4),out,5,&count,&batch);};
    auto commit=+[](void* data){
        ++commits;
        // The caller may reuse the input buffer after preparation.
        static_cast<uint32_t*>(data)[1]=0;
        return 1;
    };
    auto take=[&](uint32_t n=2){return api->consume("Test",batch,ids,n,commit,ids);};
    assert(snap()==DMAT_UNAVAILABLE);
    dirtyvehicles::staging=true;
    assert(snap()==DMAT_OK&&!count&&!waits);
    span(uintptr_t(records),sizeof(records)-1);assert(snap()==DMAT_IO);
    span(uintptr_t(records),65537*sizeof(NativeGrain));assert(snap()==DMAT_IO);
    span(uintptr_t(records),sizeof(records));set(base+site3::grainPool+0x4d8,game::B().counted_arrays?0:uintptr_t(records));assert(snap()==DMAT_IO);
    span(uintptr_t(records),sizeof(records));
    for(auto& g:records){g.material=3;g.state=1;}
    records[1].extra[3]=0x4000000;records[2].state=3;records[3].material=4;records[4].x=2;
    memory[site3::grainPending]=1;stuck=true;
    assert(snap()==DMAT_IO&&!count&&!batch&&waits==1);
    stuck=false;
    assert(snap()==DMAT_OK&&count==2&&batch&&waits==2&&out[0].y==.75f);
    assert(out[0].material==3&&out[0].kgPerM3==1600&&out[1].material==4&&out[1].kgPerM3==1750);
    assert(snap()==DMAT_OK&&count==2&&waits==3); // Sync returns false when idle.
    claimed=true;assert(take()==DMAT_STALE);claimed=false;
    records[0].extra[2]=1;assert(take()==DMAT_STALE);records[0].extra[2]=0;
    // A fresh site's injected volume is zero even after the outlet emits grains.
    const auto asphalt=base+site3::grainCounts+3*4,gravel=base+site3::grainCounts+4*4;
    set(asphalt,3u);set(gravel,1u);
    tallies[3]=0;tallies[4]=-2*grainVolume;
    int rejects=0;
    assert(api->consume("Test",batch,ids,1,+[](void* p){++*static_cast<int*>(p);return 0;},&rejects)==DMAT_COMMIT);
    assert(rejects==1&&!retired&&records[0].state==1&&tallies[3]==0);
    set(gravel,0u);tallies[4]=100;
    assert(take()==DMAT_IO&&!commits&&!retired);
    set(gravel,1u);tallies[4]=NAN;
    assert(take()==DMAT_IO&&!commits&&!retired);
    tallies[4]=-2*grainVolume;
    memory[site3::grainPending]=1;assert(take()==DMAT_IO);memory[site3::grainPending]=0;
    dirtyterrain::context.poisoned=true;
    assert(take()==DMAT_UNAVAILABLE&&snap()==DMAT_UNAVAILABLE);
    dirtyterrain::context.poisoned=false;
    dirtyvehicles::messageThread=0;assert(take()==DMAT_UNAVAILABLE&&snap()==DMAT_UNAVAILABLE);
    dirtyvehicles::messageThread=GetCurrentThreadId();
    assert(api->consume("Test",batch,ids,2,+[](void*){return 0;},nullptr)==DMAT_COMMIT&&!retired);
    assert(take()==DMAT_OK&&commits==1&&retired==2&&!records[0].state&&!records[3].state);
    assert(tallies[3]==-grainVolume&&tallies[4]==-3*grainVolume&&records[1].state&&records[2].state&&records[4].state);
    uint32_t left=0;
    assert(game::ReadAt(asphalt,left)&&left==2&&game::ReadAt(gravel,left)&&left==0);
    assert(take()==DMAT_STALE&&snap()==DMAT_OK&&!count);
    records[0].state=1;set(asphalt,3u);fail=true;
    assert(snap()==DMAT_OK&&count==1&&take(1)==DMAT_IO&&commits==2&&retired==2);
    assert(take(1)==DMAT_STALE&&tallies[3]==-grainVolume);
    fail=false;skipCount=true;
    assert(snap()==DMAT_OK&&count==1&&take(1)==DMAT_IO&&commits==3&&retired==3);
    assert(take(1)==DMAT_STALE&&tallies[3]==-grainVolume);
    records[0].state=1;skipCount=false;
    assert(snap()==DMAT_OK&&count==1);
    set(base+69,uint8_t(1));assert(take(1)==DMAT_UNAVAILABLE&&snap()==DMAT_UNAVAILABLE);
    set(base+69,uint8_t(0));assert(take(1)==DMAT_STALE&&commits==3);
    span(0,0);
    puts("Staging3 material transfers PASS: sync, owned and stale grains, live counts, zero and negative injected volumes, rejection, retirement, replay and solo gates");
}
int main(){
    const auto base=game::Session(),ground=base+256;
    set(ground+0x9c,8u);set(ground+0xa0,8u);set(ground+0xa4,1u);
    set(base+16,uintptr_t(rows));set(base+24,uintptr_t(rows)+sizeof rows);
    set(base+32,uintptr_t(tallies));set(base+40,uintptr_t(tallies)+sizeof tallies);
    set(base+80,uintptr_t(path));set(base+88,uintptr_t(sizeof path-1));
    const char* names[]={"sand","ice","rock","asphalt","gravel","roadmix"};
    const float densities[]={1600,917,2700,2150,1750,1850};
    for(int i=0;i<6;++i){auto at=uintptr_t(rows)+i*0x170;set(at,uintptr_t(names[i]));set(at+8,uintptr_t(strlen(names[i])));set(at+0x44,densities[i]);}
    auto api=DirtyLib_GetMaterialAPI(1);assert(api&&api->size==sizeof(*api)&&api->version==1&&!DirtyLib_GetMaterialAPI(2));
    DirtyMaterialProperties p{sizeof(p)};
    assert(api->properties("asphalt",&p)==1&&p.id==3&&p.kgPerM3==2150&&p.calibrationMatches==3&&p.site&&p.grainM3==dirtymaterials::grainVolume);
    assert(api->properties("missing",&p)==DMAT_UNAVAILABLE);
    assert(api->properties("bad/name",&p)==DMAT_INVALID);
    p.size=0;assert(api->properties("asphalt",&p)==DMAT_INVALID);p.size=sizeof(p);
    set(uintptr_t(rows)+3*0x170+0x44,1600.f);set(base+72,1);
    assert(api->properties("asphalt",&p)==1&&p.kgPerM3==1600); // Actual modified target, never nominal 2400.
    for(int i=0;i<3;++i)set(uintptr_t(rows)+i*0x170+0x48,densities[i]);set(base+72,2);
    assert(api->properties("asphalt",&p)==DMAT_DENSITY); // Ambiguous field fails closed.
    for(int i=0;i<3;++i)set(uintptr_t(rows)+i*0x170+0x48,0.f);set(base+72,3);
    DirtyMaterialBox box{0,0,0,1,1,1};DirtyLooseMaterial grain{};uint32_t count=0;uint64_t batch=0;
    assert(api->snapshot("Test",&box,1,1u<<3,&grain,1,&count,&batch)==1&&!count&&batch);
    game::fixture().id="4b79ec0bbdee";
    game::fixture().terrain={0xb4,0xb8,0xbc,0xd4,0x100,0x210,0x248};
    set(ground+0x9c,0u);set(ground+0xb4,8u);set(ground+0xb8,8u);set(ground+0xbc,1u);set(base+72,4);
    assert(api->properties("asphalt",&p)==1&&p.kgPerM3==1600);
    assert(api->snapshot("Test",&box,1,1u<<3,&grain,1,&count,&batch)==DMAT_UNAVAILABLE);
    assert(api->consume("Test",batch,nullptr,0,nullptr,nullptr)==DMAT_UNAVAILABLE);
    assert(api->properties("roadmix",&p)==DMAT_OK&&p.id==5);
    game::fixture().id=game::staging3::profile.id;
    game::fixture().terrain={0x9c,0xa0,0xa4,0xbc,0xf0,0x238,0x270};
    constexpr auto stride=game::staging3::profile.material_stride;
    alignas(16) unsigned char stagingRows[6*stride]{};
    for(int i=0;i<6;++i)memcpy(stagingRows+i*stride,rows+i*0x170,0x170);
    game::fixture().material_stride=stride;
    set(base+16,uintptr_t(stagingRows));set(base+24,uintptr_t(stagingRows)+sizeof stagingRows);
    game::fixture().counted_arrays=game::staging3::profile.counted_arrays;
    if(game::B().counted_arrays){
        set(base+24,uintptr_t(6));set(base+40,uintptr_t(6));
    }
    set(ground+0x9c,8u);set(ground+0xa0,8u);set(ground+0xa4,1u);set(base+72,5);
    assert(api->properties("roadmix",&p)==DMAT_OK&&p.id==4&&p.kgPerM3==1750);
    int material=-1;
    assert(dirtyterrain::findMaterial(p.site,"roadmix",&material)==DTERR_OK&&material==4);
    assert(api->properties("asphalt",&p)==DMAT_OK&&p.id==3&&p.kgPerM3==1600);
    assert(api->snapshot("Test",&box,1,1u<<3,&grain,1,&count,&batch)==DMAT_UNAVAILABLE);
    assert(api->consume("Test",batch,nullptr,0,nullptr,nullptr)==DMAT_UNAVAILABLE);
    auto outlet=DirtyLib_GetOutletAPI(1);assert(outlet&&outlet->size==sizeof(*outlet)&&!DirtyLib_GetOutletAPI(2));
    game::fixture().emitted_ledger=112;
    set(base+112,uintptr_t(tallies));set(base+120,game::B().counted_arrays?6:uintptr_t(tallies)+sizeof tallies);
    static int grains=0,reserved=0,accepted=0;
    game::discharge=uintptr_t(+[](uintptr_t session,const dirtyoutlet::Outlet* out,int id){
        assert(session==game::Session()&&id==3&&out->surfaceHint==3&&out->position[1]==7&&out->velocity[1]==-1);
        if(grains==7)return false;
        ++grains;return true;
    });
    DirtyOutletRequest request{sizeof(request),128,p.site,1,1,4,"asphalt",nullptr,
        +[](void*,uint32_t n,double kg){assert(kg==1600*dirtymaterials::grainVolume);reserved=n;return 1;},
        +[](void*,uint32_t n,uint32_t count,double){assert(n==reserved);accepted=count;return 1;}};
    DirtyOutletReceipt receipt{sizeof(receipt)};
    game::fixture().id="4b79ec0bbdee";
    assert(dirtyoutlet::available(3));
    game::fixture().id=game::staging3::profile.id;
    assert(dirtyoutlet::available(3));
    ++request.site;assert(outlet->emit(&request,&receipt)==DMAT_STALE&&reserved==0);--request.site;
    request.x=2;assert(outlet->emit(&request,&receipt)==DMAT_INVALID&&reserved==0);request.x=1;
    assert(outlet->emit(&request,&receipt)==DMAT_OK&&reserved==96&&accepted==7&&receipt.accepted==7&&
        receipt.acceptedKg==7*(1600*dirtymaterials::grainVolume)&&!receipt.recoveryRequired);
    assert(outlet->emit(&request,&receipt)==DMAT_OK&&reserved==89&&accepted==0);
    request.settle=+[](void*,uint32_t,uint32_t,double){return 0;};
    assert(outlet->emit(&request,&receipt)==DMAT_COMMIT&&receipt.recoveryRequired);
    assert(outlet->emit(&request,&receipt)==DMAT_UNAVAILABLE);
    puts("Staging3 outlet: site, bounds, partial acceptance, shared budget and ambiguous settlement PASS");
    stagingIntake(api);
    set(base+69,uint8_t(1));assert(api->properties("asphalt",&p)==DMAT_UNAVAILABLE);set(base+69,uint8_t(0));
    dirtyvehicles::messageThread=0;assert(api->properties("asphalt",&p)==DMAT_UNAVAILABLE);
    puts("PASS public Material API: version, modified target densities, unique calibration, cache tick refresh, empty snapshot, name/size and solo-thread gates");
}
