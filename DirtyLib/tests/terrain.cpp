#include "../src/terrain_batch.h"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace dirtyterrain;

struct Grid {
    uint32_t width=32,depth=32,materials=8;
    double cellArea=.0625;
    std::array<Cell,1024> cells{};
    double ledger[8]{};
    int calls=0,failAt=-1;
    bool failTally=false,nativeLedger=false,corrupt=false;
    bool read(uint32_t i,Cell& out){out=cells.at(i);return true;}
    bool store(uint32_t i,const Cell& c){
        auto& old=cells.at(i);
        if(nativeLedger){
            for(int k=0;k<4;++k){
                if(c.depth[k]!=old.depth[k]){
                    int material=(c.depth[k]>0?c.material[k]:old.material[k])&31;
                    ledger[material]+=(double(c.depth[k])-old.depth[k])*cellArea;
                }
            }
        }
        old=c;
        if(++calls==failAt){if(corrupt)old.geometry[11]^=0x80;return false;}
        return true;
    }
    bool readTally(int id,double& out){out=ledger[id];return true;}
    bool writeTally(int id,double value){
        if(failTally){failTally=false;return false;}
        ledger[id]=value;return true;
    }
};
static Grid initial;
DirtyTerrainEdit make(uint32_t x,double delta,int packing=-1){
    return {x,0,3,packing,delta,revision(initial.cells[x])};
}
template<class T> bool equalCells(const T& a,const T& b){return !memcmp(a.data(),b.data(),sizeof(a));}
int main(int argc,char** argv){
    if(argc==2){
        std::ifstream f(argv[1],std::ios::binary);
        assert(f.read(reinterpret_cast<char*>(initial.cells.data()),sizeof(initial.cells)));
        DirtyTerrainSample sample;
        assert(describe(initial.cells[0],sample)==DTERR_OK&&sample.packing==39321);
        std::puts("PASS captured Valley column layout and packing");
    }
    for(auto& cell:initial.cells){
        cell.material[0]=1;cell.depth[0]=.4f;
        for(int i=1;i<4;++i){cell.depth[i]=0;cell.material[i]=0xc0;}
        cell.geometry[10]=0xaa;cell.geometry[11]=0x77;
    }
    DirtyTerrainEdit edits[]={make(0,.095,32768),make(0,.012,65535),make(1,.15,45000)};
    Plan p{};
    for(bool native:{false,true}){
        Grid g=initial;g.nativeLedger=native;
        assert(prepare(g,edits,3,p)==DTERR_OK&&execute(g,p,false)==DTERR_OK);
        DirtyTerrainSample out;
        assert(describe(g.cells[0],out)==DTERR_OK&&out.top==1&&out.material[1]==3&&out.packing==65535);
        double measured=p.steps[0].volume+p.steps[1].volume+p.steps[2].volume;
        assert(std::abs(measured-(.095+.012+.15)*.0625)<1e-8&&g.ledger[3]==measured);
        assert(g.cells[0].geometry[10]==0xaa&&g.cells[0].geometry[11]==0x77&&g.cells[0].material[1]==0xc3);
        auto done=g.cells;
        g.ledger[3]++;
        assert(execute(g,p,true)==DTERR_STALE&&equalCells(done,g.cells));g.ledger[3]--;
        g.ledger[3]=measured;
        g.cells[1].geometry[2]^=3;
        assert(execute(g,p,true)==DTERR_STALE);g.cells[1]=done[1];
        DirtyTerrainEdit remove={1,0,3,-1,-.5,revision(g.cells[1])};Plan q{};
        assert(prepare(g,&remove,1,q)==DTERR_OK&&execute(g,q,false)==DTERR_OK);
        assert(g.cells[1].depth[0]==.4f&&g.cells[1].depth[1]==0&&q.steps[0].volume==-.0625*done[1].depth[1]);
        assert(execute(g,q,true)==DTERR_OK);
        assert(execute(g,p,true)==DTERR_OK&&g.ledger[3]==0&&equalCells(initial.cells,g.cells));
    }
    for(int k=1;k<=3;++k){
        Grid g=initial;g.failAt=k;
        assert(prepare(g,edits,3,p)==DTERR_OK&&execute(g,p,false)==DTERR_IO);
        assert(g.ledger[3]==0&&equalCells(initial.cells,g.cells));
    }
    Grid g=initial;g.failTally=true;
    assert(prepare(g,edits,3,p)==DTERR_OK&&execute(g,p,false)==DTERR_IO);
    assert(g.ledger[3]==0&&equalCells(initial.cells,g.cells));
    g=initial;g.corrupt=true;g.failAt=2;
    assert(prepare(g,edits,3,p)==DTERR_OK&&execute(g,p,false)==DTERR_ROLLBACK_FAILED);
    g=initial;
    for(auto bad:{make(0,2),make(0,NAN),make(0,.1,65536),make(0,-1,0)}){
        assert(prepare(g,&bad,1,p)!=DTERR_OK&&g.calls==0);
    }
    auto stale=make(0,.1);stale.revision++;
    assert(prepare(g,&stale,1,p)==DTERR_STALE);
    auto outside=make(0,.1);outside.z=32;
    assert(prepare(g,&outside,1,p)==DTERR_INVALID);
    assert(prepare(g,edits,DTERR_MAX_EDITS+1,p)==DTERR_INVALID);
    std::puts("PASS bounded edits, signed measured volume, active/native tallies, clamped removal, repeated cells, protected flags, conditional undo, partial failure rollback and guarded failure");
}
