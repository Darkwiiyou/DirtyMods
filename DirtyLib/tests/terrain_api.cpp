#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <array>
#include <cassert>
#include <chrono>
#include <algorithm>
#include <cstdio>
#include "game.h"
#include "../src/terrain_batch.h"

namespace dirtyvehicles {
bool currentProfile(){return false;}
std::atomic<DWORD> messageThread{GetCurrentThreadId()};
bool available=true;
bool siteReady(){return available;}
}
namespace {
alignas(16) unsigned char memory[2048]{},rows[2*0x170]{};
std::array<dirtyterrain::Cell,64> cells{};
constexpr uintptr_t groundOffset=256;
const char path[]="sites/bench/machinery_range.toml";
uintptr_t walker=17;
double ledger[2]{};
template<class T>void set(uintptr_t at,const T& value){memcpy(reinterpret_cast<void*>(at),&value,sizeof value);}
const dirtyterrain::Cell* readColumn(uintptr_t ground,uint32_t index){
    assert(ground==uintptr_t(memory)+groundOffset);
    return &cells.at(index);
}
void writeColumn(uintptr_t ground,const int* at,const dirtyterrain::Cell* value){
    assert(ground==uintptr_t(memory)+groundOffset&&at[1]==-1);
    assert(at[2]==(at[0]/8)*32+(at[0]%8));
    cells.at(at[0])=*value;
}
}
namespace game {
uintptr_t Session(){return reinterpret_cast<uintptr_t>(memory);}
uintptr_t Walker(){return walker;}
bool CopyIn(uintptr_t addr,void* dest,size_t size){memcpy(dest,(void*)addr,size);return true;}
bool CopyOut(uintptr_t addr,const void* src,size_t size){memcpy((void*)addr,src,size);return true;}
bool MapRect(double& x,double& z,double& x1,double& z1){x=-8;z=-2;x1=-6;z1=0;return true;}
Build& fixture(){
    static Build b=[](){
        Build v{};v.ground=groundOffset;v.materials=16;v.tally=32;v.local_player=64;
        v.guest=68;v.networked=69;v.creative_tick=72;v.site_path=80;
        return v;
    }();
    return b;
}
const Build& B(){return fixture();}
uintptr_t Fn(const Code& c){return &c==&B().cell_at?uintptr_t(readColumn):uintptr_t(writeColumn);}
}
#include "../src/terrain_adapter.h"
int main(){
    uintptr_t base=game::Session(),ground=base+groundOffset;
    set(ground+0x9c,8u);set(ground+0xa0,8u);set(ground+0xa4,1u);
    set(base+16,uintptr_t(rows));set(base+24,uintptr_t(rows)+sizeof rows);
    set(base+32,uintptr_t(ledger));set(base+40,uintptr_t(ledger)+sizeof ledger);
    set(base+80,uintptr_t(path));set(base+88,uintptr_t(sizeof path-1));
    set(uintptr_t(rows),uintptr_t("sand"));set(uintptr_t(rows)+8,uintptr_t(4));
    set(uintptr_t(rows)+0x170,uintptr_t("asphalt"));set(uintptr_t(rows)+0x178,uintptr_t(7));
    auto api=DirtyLib_GetTerrainAPI(1);DirtyTerrainGrid g;
    assert(!DirtyLib_GetTerrainAPI(9)&&api&&api->version==1&&api->size==sizeof(*api));
    assert(api->grid(&g)==DTERR_OK&&g.width==8&&g.origin_z==-2&&g.cell_size==.25);
    char name[80]{};
    assert(api->siteName(g.site,name,sizeof name)==DTERR_OK&&!strcmp(name,"machinery_range"));
    assert(api->siteName(g.site,name,3)==DTERR_INVALID);
    int32_t mat=-1;
    assert(api->material(g.site,"asphalt",&mat)==DTERR_OK&&mat==1);
    assert(api->material(g.site,"unknown",&mat)==DTERR_UNAVAILABLE);
    DirtyTerrainSample s;
    assert(api->sample(g.site,0,0,&s)==DTERR_OK&&s.top==-1);
    assert(api->sample(g.site,0,8,&s)==DTERR_INVALID);
    DirtyTerrainEdit edit{0,0,mat,32000,.1,s.revision};
    uint64_t receipt=0;double measured=0;
    assert(api->apply(g.site,&edit,1,&measured,&receipt)==DTERR_OK&&receipt&&measured>0);
    assert(api->sample(g.site,0,0,&s)==DTERR_OK&&s.packing==32000&&s.material[0]==1);
    assert(api->undo(g.site,receipt)==DTERR_OK&&api->undo(g.site,receipt)==DTERR_STALE);
    uint64_t firstReceipt=0;
    for(uint32_t k=0;k<9;++k){
        edit.x=k%8;edit.z=k/8;
        assert(api->sample(g.site,edit.x,edit.z,&s)==DTERR_OK);
        edit.revision=s.revision;
        assert(api->apply(g.site,&edit,1,&measured,&receipt)==DTERR_OK);
        if(k==0)firstReceipt=receipt;
    }
    assert(api->undo(g.site,firstReceipt)==DTERR_STALE);
    uint64_t original=g.site;
    set(base+69,uint8_t(1));assert(api->grid(&g)==DTERR_UNAVAILABLE);set(base+69,uint8_t(0));
    assert(api->grid(&g)==DTERR_OK&&g.site!=original&&api->sample(original,0,0,&s)==DTERR_STALE);
    auto current=g.site;
    set(base+72,11);assert(api->grid(&g)==DTERR_OK&&g.site==current);
    set(base+72,2);assert(api->grid(&g)==DTERR_OK&&g.site!=current);
    // Only cells under an additional occupied slab are ambiguous. Neighbouring cells
    // in the same block can still be read. The native slab is 32 by 32 at 32 bytes/cell.
    std::array<dirtyterrain::Cell,1024> upper{};
    uint32_t layer=0;uintptr_t list[]={uintptr_t(&layer),uintptr_t(&layer)+4,uintptr_t(&layer)+4};
    set(ground+0x1f8,uintptr_t(list));set(ground+0x230,uintptr_t(upper.data()));
    set(ground+0x238,uintptr_t(upper.data())+sizeof upper);
    upper[32].depth[0]=.12f;
    set(base+72,20);
    assert(api->sample(g.site,0,1,&s)==DTERR_IO&&api->sample(g.site,1,1,&s)==DTERR_OK);
    using Clock=std::chrono::steady_clock;
    std::array<double,2000> times{};
    for(int layers=0;layers<2;++layers){
        set(ground+0x1f8,layers?uintptr_t(list):uintptr_t(0));
        uint64_t checksum=0;
        for(size_t i=0;i<times.size();++i){
            set(base+72,int(22+layers*times.size()+i));
            auto start=Clock::now();
            for(uint32_t j=0;j<25;++j){
                int status=api->sample(g.site,1+j%5,1+j/5,&s);
                assert(status==DTERR_OK);
                checksum^=s.revision;
            }
            times[i]=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        }
        std::sort(times.begin(),times.end());
        std::printf("Fixture 25-cell sample, %d upper slabs: median %.2f us, p95 %.2f us (check %llu)\n",
                    layers,times[times.size()/2],times[19*times.size()/20],(unsigned long long)checksum);
    }
    // A second layout with empty legacy fields must select every staging
    // field, including the extra slabs and voxel pool.
    game::fixture().terrain={0xb4,0xb8,0xbc,0xd4,0x100,0x210,0x248};
    set(ground+0x9c,0u);set(ground+0x1f8,uintptr_t(0));set(ground+0x230,uintptr_t(0));
    set(ground+0xb4,8u);set(ground+0xb8,8u);set(ground+0xbc,1u);
    set(ground+0x210,uintptr_t(list));set(ground+0x248,uintptr_t(upper.data()));
    set(ground+0x250,uintptr_t(upper.data())+sizeof upper);
    walker=0;set(base+72,5000);assert(api->grid(&g)==DTERR_UNAVAILABLE);
    walker=99;assert(api->grid(&g)==DTERR_OK);
    current=g.site;walker=100;assert(api->grid(&g)==DTERR_OK&&g.site!=current);
    assert(api->sample(g.site,0,1,&s)==DTERR_IO&&api->sample(g.site,1,1,&s)==DTERR_OK);
    edit.x=1;edit.z=1;edit.revision=s.revision;
    assert(api->apply(g.site,&edit,1,&measured,&receipt)==DTERR_OK&&measured>0);
    assert(api->undo(g.site,receipt)==DTERR_OK);
    dirtyvehicles::messageThread=0;assert(api->grid(&g)==DTERR_UNAVAILABLE);
    std::puts("PASS public Terrain API, build-shaped grid, material names, site authorization, site name, ordered edits, bounded history and save rewind");
}
