#pragma once
// Exercise the registration and simulation paths against counted Format 2 records.
// Only the physics functions, removal callbacks and carrier recovery use doubles.
namespace tipperTest {
namespace t=dirtytipper;
namespace layout=dirtytipper::layout;
using t::Pose;
inline Pose upright(double x=0,double y=0,double z=0) {
    Pose p{};
    for(int i=0;i<3;++i)p.axis[i][i]=1;
    p.p[0]=x;p.p[1]=y;p.p[2]=p.p[3]=z;
    return p;
}
inline Pose pitch(double angle) {
    auto p=upright();
    p.axis[1][1]=p.axis[2][2]=float(cos(angle));
    p.axis[1][2]=float(sin(angle));p.axis[2][1]=-p.axis[1][2];
    return p;
}
constexpr unsigned railId=0x800001,binId=0x1000002,otherId=0x800003;
alignas(16) char systemData[0x300]{},rail[0x100]{},bin[0x100]{},otherRail[0x100]{};
uintptr_t bodies[]={0,uintptr_t(rail),uintptr_t(bin),uintptr_t(otherRail)};
uintptr_t table[]={std::size(bodies),0,uintptr_t(bodies)};
int added=0,removed=0,placedCount=0,dropped=0,ticks=0;
Pose railPose=upright(),binPose{},placedPose{};
struct Joint {uintptr_t* slots; LONG refs;} joint{};
inline int freed=0;
inline void destroy(uintptr_t handle) {assert(handle==uintptr_t(&joint));++freed;}
inline uintptr_t callbacks[]={0,uintptr_t(destroy)};
bool rejectJoint=false;

inline void preparePhysics() {
    writeAt(systemData,layout::manager,uintptr_t(table));
    writeAt(rail,0x80,railId);
    writeAt(bin,0x80,binId);
    writeAt(otherRail,0x80,otherId);
    layout::engine={
        +[](void*){return uintptr_t(systemData);},
        +[](Pose* out,void*,unsigned id){
            assert(id==railId || id==otherId || id==binId);
            *out=id==binId?binPose:railPose;
            return out;
        },
        +[](uintptr_t item,void*,const Pose* p){
            assert(item==machines[1]);placedPose=*p;++placedCount;
        },
        +[](void* spec,uintptr_t carrier,uintptr_t load){
            assert((carrier==uintptr_t(rail) || carrier==uintptr_t(otherRail)) && load==uintptr_t(bin) && !joint.refs);
            auto bytes=static_cast<unsigned char*>(spec);
            assert(*reinterpret_cast<uintptr_t*>(bytes)==image+layout::jointTable);
            assert(bytes[12]==1 && bytes[40]==1 && bytes[44]==1);
            for(int i:{28,96,116,160,180})assert(*reinterpret_cast<float*>(bytes+i)==1);
            joint.slots=callbacks;
            return rejectJoint?uintptr_t{}:uintptr_t(&joint);
        },
        +[](void*,uintptr_t j){assert(j==uintptr_t(&joint) && joint.refs==1);++joint.refs;++added;},
        +[](uintptr_t sys,uintptr_t* j,int count){
            assert(sys==uintptr_t(systemData)+layout::constraints && count==1);
            assert(*j==uintptr_t(&joint) && joint.refs==2);--joint.refs;++removed;
        }
    };
    t::removeTruck=t::removeBin=+[](uintptr_t,void*){assert(!joint.refs && t::pairs.empty());++dropped;};
    t::recover=+[](uintptr_t truck,void*,double* p,float){
        assert(truck==machines[0]);railPose=pitch(.8);
        for(int i=0;i<3;++i)railPose.p[i]=p[i];
    };
    t::advance=+[](void*,float){++ticks;};
}

inline void exercise() {
    static_assert(DIRTY_SERVICE_CONTROLLER==28 && DIRTY_SERVICE_TIPPER_CRADLE==31);
    const auto api=DirtyLib_GetTipperAPI(1);
    const auto vehicles=DirtyLib_GetVehicleAPI(1);
    const auto caps=DirtyLib_GetCapabilityAPI(1);
    assert(api && api->size==sizeof(*api) && api->version==1 && !DirtyLib_GetTipperAPI(2));
    auto state=[&](){
        DirtyCapability c{sizeof(c)};
        assert(caps->query(DIRTY_SERVICE_TIPPER_CRADLE,&c) && c.build==game::staging3::steamBuild);
        return c.state;
    };
    DirtyTipperCradle spec{sizeof(spec),"fleet","fixture","tray",{0,1,-2},{.05f,.04f,.07f},3};
    assert(!api->carried(0) && api->registerCradle("owner",nullptr)==-1);
    assert(api->registerCradle("owner",&spec)==-1); // No release condition.
    spec.guardCount=2;
    spec.guards[0]={"latch",{},1};
    spec.guards[1]={"slide",{},0,{0,0,2},.02f};
    assert(t::valid(spec));
    auto bad=spec;
    bad.guards[1]=bad.guards[0];assert(!t::valid(bad));
    bad=spec;bad.guardCount=DTIP_MAX_GUARDS+1;assert(!t::valid(bad));
    bad=spec;bad.seat[0]=NAN;assert(!t::valid(bad));
    bad=spec;bad.tolerance[1]=0;assert(!t::valid(bad));
    bad=spec;bad.guards[0].maxDegrees=NAN;assert(!t::valid(bad));
    bad=spec;memset(bad.cradle,'a',sizeof bad.cradle);assert(!t::valid(bad));
    bad=spec;bad.guards[0].axis=DTIP_UP+1;assert(!t::valid(bad));
    bad=spec;bad.guards[0].target[1]=1;
    assert(t::valid(bad) && t::home(bad.guards[0],pitch(-1.570796327)));
    assert(!t::home(bad.guards[0],upright()));
    // A latch that turns about Z keeps pointing forward. Watch its up axis.
    auto turned=upright();
    turned.axis[0][0]=turned.axis[1][1]=0;
    turned.axis[0][1]=1;turned.axis[1][0]=-1;
    assert(t::rigid(turned) && t::home(spec.guards[0],turned));
    bad=spec;bad.guards[0].axis=DTIP_UP;
    assert(t::valid(bad) && !t::home(bad.guards[0],turned) && t::home(bad.guards[0],upright()));
    game::staging3::siteEnabled=false;
    assert(state()==DIRTY_CAP_UNSUPPORTED && !api->registerCradle("owner",&spec));
    game::staging3::siteEnabled=true;
    assert(state()==DIRTY_CAP_REGISTER);
    // The fixture has no real game entries. Installation must fail before writing.
    assert(api->registerCradle("owner",&spec)==-2 && state()==DIRTY_CAP_CONFLICT);
    assert(!t::registry.count);
    t::registry.provider=1;
    // The original v1 record ends after the guards. Ignore everything beyond it.
    auto legacy=spec;
    legacy.size=offsetof(DirtyTipperCradle,tailgateControl);
    strcpy_s(legacy.tailgateControl,"ignored");
    assert(api->registerCradle("owner",&legacy)==1);
    --legacy.size;assert(api->registerCradle("owner",&legacy)==-1);
    assert(api->registerCradle("owner",&spec)==1 && state()==DIRTY_CAP_READY);
    assert(api->registerCradle("owner",&bad)==-2); // Different latch axis.
    bad=spec;strcpy_s(bad.tailgateControl,"gate");assert(api->registerCradle("owner",&bad)==-2);
    memset(bad.tailgateControl,'a',sizeof bad.tailgateControl);assert(!t::valid(bad));
    assert(api->registerCradle("owner",&spec)==1 && api->registerCradle("other",&spec)==-2);
    bad=spec;bad.alignmentDegrees=4;assert(api->registerCradle("owner",&bad)==-2);
    spec.seat[0]=42; // Registration copied the data.
    preparePhysics();
    auto& build=game::fixture();
    const auto saved=build;
    build.machines=0x15750;build.physics=0x2d10;
    auto world=reinterpret_cast<void*>(game::Session()+build.physics);
    auto roster=[&](){vectorAt(siteMemory.data(),build.machines,machines.data(),game::MachineCount());};
    roster();
    VehicleItem item{};
    copy(item.id,"fixture",7);copy(item.mod,"fleet",5);
    item.definition=uintptr_t(definition.data());
    vectorAt(registry.data(),stationStaging3.itemsOffset,&item,1);
    dirtyvehicles::fixtureRegistry=registry.data();
    writeAt(first.data(),0,image+site3::vehicleTable);
    writeAt(first.data(),site3::definition,item.definition);
    writeAt(second.data(),0,image+site3::tipperTable);
    writeAt(second.data(),site3::parent,uintptr_t{});
    writeAt(second.data(),layout::binAttached,uint8_t{});
    writeAt(second.data(),layout::binId,binId);
    // Three bodies, with a guard before and after the cradle. No wheels.
    char defs[3*site3::bodySpecStride]{},live[3*site3::bodyStride]{};
    auto part=[&](unsigned i,const char* name,unsigned id,Pose pose){
        auto& key=*reinterpret_cast<GameString*>(defs+i*site3::bodySpecStride);
        copy(key,name,strlen(name));
        writeAt(live,i*site3::bodyStride,id);
        writeAt(live,i*site3::bodyStride+32,pose);
    };
    auto layoutRows=[&](unsigned count){
        vectorAt(definition.data(),0x20,defs,count*site3::bodySpecStride,site3::bodySpecStride);
        vectorAt(first.data(),site3::bodies,live,count*site3::bodyStride,site3::bodyStride);
    };
    layoutRows(3);
    part(0,"slide",4,upright(0,0,2));part(1,"tray",railId,upright());part(2,"latch",7,upright());
    auto run=[&](){t::step(world,1.f/60);};
    auto load=[&](Pose pose){writeAt(second.data(),layout::binPose,pose);};
    auto check=[&](bool held){
        auto carrier=vehicles->atSlot(0),cargo=vehicles->atSlot(1);
        assert(carrier && cargo && api->carried(carrier)==(held?cargo:0));
        assert(vehicles->attachment(carrier,1)==(held?cargo:0));
        assert(vehicles->attachment(cargo,0)==(held?carrier:0));
        assert(t::pairs.size()==unsigned(held) && joint.refs==(held?2:0));
        assert(second[layout::binAttached]==int(held));
    };
    auto seat=upright(.012,1,-2);
    load(seat);
    binPose=t::compose(upright(.024,1,-2),pitch(.02));
    siteMemory[8]=1;run();siteMemory[8]=0;
    siteMemory[9]=1;run();siteMemory[9]=0;
    siteMemory[12]=1;run();siteMemory[12]=0;
    t::step(nullptr,1.f/60);
    assert(ticks==4 && !added);
    copy(item.mod,"other",5);run();copy(item.mod,"fleet",5);
    const VehicleItem duplicate[]={item,item};
    vectorAt(registry.data(),stationStaging3.itemsOffset,duplicate,2);run();vectorAt(registry.data(),stationStaging3.itemsOffset,&item,1);
    part(2,"typo",7,upright());run();part(2,"latch",7,upright());
    writeAt(first.data(),site3::bodies+16,size_t(2));run();layoutRows(3);
    writeAt(second.data(),site3::parent,uintptr_t(42));run();writeAt(second.data(),site3::parent,uintptr_t{});
    second[layout::binAttached]=1;run();second[layout::binAttached]=0;
    writeAt(bin,0x80,2u);run();writeAt(bin,0x80,binId);
    auto off=seat;off.p[1]=1.1;load(off);run();
    off=seat;off.p[2]=NAN;load(off);run();
    off=seat;off.axis[1][1]=-1;load(off);run();
    load(t::compose(seat,pitch(.2)));run();
    load(seat);
    railPose=upright(0,0,10);run();railPose=upright(); // Stale cached position.
    rejectJoint=true;run();rejectJoint=false;
    check(false);assert(!added);
    run();run();check(true);assert(added==1);
    // The seat may tip with the load. Recovery keeps the actual offset.
    auto deck=pitch(.65);
    part(0,"slide",4,t::compose(deck,upright(0,0,2)));
    part(1,"tray",railId,deck);part(2,"latch",7,deck);
    run();check(true);
    double location[]={83,4,39};
    t::relocate(machines[0],world,location,0);
    const auto expected=t::compose(railPose,binPose);
    assert(placedCount==1 && t::rigid(placedPose));
    for(int i=0;i<3;++i){
        assert(std::abs(expected.p[i]-placedPose.p[i])<1e-6);
        for(int j=0;j<3;++j)assert(std::abs(expected.axis[i][j]-placedPose.axis[i][j])<1e-6);
    }
    railPose=upright();
    part(2,"latch",7,pitch(.72));run();check(false);
    part(0,"slide",4,upright(0,0,2));part(1,"tray",railId,upright());part(2,"latch",7,upright());
    run();check(true);part(0,"slide",4,upright(0,0,2.1));run();check(false);
    part(0,"slide",4,upright(0,0,2));run();check(true);
    t::dropTruck(machines[0],world);check(false);
    run();check(true);t::dropBin(machines[1],world);check(false);
    assert(dropped==2);
    run();check(true);second[layout::binAttached]=0;run();check(false);
    run();check(true);writeAt(second.data(),site3::parent,uintptr_t(42));run();
    uintptr_t parent{};
    assert(t::pairs.empty() && !joint.refs && second[layout::binAttached]);
    assert(game::ReadAt(machines[1]+site3::parent,parent) && parent==42);
    writeAt(second.data(),site3::parent,uintptr_t{});second[layout::binAttached]=0;

    // A second mod uses its root body, a cab switch and no moving arms.
    DirtyTipperCradle other{sizeof(other),"second","flat","bed",{0,1,-2},{.1f,.1f,.1f},5,"secure"};
    assert(api->registerCradle("other",&other)==1);
    copy(item.id,"flat",4);copy(item.mod,"second",6);
    layoutRows(1);part(0,"bed",railId,upright());
    char channel[site3::controlStride]{};
    copy(*reinterpret_cast<GameString*>(channel),"secure",6);
    channel[0x41]=1;
    float toggle=0;
    vectorAt(definition.data(),site3::controls,channel,sizeof channel,sizeof channel);
    vectorAt(first.data(),site3::values,&toggle,1);
    run();check(false);toggle=NAN;run();check(false);
    toggle=1;placed=false;run();check(false); // Placement names the first mod's class.
    placed=true;run();check(true);toggle=0;run();check(false);
    assert(added==7);

    // Two carriers can reach one bin. They have independent controls and
    // must never create two joints, even when both controls are on.
    auto peer=first;
    char peerBody[site3::bodyStride]{};
    memcpy(peerBody,live,sizeof peerBody);
    writeAt(peerBody,0,otherId);
    float peerToggle=1;
    vectorAt(peer.data(),site3::bodies,peerBody,sizeof peerBody,sizeof peerBody);
    vectorAt(peer.data(),site3::values,&peerToggle,1);
    machines[2]=uintptr_t(peer.data());roster();
    toggle=1;run();check(true);
    auto a=vehicles->atSlot(0),b=vehicles->atSlot(2),cargo=vehicles->atSlot(1);
    assert(b && !api->carried(b) && added==8);
    toggle=0;run();
    assert(!api->carried(a) && api->carried(b)==cargo && vehicles->attachment(cargo,0)==b);
    assert(t::pairs.size()==1 && t::pairs[0].railId==otherId);
    peerToggle=0;run();check(false);

    // Two folding guards and a switch must all agree. A trailer appears
    // first in the roster, so the Tipper lookup must skip that child.
    DirtyTipperCradle combo=other;
    strcpy_s(combo.vehicleClass,"twin");
    combo.guardCount=2;
    combo.guards[0]={"lower",{},1};
    combo.guards[1]={"upper",{},2};
    strcpy_s(combo.tailgateControl,"secure");assert(!t::valid(combo));
    strcpy_s(combo.tailgateControl,"release_lip");
    assert(api->registerCradle("other",&combo)==1);
    copy(item.id,"twin",4);
    layoutRows(3);part(1,"lower",8,upright());part(2,"upper",9,upright());
    writeAt(peer.data(),0,image+site3::trailerTable);
    writeAt(peer.data(),site3::parent,machines[0]);
    std::swap(machines[1],machines[2]);
    const int oldSeat=seatIndex;
    seatIndex=0;
    char controls[2*sizeof channel]{};
    copy(*reinterpret_cast<GameString*>(controls),"secure",6);
    controls[0x41]=1;
    copy(*reinterpret_cast<GameString*>(controls+sizeof channel),"release_lip",11);
    writeAt(controls,sizeof channel+0xc8,2);
    float values[]={0,0,0};
    vectorAt(definition.data(),site3::controls,controls,sizeof controls,sizeof channel);
    vectorAt(first.data(),site3::values,values,std::size(values));
    auto& locked=second[layout::tailgateLocked];
    auto& press=values[2];
    second[layout::hasTailgate]=1;
    locked=1;press=1;
    run();assert(t::pairs.empty());
    values[0]=1;part(1,"lower",8,pitch(.03));run();assert(t::pairs.empty() && locked);
    part(1,"lower",8,upright());run();
    a=vehicles->atSlot(0);
    assert(vehicles->attachment(a,1)==vehicles->atSlot(1));
    assert(api->carried(a)==vehicles->atSlot(2) && !api->carried(b));
    run();assert(locked); // Already down at capture.
    auto pulse=[&](){press=0;run();press=1;run();};
    pulse();assert(!locked && api->carried(a) && !peer[layout::tailgateLocked]);
    run();run();assert(!locked); // One action even across repeated physics steps.
    pulse();assert(locked);
    seatIndex=-1;pulse();seatIndex=0;run();assert(locked);
    seatIndex=1;pulse();seatIndex=0;run();assert(locked);
    for(int slot:{0,2}){
        machineOwners[slot]=1;pulse();machineOwners[slot]=0;run();assert(locked);
    }
    second[layout::hasTailgate]=0;pulse();assert(locked);
    second[layout::hasTailgate]=1;
    locked=2;pulse();assert(locked==2);locked=1;
    writeAt(second.data(),0,image+site3::trailerTable);
    pulse();assert(locked);
    writeAt(second.data(),0,image+site3::tipperTable);
    vectorAt(definition.data(),site3::controls,controls,sizeof channel,sizeof channel);
    pulse();assert(locked && api->carried(a));
    vectorAt(definition.data(),site3::controls,controls,sizeof controls,sizeof channel);
    press=0;run();press=NAN;run();press=1;run();assert(locked);
    writeAt(controls,sizeof channel+0xc8,3);pulse();assert(locked && api->carried(a));
    writeAt(controls,sizeof channel+0xc8,2);
    pulse();assert(!locked);
    press=0;run();press=1;part(2,"upper",9,pitch(.05));run();
    assert(!locked && !api->carried(a) && vehicles->attachment(a,1)==vehicles->atSlot(1));
    pulse();assert(!locked);
    seatIndex=oldSeat;
    puts("PASS Tipper tailgate press, seat, owner, stale input, release, recovery of control and trailer isolation");
    std::swap(machines[1],machines[2]);machines[2]=0;roster();
    assert(added==10 && added==removed && freed==removed);
    build=saved;
    vectorAt(registry.data(),stationStaging3.itemsOffset,static_cast<VehicleItem*>(nullptr),0);
    writeAt(first.data(),0,uintptr_t{});
    puts("PASS Tipper APIs, guards, switches, solo checks, ownership, recovery, removal, competing carriers and trailer lookup");
}
}
