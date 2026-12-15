#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include "game.h"
#include "../src/terrain_batch.h"
namespace dirtyvehicles {
bool currentProfile(){return !strcmp(game::B().id,"2d4db417ddf2");}
std::atomic<DWORD> messageThread{GetCurrentThreadId()};
bool siteReady(){return true;}
}
static uintptr_t image=0;
namespace {
alignas(16) unsigned char memory[0x5000]{},rows[6*0x170]{};
double tallies[6]{};const char path[]="sites/materials.toml";
template<class T>void set(uintptr_t at,const T& v){memcpy((void*)at,&v,sizeof(v));}
}
namespace game {
uintptr_t Session(){return uintptr_t(memory);}uintptr_t Walker(){return 1;}
bool CopyIn(uintptr_t at,void* dest,size_t size){memcpy(dest,(void*)at,size);return true;}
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
    game::fixture().id="2d4db417ddf2";
    game::fixture().terrain={0x9c,0xa0,0xa4,0xbc,0xf0,0x238,0x270};
    set(ground+0x9c,8u);set(ground+0xa0,8u);set(ground+0xa4,1u);set(base+72,5);
    assert(api->properties("roadmix",&p)==DMAT_OK&&p.id==4&&p.kgPerM3==1750);
    int material=-1;
    assert(dirtyterrain::findMaterial(p.site,"roadmix",&material)==DTERR_OK&&material==4);
    assert(api->properties("asphalt",&p)==DMAT_OK&&p.id==3&&p.kgPerM3==1600);
    assert(api->snapshot("Test",&box,1,1u<<3,&grain,1,&count,&batch)==DMAT_UNAVAILABLE);
    assert(api->consume("Test",batch,nullptr,0,nullptr,nullptr)==DMAT_UNAVAILABLE);
    auto outlet=DirtyLib_GetOutletAPI(1);assert(outlet&&outlet->size==sizeof(*outlet)&&!DirtyLib_GetOutletAPI(2));
    game::fixture().emitted_ledger=112;
    set(base+112,uintptr_t(tallies));set(base+120,uintptr_t(tallies)+sizeof tallies);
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
    game::fixture().id="2d4db417ddf2";
    assert(dirtyoutlet::available(3));
    ++request.site;assert(outlet->emit(&request,&receipt)==DMAT_STALE&&reserved==0);--request.site;
    request.x=2;assert(outlet->emit(&request,&receipt)==DMAT_INVALID&&reserved==0);request.x=1;
    assert(outlet->emit(&request,&receipt)==DMAT_OK&&reserved==96&&accepted==7&&receipt.accepted==7&&
        receipt.acceptedKg==7*(1600*dirtymaterials::grainVolume)&&!receipt.recoveryRequired);
    assert(outlet->emit(&request,&receipt)==DMAT_OK&&reserved==89&&accepted==0);
    request.settle=+[](void*,uint32_t,uint32_t,double){return 0;};
    assert(outlet->emit(&request,&receipt)==DMAT_COMMIT&&receipt.recoveryRequired);
    assert(outlet->emit(&request,&receipt)==DMAT_UNAVAILABLE);
    puts("27397682 outlet: site, bounds, partial acceptance, shared budget and ambiguous settlement PASS");
    set(base+69,uint8_t(1));assert(api->properties("asphalt",&p)==DMAT_UNAVAILABLE);set(base+69,uint8_t(0));
    dirtyvehicles::messageThread=0;assert(api->properties("asphalt",&p)==DMAT_UNAVAILABLE);
    puts("PASS public Material API: version, modified target densities, unique calibration, cache tick refresh, empty snapshot, name/size and solo-thread gates");
}
