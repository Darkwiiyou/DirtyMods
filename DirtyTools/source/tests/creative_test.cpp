#include "../src/features/tree_brush.h"
#include "../src/staging_27535554.h"
#include "../src/staging_27634278.h"
#include "../src/staging_27700264.h"
#include "../src/staging_27678834.h"
#include "../src/staging_27601761.h"
#include <cassert>
#include <cstdio>
#include <string>

namespace {
struct Site {
    uintptr_t mode=0;
    unsigned char net=0,guest=0;
    int player=0;
    int tick=498664;
    creative::Schedule queue{};
    uintptr_t trees[3]{100,200,300}, rocks[3]{100,200,300};
    uintptr_t worker=0;
    unsigned char busy=0;
    uintptr_t* slots=nullptr;
    uintptr_t classes[3]{};
    uintptr_t speciesTable[2]{};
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
bool Known(){return true;}
const Build& B(){return b;}
uintptr_t Fn(const Code& c){return c.rva;}
bool CopyIn(uintptr_t p,void* out,size_t n){ std::memcpy(out,reinterpret_cast<void*>(p),n);return true; }
bool CopyOut(uintptr_t p,const void* in,size_t n){ std::memcpy(reinterpret_cast<void*>(p),in,n);return true; }
int Seat(){return -1;}
int Owner(size_t){return 0;}
size_t MachineCount(){return 4;}
uintptr_t Machine(size_t i){return slots[i];}
bool MachineClass(size_t i,char* out,size_t n){
    // On staging4 the flags after the pointer must never be used as a length.
    Name record{stockClass.c_str(),B().class_id_cstr ? SIZE_MAX : stockClass.size()};
    Name* records[]{nullptr,&record,&record,nullptr};
    site.classes[0]=uintptr_t(records);
    site.classes[1]=site.classes[2]=B().counted_arrays ? 4 : uintptr_t(records+4);
    return ReadMachineClass(i,out,n);
}
bool MapRect(double& x0,double& z0,double& x1,double& z1) {
    x0=z0=-20; x1=z1=20; return true;
}
bool GroundHeight(double,double,float& y){y=10;return true;}
bool Place(size_t i,const Vec3& p,float heading){assert(i==1 && heading==0.5f);++moved;position=p;return !refuseMove;}
bool MachinePos(size_t,Vec3& p){p=position;return true;}
}
namespace tp { long long SiteKey(){return 123;} }
namespace mp { long long editSite(){return tp::SiteKey();} }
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
namespace {
using TreeRow=std::array<unsigned char,0x2e0>;
TreeRow grove[4]{};
void grow(size_t index,int seed,game::Vec3 root) {
    TreeRow& row=grove[index];
    float scale=1.5f;
    std::array<float,4> rotation{0,0.6f,0,0.8f};
    int body=-1;
    row={};
    std::memcpy(row.data()+4,&scale,4);
    std::memcpy(row.data()+8,&seed,4);
    std::memcpy(row.data()+0x10,&rotation,sizeof rotation);
    std::memcpy(row.data()+0xc0,&root,sizeof root);
    std::memcpy(row.data()+0x2c4,&body,4);
    row[0xe0]=1;
}
void removeTree(uintptr_t,size_t i) {
    auto n=(site.trees[1]-site.trees[0])/sizeof(TreeRow);
    assert(i<n);
    grove[i]=grove[n-1];
    site.trees[1]-=sizeof(TreeRow);
}
const char* interlock(uintptr_t,size_t){return allow ? nullptr : "set it down first";}
const char* playerInterlock(uintptr_t s,int player,int slot) {
    assert(s==game::Session() && player==site.player && slot==2);
    return interlock(s,slot);
}
void removeSlot(uintptr_t,size_t i){slots[i]=0;}
bool attached(uintptr_t,int body){assert(body==37); return !allow;}
void testTreeBrush() {
    const auto saved=b;
    const auto before=site;
    // Simulate both vector encodings, tree record sizes and native row compaction strategies.
    static unsigned char forest[420*0x300];
    for (const auto& profile : {kStaging27535554,kStaging27601761,kStaging27634278,kStaging27678834,kStaging27700264}) {
        b.tree_stride=profile.tree_stride; b.tree_root=profile.tree_root;
        b.tree_standing=profile.tree_standing; b.tree_body=profile.tree_body;
        b.counted_arrays=profile.counted_arrays;
        b.rock_held.rva=uintptr_t(attached);
        const auto stride=b.tree_stride;
        auto start=[&](size_t n) {
            auto base=uintptr_t(forest);
            site.trees[0]=base;
            site.trees[1]=b.counted_arrays?n:base+stride*n;
            site.trees[2]=b.counted_arrays?420:base+stride*420;
        };
        auto plant=[&](int i,game::Vec3 root,int body=-1,int state=1){
            auto row=forest+i*stride;
            std::memset(row,0,stride);
            float scale=1.f;
            std::memcpy(row+4,&scale,sizeof scale);
            std::memcpy(row+8,&i,sizeof i);
            std::memcpy(row+0x1c,&scale,sizeof scale);
            std::memcpy(row+b.tree_root,&root,sizeof root);
            row[b.tree_standing]=state==1;
            row[b.tree_standing+1]=state==2;
            std::memcpy(row+b.tree_body,&body,sizeof body);
        };
        auto remove=+[](uintptr_t session,size_t i){
            creative::TreeList trees;
            assert(session==game::Session() && trees.read() && i<trees.count);
            auto dst=forest+i*trees.stride;
            if (b.counted_arrays) {
                std::memmove(dst,forest+(trees.count-1)*trees.stride,trees.stride);
                --site.trees[1];
            } else {
                std::memmove(dst,dst+trees.stride,(trees.count-i-1)*trees.stride);
                site.trees[1]-=trees.stride;
            }
        };
        b.remove_tree.rva=uintptr_t(remove);
        start(6);
        plant(0,{3,60,4}); plant(1,{5.001,0,0}); plant(2,{},37);
        plant(3,{},-1,0); plant(4,{},-1,2); plant(5,{0,0,1});
        creative::TreeBrush brush;
        bool stopped;
        allow=false;
        assert(brush.scan({},5) && brush.count==2 && brush.held==1);
        assert(brush.shown[0].index==5 && brush.shown[1].index==0);
        for (float bad:{NAN,INFINITY,0.f,50.1f}) {
            assert(!brush.scan({},bad) && !brush.count && !brush.apply(stopped));
        }
        assert(!brush.scan({NAN,0,0},5));
        site.busy=1;
        assert(!brush.scan({},5));
        site.busy=0;
        assert(brush.scan({},5));
        site.net=site.guest=1; site.player=1;
        assert(!brush.apply(stopped) && !brush.scan({},5));
        site.guest=0; site.player=0;
        assert(brush.scan({},5)); // host
        plant(0,{12,0,0}); // row changed after preview
        plant(5,{0,0,1},37); // taken since preview
        assert(!brush.apply(stopped) && !stopped);
        site.net=0;
        plant(0,{3,60,4}); plant(5,{0,0,1});
        assert(brush.scan({},5) && brush.apply(stopped)==2 && !stopped);
        assert(!brush.apply(stopped)); // a preview cannot be reused
        creative::TreeList list;
        assert(list.read() && list.count==4);
        assert(brush.scan({},5) && !brush.count && brush.held==1);
        assert(brush.scan({},50) && brush.count==1); // outside tree remains
        allow=true;
        start(420);
        for (int i=0;i<420;++i) plant(i,{0,0,0});
        assert(brush.scan({},1) && brush.count==420 && brush.visible()==400);
        assert(brush.apply(stopped)==creative::TreeBrush::batch && !stopped);
        assert(list.read() && list.count==420-creative::TreeBrush::batch);
        b.remove_tree.rva=uintptr_t(+[](uintptr_t,size_t){}); // native removal did not complete
        assert(brush.scan({},1) && !brush.apply(stopped) && stopped);
        site.trees[2]=site.trees[1]-1;
        assert(!brush.scan({},1) && !brush.count);
    }
    b=saved; site=before;
    std::puts("Tree brush: five profiles, roots, attachments, logs, invalid input, role changes, stale rows and bounded batches passed.");
}
void testExistingObjects() {
    site.trees[0]=uintptr_t(grove);
    site.trees[1]=uintptr_t(grove+2);
    site.trees[2]=uintptr_t(grove+4);
    alignas(8) unsigned char speciesRow[0x138]{};
    Name oak{"oak",3};
    std::memcpy(speciesRow,&oak,sizeof oak);
    site.speciesTable[0]=uintptr_t(speciesRow);
    site.speciesTable[1]=uintptr_t(speciesRow+sizeof speciesRow);
    b.creative_species=offsetof(Site,speciesTable);
    b.remove_tree.rva=uintptr_t(removeTree);
    site.queue={uintptr_t(rows),uintptr_t(rows),uintptr_t(rows+4)};
    grow(0,52,{0,0,0});
    grow(1,91,{5,0,0});
    creative::TreeList list;
    creative::Tree selected,neighbor;
    bool found=false;
    assert(list.read() && list.nearest({.5,0,0},2,selected,found) && found && selected.seed==52);
    assert(list.at(1,neighbor,found) && found);
    assert(!list.nearest({2.5,0,0},3,selected,found));
    assert(list.at(0,selected,found));
    creative::Edit edit;
    creative::Transplant move;
    move.begin(edit,selected,neighbor.root);
    assert(!edit.row);
    game::Vec3 destination{10,0,0};
    move.begin(edit,selected,destination);
    assert(edit.row && move.session && creative::speciesKind(0)==2);
    assert(!std::memcmp(rows[0].data+0x5f4,selected.rotation.data(),16));
    assert(std::string(move.finish()).starts_with("Planting unconfirmed"));
    assert(list.read() && list.count==2);
    std::swap(grove[0],grove[1]);
    grow(2,42,destination);
    site.trees[1]+=sizeof(TreeRow);
    site.tick+=2;
    const char* status="";
    creative::finishEdit(edit,status);
    assert(!edit.row && std::string(move.finish())=="Selected tree moved.");
    size_t index;
    assert(list.read() && list.count==2 && !list.locate(selected,index) && list.locate(neighbor,index));
    assert(creative::eraseTree(selected)==creative::TreeRemoval::Refused);
    assert(creative::eraseTree(neighbor)==creative::TreeRemoval::Removed);
    assert(list.read() && list.count==1 && list.nearest(destination,.05,selected,found) && found && selected.seed==42);

    b.creative_item_interlock.rva=uintptr_t(interlock);
    b.creative_remove_slot.rva=uintptr_t(removeSlot);
    for (int item=2;item<int(std::size(creative::shopItems));++item) {
        b.player_interlock=(item%2)==0;
        b.local_player=offsetof(Site,player);
        b.creative_item_interlock.rva=b.player_interlock ? uintptr_t(playerInterlock) : uintptr_t(interlock);
        slots[1]=11; slots[2]=22; stockClass=creative::shopItems[item].id;
        creative::ShopTarget target;
        assert(creative::shopAt(2,target) && target.item==item);
        allow=false;
        assert(std::string(creative::eraseShopItem(target))=="set it down first" && slots[2]==22);
        allow=true; slots[2]=33;
        creative::eraseShopItem(target);
        assert(slots[2]==33 && slots[1]==11);
        slots[2]=22; stockClass="dozer";
        creative::eraseShopItem(target);
        assert(slots[2]==22);
        stockClass=creative::shopItems[item].id;
        assert(std::string(creative::eraseShopItem(target))=="Selected shop item deleted." && !slots[2] && slots[1]==11);
    }
    struct PipeFixture {
        uintptr_t table;
        placement::PipeSize size;
        int body;
        rocks::Pose pose;
    };
    uintptr_t methods[77]{};
    assert(b.creative_pipe_slot==57);
    b.creative_pipe_slot=76;
    methods[76]=1;
    b.creative_pipe_setter.rva=1;
    b.creative_pipe_dimensions=offsetof(PipeFixture,size);
    b.creative_pipe_body=offsetof(PipeFixture,body);
    b.creative_pipe_pose=offsetof(PipeFixture,pose);
    b.rock_held.rva=uintptr_t(attached);
    stockClass="pipe";
    for (int item=0;item<2;++item) {
        PipeFixture pipe{uintptr_t(methods),placement::stockPipe[item],37,placement::upright({},0.7f)};
        slots[2]=uintptr_t(&pipe);
        creative::ShopTarget target;
        b.creative_pipe_slot=57;
        assert(!creative::shopAt(2,target));
        b.creative_pipe_slot=76;
        assert(creative::shopAt(2,target) && target.item==item);
        assert(std::string(creative::eraseShopItem(target))=="Selected shop item deleted." && !slots[2] && slots[1]==11);
    }
    std::puts("Standing tree selection, replant, reordered roster, deletion and selected-slot shop removal passed.");
}
}
void compactRecords() {
    using namespace creative;
    Operation op{};
    init(&op);
    std::memset(op.data+0x600,0x5a,sizeof(op.data)-0x600);
    assert(op.configure(Object::Tree,1,1.5f,4,5,10,0,0,true));
    const char* name=nullptr;
    std::memcpy(&name,op.data+0xb0,sizeof name);
    assert(!std::strcmp(name,"birch"));
    auto number=[&](size_t at){ float n; std::memcpy(&n,op.data+at,4);return n; };
    assert(number(0x38)==4 && number(0x3c)==5 && number(0xb8)==1.5f);
    assert(op.configure(Object::Rock,0,2,4,5,10,0,3,true));
    assert(number(0x3c4)==3 && number(0x3d8)==1 && number(0x28c)==1);
    assert(number(0xa4)==2 && number(0xa8)==2 && number(0xac)==2);
    for(size_t i=0x600;i<sizeof(op.data);++i) assert(op.data[i]==std::byte{0x5a});
    Schedule s{0x1000,0x1c00,0x2200};
    assert(ownsTail(s,0x1600,editStride(true)) && !ownsTail(s,0x1000,editStride(true)));
    assert(!s.valid() && !s.valid(0));
    b.tree_stride=0x300; b.tree_root=0xe0; b.tree_standing=0x100;
    unsigned char forest[0x600]{};
    game::Vec3 root{1,2,3};
    std::memcpy(forest+0x3e0,&root,sizeof root);
    forest[0x400]=1;
    TreeList list{uintptr_t(forest),2}; Tree tree{}; bool standing=false;
    assert(list.at(1,tree,standing) && standing && tree.root.z==3);
    b={};
    std::puts("Compact edit boundary, species, rock, schedule tail and staging4 tree records passed.");
}

void testSimulationMode() {
    using namespace creative;
    const auto original=b;
    const auto saved=site;
    const game::Vec3 hit{8.5,0,-17.75};
    Edit edit{};
    alignas(256) unsigned char state[256]{};
    // A pointer ending in 0x40 used to reject a running site. One ending
    // in 0x00 could instead allow an edit in a non-simulating site.
    for (auto profile : {&kStaging27634278,&kStaging27678834,&kStaging27700264}) {
        b.indirect_simulation_mode=profile->indirect_simulation_mode;
        b.counted_arrays=profile->counted_arrays;
        b.compact_edits=profile->compact_edits;
        b.tree_stride=profile->tree_stride;
        b.creative_append.rva=uintptr_t(+[](Schedule* queue,const Operation* op) {
            assert(queue->end==0 && queue->capacity==1);
            std::memcpy(reinterpret_cast<void*>(queue->begin),op,editStride(true));
            ++queue->end;
        });
        site.queue={uintptr_t(rows),0,1};
        site.trees[1]=site.rocks[1]=0;
        site.trees[2]=site.rocks[2]=4;
        site.mode=0;
        scheduleEdit(edit,Object::Tree,0,1,hit);
        assert(!edit.row && !site.queue.end);
        state[0]=1;
        site.mode=uintptr_t(state);
        scheduleEdit(edit,Object::Rock,0,1,hit);
        assert(!edit.row && !site.queue.end);
        site.mode=uintptr_t(state+0x40);
        for (auto object : {Object::Tree,Object::Rock}) {
            auto status=scheduleEdit(edit,object,1,1,hit);
            assert(edit.row==uintptr_t(rows) && edit.tick==site.tick+1 && site.queue.end==1);
            site.tick+=2;
            ++(object==Object::Tree ? site.trees : site.rocks)[1];
            finishEdit(edit,status);
            assert(!edit.row && !site.queue.end);
            assert(std::string(status)==(object==Object::Tree ? "Tree added." : "Boulder added."));
        }
    }
    b=original;
    site=saved;
    destroyed=0;
    std::puts("Indirect site mode, counted tree and rock placement, and queue cleanup passed.");
}

int main(){
    compactRecords();
    b.full_dirtytools=true;
    b.networked=offsetof(Site,net); b.guest=offsetof(Site,guest); b.local_player=offsetof(Site,player);
    testPipeOrientation();
    b.creative_init.rva=uintptr_t(init); b.creative_destroy.rva=uintptr_t(destroy);
    b.creative_append.rva=uintptr_t(append); b.creative_reader.rva=1;
    b.creative_schedule=offsetof(Site,queue); b.creative_tick=offsetof(Site,tick);
    b.creative_busy=offsetof(Site,busy); b.creative_rebuild=offsetof(Site,worker);
    b.trees=offsetof(Site,trees); b.rocks=offsetof(Site,rocks);
    testSimulationMode();
    auto first=uintptr_t(rows);
    site.queue={first,first+sizeof(rows[0]),first+sizeof(rows)}; // one authored edit already present
    const auto authoredEnd=site.queue.end;
    const game::Vec3 hit{253.6,20,185.7};
    creative::Edit edit{};
    uintptr_t task=1;
    site.worker=uintptr_t(&task);
    b.indirect_rebuild=kStaging27678834.indirect_rebuild;
    assert(!creative::rebuildIdle());
    task=0;
    assert(creative::rebuildIdle());
    b.indirect_rebuild=false;
    assert(!creative::rebuildIdle());
    site.worker=0;
    site.busy=1;
    creative::scheduleEdit(edit,creative::Object::Tree,2,2,hit);
    assert(!edit.row && site.queue.end==authoredEnd);
    site.busy=0;
    site.net=site.guest=1; site.player=3;
    creative::scheduleEdit(edit,creative::Object::Tree,2,2,hit);
    assert(!edit.row && site.queue.end==authoredEnd && !destroyed);
    site.guest=0; site.player=0;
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
    b.classes=offsetof(Site,classes);
    b.can_spawn.rva=uintptr_t(can);b.creative_deliver.rva=uintptr_t(deliver);b.place_at.rva=1;
    site.guest=1; site.player=3;
    creative::deliver(0,hit,0);
    assert(requested==0 && moved==0);
    site.guest=0; site.player=0;
    creative::deliver(-1,hit,0);
    assert(requested==0 && moved==0);
    for (const auto& build : {kStaging27535554,kStaging27601761,kStaging27634278,kStaging27678834,kStaging27700264}) {
        b.counted_arrays=build.counted_arrays;
        b.class_id_cstr=build.class_id_cstr;
        stockClass="pipe";
        char id[5]{};
        assert(game::MachineClass(1,id,sizeof id) && !std::strcmp(id,"pipe"));
        assert(!game::MachineClass(1,id,4) && !game::MachineClass(0,id,sizeof id));
        assert(!game::MachineClass(4,id,sizeof id));
        for(int i=0;i<int(std::size(creative::shopItems));++i){
            const std::string wanted=creative::shopItems[i].id;
            slots[1]=0;
            stockClass=wanted=="pipe_small" ? "pipe" : wanted;
            assert(std::string(creative::deliver(i,hit,0.5f))=="Shop item placed.");
            assert(requestedId==wanted && position.x==hit.x && position.z==hit.z && position.y==hit.y);
        }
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
    b.counted_arrays=false;
    b.class_id_cstr=false;
    site.net=0;
    testTreeBrush();
    testExistingObjects();
    std::puts("Simulated Creative: scheduled 2x tree, busy site, tick lifecycle, foreign rows, 9 shop items on public, staging4 and staging5, fresh/reused slots, wrong class, refusal and delivery fallback passed.");
}
