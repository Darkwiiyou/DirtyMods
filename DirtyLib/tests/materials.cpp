#include "../src/material_transfer.h"
#include <cassert>
#include <cstdio>
#include <stdexcept>
using namespace dirtymaterials;
struct Backend {
    std::vector<NativeGrain> grains;
    std::array<double,16> tally{};
    int waits=0,retired=0,failAt=-1;bool waitOK=true,viewOK=true;
    bool view(const NativeGrain*& p,size_t& n){p=grains.data();n=grains.size();return viewOK;}
    bool wait(){++waits;return waitOK;}
    bool owned(const NativeGrain& g){return g.extra[0]!=0;}
    bool canDebit(const std::array<uint32_t,16>& d){for(int i=0;i<16;++i)if(tally[i]+1e-9<d[i]*grainVolume)return false;return true;}
    void retire(uint32_t i,uint32_t mat){if(retired==failAt)throw std::runtime_error("native failure");assert(grains[i].state==1);grains[i].state=0;tally[mat]-=grainVolume;++retired;}
};
int commit(void* p){++*static_cast<int*>(p);return 1;}
int reject(void* p){++*static_cast<int*>(p);return 0;}
int main(){
    Transfer transfer;Backend backend;backend.tally.fill(10);
    for(int i=0;i<6;++i){NativeGrain g{};g.x=float(i);g.state=1;g.material=4;backend.grains.push_back(g);}
    backend.grains[1].extra[0]=1;backend.grains[2].state=0;backend.grains[3].material=7;
    DirtyMaterialBox boxes[2]={{-1,-1,-1,9,1,1},{-1,-1,-1,9,1,1}};
    std::array<double,16> densities{};densities[4]=2150;
    DirtyLooseMaterial out[8]{};uint32_t count=0;uint64_t batch=0;int commits=0;
    auto snap=[&](unsigned cap=8){return transfer.snapshot(backend,2,3,"Fixture",boxes,2,1u<<4,densities,out,cap,&count,&batch);};
    assert(snap()==1&&count==3&&backend.waits==1&&out[0].kgPerM3==2150&&out[0].volumeM3==grainVolume);
    uint32_t ids[2]={0,1};const auto firstBatch=batch;
    assert(transfer.consume(backend,2,4,"Fixture",batch,ids,2,commit,&commits)==DMAT_STALE);
    assert(transfer.consume(backend,3,3,"Fixture",batch,ids,2,commit,&commits)==DMAT_STALE);
    assert(transfer.consume(backend,2,3,"Other",batch,ids,2,commit,&commits)==DMAT_STALE);
    assert(!commits&&!backend.retired);
    ids[1]=0;assert(transfer.consume(backend,2,3,"Fixture",batch,ids,2,commit,&commits)==DMAT_INVALID);ids[1]=1;
    backend.grains[0].velocity[0]=1;
    assert(transfer.consume(backend,2,3,"Fixture",batch,ids,2,commit,&commits)==DMAT_STALE);backend.grains[0].velocity[0]=0;
    backend.grains[0].extra[0]=1;
    assert(transfer.consume(backend,2,3,"Fixture",batch,ids,2,commit,&commits)==DMAT_STALE);backend.grains[0].extra[0]=0;
    assert(transfer.consume(backend,2,3,"Fixture",batch,ids,2,reject,&commits)==DMAT_COMMIT&&commits==1&&!backend.retired);
    backend.tally[4]=0;
    assert(transfer.consume(backend,2,3,"Fixture",batch,ids,2,commit,&commits)==DMAT_IO&&commits==1);
    backend.tally[4]=10;
    assert(transfer.consume(backend,2,3,"Fixture",batch,ids,2,commit,&commits)==1&&commits==2&&backend.retired==2);
    assert(std::abs(backend.tally[4]-(10-2*grainVolume))<1e-9);
    assert(transfer.consume(backend,2,3,"Fixture",batch,ids,2,commit,&commits)==DMAT_STALE);
    assert(snap()==1&&count==1&&batch!=firstBatch);
    const auto oldBatch=batch;assert(snap()==1);
    assert(transfer.consume(backend,2,3,"Fixture",oldBatch,ids,1,commit,&commits)==DMAT_STALE);
    backend.waitOK=false;assert(snap()==DMAT_IO);backend.waitOK=true;
    densities[4]=NAN;assert(snap()==DMAT_DENSITY);densities[4]=2150;
    boxes[0].maxX=INFINITY;assert(snap()==DMAT_INVALID);boxes[0].maxX=9;
    // Bounded pages rotate past grains the client cannot accept.
    backend.grains[0].state=backend.grains[4].state=1;
    assert(snap(1)==1);float a=out[0].x;assert(snap(1)==1&&out[0].x!=a);
    assert(snap()==1&&count==3);
    struct Reentrant {Transfer& t;Backend& b;uint64_t batch;uint32_t index=0;};
    Reentrant re{transfer,backend,batch};
    auto reenter=[](void* p){auto& r=*static_cast<Reentrant*>(p);int c=0;
        assert(r.t.consume(r.b,2,3,"Fixture",r.batch,&r.index,1,commit,&c)==DMAT_UNAVAILABLE&&!c);return 1;};
    assert(transfer.consume(backend,2,3,"Fixture",batch,ids,1,reenter,&re)==1);
    assert(snap()==1&&count==2);backend.failAt=backend.retired+1;
    assert(transfer.consume(backend,2,3,"Fixture",batch,ids,2,commit,&commits)==DMAT_IO);
    assert(transfer.consume(backend,2,3,"Fixture",batch,ids,2,commit,&commits)==DMAT_STALE);
    boxes[0]=boxes[1]={90,90,90,91,91,91};int waits=backend.waits;
    assert(snap()==1&&!count&&backend.waits==waits);
    unsigned matches=0;std::vector<std::pair<uintptr_t,double>> refs{{0x1000,1600},{0x2000,917},{0x3000,2700}};
    bool tie=false;
    auto read=[&](uintptr_t at,float& value){value=0;for(const auto& r:refs)if(at==r.first+0x44||(tie&&at==r.first+0x48))value=float(r.second);return true;};
    assert(densityField(refs,read,matches)==0x44&&matches==3);tie=true;
    assert(densityField(refs,read,matches)==-1);tie=false;refs.pop_back();assert(densityField(refs,read,matches)==-1);
    puts("PASS material transfers: density calibration, donor ownership, overlaps, bounded fairness, stale samples/site/tick/owner, commit failure, tally preflight, reentrancy and partial-retirement replay rejection");
}
