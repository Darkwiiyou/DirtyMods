#include "../src/discharge_prototype.h"
#include <cassert>
#include <cstdio>
#include <stdexcept>
struct Journal {
    double available=1000,held=0,emitted=0;bool pending=false,deny=false,failFinish=false;
    bool reserve(unsigned n,double kg){if(deny||pending||available<n*kg)return false;pending=true;held=n*kg;available-=held;return true;}
    bool settle(unsigned n,unsigned accepted,double kg){assert(pending&&accepted<=n);if(failFinish)return false;
        emitted+=accepted*kg;available+=(n-accepted)*kg;held=0;pending=false;return true;}
    void conserved(){assert(std::abs(available+held+emitted-1000)<1e-8);}
};
struct Queue {int capacity=17,count=0,throwAfter=-1;bool throws=false;bool spawn(const float*,const float*,uint32_t){if(throws||count==throwAfter)throw std::runtime_error("native");return count<capacity?++count,true:false;}};
int main(){
    dirtydischarge::Pump pump;Journal j;Queue q;dirtydischarge::Result out;
    dirtydischarge::Request r{1,1,3,100,2400,{0,1,0},{0,0,.5f}};
    assert(pump.emit(r,q,j,out)==DMAT_OK&&out.reserved==96&&out.accepted==17&&!j.pending);j.conserved();
    q.capacity=200;assert(pump.emit(r,q,j,out)==DMAT_OK&&out.accepted==79);j.conserved();
    assert(pump.emit(r,q,j,out)==DMAT_UNAVAILABLE);++r.tick;j.deny=true;
    auto old=r;old.tick=0;assert(pump.emit(old,q,j,out)==DMAT_STALE);
    assert(pump.emit(r,q,j,out)==DMAT_COMMIT&&q.count==96);j.deny=false;
    r.position[0]=NAN;assert(pump.emit(r,q,j,out)==DMAT_INVALID);r.position[0]=0;
    q.throws=true;assert(pump.emit(r,q,j,out)==DMAT_IO&&out.recoveryRequired&&j.pending);j.conserved();
    ++r.site;assert(pump.emit(r,q,j,out)==DMAT_UNAVAILABLE); // failure cannot be replayed by changing site
    dirtydischarge::Pump second;Journal fail;fail.failFinish=true;Queue queue;
    assert(second.emit(r,queue,fail,out)==DMAT_COMMIT&&out.accepted==17&&out.recoveryRequired);fail.conserved();
    assert(second.emit(r,queue,fail,out)==DMAT_UNAVAILABLE);
    dirtydischarge::Pump empty;Queue noRoom;noRoom.capacity=0;Journal refund;
    assert(empty.emit(r,noRoom,refund,out)==DMAT_OK&&!out.accepted&&!refund.pending&&refund.available==1000);
    dirtydischarge::Pump partial;Queue partialQueue;partialQueue.throwAfter=2;Journal partialJournal;
    assert(partial.emit(r,partialQueue,partialJournal,out)==DMAT_IO&&out.accepted==2&&out.acceptedKg==2*dirtymaterials::grainVolume*r.density&&out.recoveryRequired);
    partialJournal.conserved();assert(partial.emit(r,partialQueue,partialJournal,out)==DMAT_UNAVAILABLE);
    puts("PASS discharge prototype: partial queue, global per-tick budget, zero acceptance, durable reserve/settle, exact conservation, invalid data and ambiguous failure block");
}
