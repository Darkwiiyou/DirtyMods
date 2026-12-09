#include "../src/features/creative_placement.h"
#include "../src/features/pipe_placement.h"
#include <cassert>
#include <cstdio>
#include <string>

namespace {
struct Site {
    unsigned char mode=0;
    int tick=498664;
    creative::Schedule queue{};
    uintptr_t trees[3]{100,200,300}, rocks[3]{100,200,300};
    uintptr_t worker=0;
    unsigned char busy=0;
    uintptr_t* slots=nullptr;
} site;
creative::Operation rows[4]{};
uintptr_t slots[4]{1,0,0,0};
int destroyed=0, requested=0, moved=0, returned=1;
bool allow=true, refuseMove=false;
std::string stockClass, requestedId;
game::Vec3 position{};
void init(creative::Operation* op) {
    for(size_t i : {size_t(8),size_t(0xf8)}) op->put(i, op->data+i+16);
}
void destroy(void*) { ++destroyed; }
void append(creative::Schedule* q,const creative::Operation* op) {
    auto at=reinterpret_cast<creative::Operation*>(q->end);
    std::memcpy(at,op,sizeof(*op));
    q->end+=sizeof(*op);
}
struct Name { const char* text; size_t size; };
const char* can(uintptr_t,int,const Name*) { return allow ? nullptr : "site full"; }
int deliver(uintptr_t,const Name* id,void* error,bool bike) {
    assert(!error && !bike);
    ++requested; requestedId.assign(id->text,id->size);
    if (returned >= 0) slots[returned]=22;
    return returned;
}
game::Build b{};
}
namespace game {
uintptr_t Session(){return reinterpret_cast<uintptr_t>(&site);}
bool OnMainThread(){return true;}
const Build& B(){return b;}
uintptr_t Fn(const Code& c){return c.rva;}
bool CopyIn(uintptr_t p,void* out,size_t n){ std::memcpy(out,reinterpret_cast<void*>(p),n);return true; }
bool CopyOut(uintptr_t p,const void* in,size_t n){ std::memcpy(reinterpret_cast<void*>(p),in,n);return true; }
int Seat(){return -1;}
size_t MachineCount(){return 4;}
uintptr_t Machine(size_t i){return slots[i];}
bool MachineClass(size_t,char* out,size_t n){return strcpy_s(out,n,stockClass.c_str())==0;}
bool MapRect(double& x0,double& z0,double& x1,double& z1) {
    x0=z0=-20; x1=z1=20; return true;
}
bool GroundHeight(double,double,float& y){y=10;return true;}
bool Place(size_t i,const Vec3& p,float heading){assert(i==1 && heading==0.5f);++moved;position=p;return !refuseMove;}
bool MachinePos(size_t,Vec3& p){p=position;return true;}
}
namespace tp { long long SiteKey(){return 123;} }
void Log(const char*,...) {}
static void testPipeOrientation() {
    for (auto size : placement::stockPipe) {
        for (float yaw : {0.f,0.6f,-0.8f,1.5707963f}) {
            placement::PipeTarget target{};
            assert(placement::fitPipe(size,{0,10,0},yaw,target));
            placement::Pipe pipe{};
            pipe.pose=target.pose; pipe.size=size;
            assert(std::abs(placement::pipeHeading(pipe.pose)-yaw)<1e-5);
            double distance=20;
            const double offset=0.45*size.length;
            game::Vec3 aboveEnd{std::sin(yaw)*offset,20,std::cos(yaw)*offset};
            assert(placement::hitPipe(pipe,aboveEnd,{0,-1,0},distance));
            game::Vec3 aboveSide{std::cos(yaw)*offset,20,-std::sin(yaw)*offset};
            distance=20;
            assert(!placement::hitPipe(pipe,aboveSide,{0,-1,0},distance));
        }
        placement::PipeTarget edge{};
        assert(!placement::fitPipe(size,{0,10,18},0,edge));
        assert(placement::fitPipe(size,{0,10,18},1.5707963f,edge));
    }
    // A pipe can roll around its own length without changing its heading.
    auto rolled=placement::upright({},0.6f);
    for (int i=0;i<3;++i) std::swap(rolled.axis[0][i],rolled.axis[1][i]);
    rolled.axis[0][1]*=-1;
    assert(std::abs(placement::pipeHeading(rolled)-0.6f)<1e-5);
    std::puts("Pipe selection, rolled heading and terrain-edge clearance passed for both sizes.");
}
int main(){
    testPipeOrientation();
    b.creative_init.rva=uintptr_t(init); b.creative_destroy.rva=uintptr_t(destroy);
    b.creative_append.rva=uintptr_t(append); b.creative_reader.rva=1;
    b.creative_schedule=offsetof(Site,queue); b.creative_tick=offsetof(Site,tick);
    b.creative_busy=offsetof(Site,busy); b.creative_rebuild=offsetof(Site,worker);
    b.trees=offsetof(Site,trees); b.rocks=offsetof(Site,rocks);
    auto first=uintptr_t(rows);
    site.queue={first,first+sizeof(rows[0]),first+sizeof(rows)}; // one authored edit already present
    const auto authoredEnd=site.queue.end;
    const game::Vec3 hit{253.6,20,185.7};
    creative::Edit edit{};
    site.busy=1;
    creative::scheduleEdit(edit,creative::Object::Tree,2,2,hit);
    assert(!edit.row && site.queue.end==authoredEnd);
    site.busy=0;
    const char* status=creative::scheduleEdit(edit,creative::Object::Tree,2,2,hit);
    assert(edit.tick==498665 && edit.row==authoredEnd && destroyed==1);
    site.tick=498665;
    creative::finishEdit(edit,status);
    assert(edit.row && destroyed==1);
    ++site.trees[1]; ++site.tick;
    creative::finishEdit(edit,status);
    assert(!edit.row && site.queue.end==authoredEnd && destroyed==2 && std::string(status)=="Tree added.");
    creative::scheduleEdit(edit,creative::Object::Rock,0,1,hit);
    site.queue.end+=sizeof(rows[0]); // another producer appended; never pop their row
    const auto other=site.queue.end;
    site.tick+=2;
    creative::finishEdit(edit,status);
    assert(!edit.row && site.queue.end==other && destroyed==3);
    assert(!creative::nextTick(INT_MAX));

    b.machines=offsetof(Site,slots);site.slots=slots;
    b.can_spawn.rva=uintptr_t(can);b.creative_deliver.rva=uintptr_t(deliver);b.place_at.rva=1;
    for(int i=0;i<int(std::size(creative::shopItems));++i){
        const std::string wanted=creative::shopItems[i].id;
        slots[1]=0;
        stockClass=wanted=="pipe_small" ? "pipe" : wanted;
        assert(std::string(creative::deliver(i,hit,0.5f))=="Shop item placed.");
        assert(requestedId==wanted && position.x==hit.x && position.z==hit.z && position.y==hit.y);
    }
    auto count=moved;
    creative::deliver(0,hit,0.5f); // station returned an existing slot
    assert(moved==count);
    slots[1]=0;stockClass="dozer";
    creative::deliver(0,hit,0.5f);
    assert(moved==count);
    slots[1]=0;allow=false;auto calls=requested;
    assert(std::string(creative::deliver(0,hit,0.5f))=="site full" && requested==calls && moved==count);
    allow=true;returned=-1;
    creative::deliver(0,hit,0.5f);
    assert(moved==count);
    returned=1;stockClass="pipe";refuseMove=true;
    assert(std::string(creative::deliver(0,hit,0.5f)).starts_with("Move refused"));
    std::puts("Simulated Creative: scheduled 2x tree, busy site, tick lifecycle, foreign rows, 9 shop items, fresh/reused slots, wrong class, refusal and delivery fallback passed.");
}
