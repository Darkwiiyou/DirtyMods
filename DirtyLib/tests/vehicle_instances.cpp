// Exercise the exported C table and the production control reader on native-shaped
// machine/definition/roster storage. The two engine function calls use test doubles.
#define DIRTYLIB_VEHICLE_FIXTURE
#include "../src/station.cpp"
#include <array>
#include <cassert>

namespace {
std::vector<char> siteMemory(0x20000),first(0x2500),second(0x2500),replacement(0x1200);
std::vector<char> definition(0x1100),control(0xb0),registry(0x50);
std::array<char,128> body{};
std::array<float,2> loads{1200,2400};
std::array<uint8_t,2> contacts{1,0};
std::array<uintptr_t,3> machines{};
std::array<double,3> zPosition{};
int seatIndex=1;
std::array<int,3> machineOwners{};
uintptr_t walker=44;
bool placed=false;
const char* names[]={"first","second","third"};
template<class T> void writeAt(char* dest,size_t offset,T value){memcpy(dest+offset,&value,sizeof value);}
template<class T> void vectorAt(char* dest,size_t offset,T* first,size_t n,size_t stride=sizeof(T)){
    if(game::B().counted_arrays){
        const auto bytes=n*sizeof(T);
        const auto count=bytes/stride;
        // A partial record is deliberately invalid in both layouts.
        writeAt(dest,offset,Counted<T>{first,count+(bytes%stride!=0),count});
        return;
    }
    Vector<T> span{first,first+n,first+n};writeAt(dest,offset,span);
}
void initializeBody(std::vector<char>& data) {
    writeAt(data.data(),0x1048,definition.data());
    vectorAt(data.data(),0x1058,body.data(),body.size());
    vectorAt(data.data(),0x128,loads.data(),loads.size());
    vectorAt(data.data(),0x418,contacts.data(),contacts.size());
}
namespace dirtyvehicles {
void fixtureBodyPose(GradePose* pose,const uintptr_t* host,int bodyIndex) {
    assert(host[2]==uintptr_t(siteMemory.data())+0x49e0 && bodyIndex==0);
    pose->position[2]=host[1]==machines[0]?14:21;
    pose->up[1]=pose->right[0]=pose->forward[2]=1;
}
}
}

namespace game {
Build& fixture(){
    static Build b=[](){Build v{};v.id="48a77946f76f";v.networked=8;v.guest=9;v.local_player=12;
        v.site_path=16;v.creative_tick=32;return v;}();
    return b;
}
const Build& B(){return fixture();}
bool Known(){return true;}
void Update(){}
bool OnMainThread(){return true;}
uintptr_t Session(){return uintptr_t(siteMemory.data());}
uintptr_t Walker(){return walker;}
bool CopyIn(uintptr_t addr,void* dest,size_t n){
    __try{memcpy(dest,reinterpret_cast<const void*>(addr),n);return true;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool CopyOut(uintptr_t addr,const void* src,size_t n){return CopyIn(uintptr_t(src),reinterpret_cast<void*>(addr),n);}
size_t MachineCount(){return machines[2]?3:2;}
uintptr_t Machine(size_t i){return i<MachineCount()?machines[i]:0;}
bool MachineName(size_t i,char* out,size_t n){return i<MachineCount() && !strcpy_s(out,n,names[i]);}
bool MachineClass(size_t i,char* out,size_t n){
    if(i>=MachineCount())return false;
    return !strcpy_s(out,n,placed?"":machines[i]==uintptr_t(replacement.data())?"stock_hauler":"fixture");
}
bool MachinePos(size_t i,Vec3& p){if(i>=MachineCount())return false;p={0.,2.,zPosition[i]};return true;}
int Seat(){return seatIndex;}
int Owner(size_t i){return i<machineOwners.size()?machineOwners[i]:-1;}
bool materialGrid=false;
bool MapRect(double& x,double& z,double& xx,double& zz){x=z=0;xx=zz=2;return materialGrid;}
bool GroundHeight(double,double,float&){return false;}
uintptr_t Fn(const Code& c){return materialGrid&&(&c==&B().cell_at||&c==&B().put_cell)?1:0;}
}

#ifdef DIRTYLIB_27634278
#include "tipper_27634278.hpp"
#endif

int main(){
    auto api=DirtyLib_GetVehicleAPI(1);
    auto diagnostics=DirtyLib_GetDiagnosticsAPI(1);
    assert(diagnostics&&diagnostics->size==sizeof(*diagnostics)&&!DirtyLib_GetDiagnosticsAPI(2));
    DirtyTiming timing{sizeof(timing)};
    assert(diagnostics->timing(DPROF_PAYLOAD,&timing)==1&&diagnostics->timing(DPROF_PHASE_COUNT,&timing)==-1);
    DirtyWheelMotion wheelMotion{sizeof(wheelMotion)};
    assert(diagnostics->wheelMotion(0,0,&wheelMotion)==0);
    wheelMotion.size=0;assert(diagnostics->wheelMotion(0,0,&wheelMotion)==-1);
    assert(api && api->size==sizeof(*api) && !DirtyLib_GetVehicleAPI(2));
    assert(api->enumerate(nullptr,0)==-1 && !api->atSlot(0));

    static std::vector<char> gameImage(0x1ba0b00);
    image=uintptr_t(gameImage.data());
    writeAt(gameImage.data(),0x1ba0a80,image+0x19c5c0);
    dirtyvehicles::messageThread=GetCurrentThreadId();nativeReady=true;
    char path[]="sites/fixture.toml";
    writeAt(siteMemory.data(),16,&path[0]);writeAt(siteMemory.data(),24,strlen(path));
    auto tick=[](int n){writeAt(siteMemory.data(),32,n);};tick(10);
    machines={uintptr_t(first.data()),uintptr_t(second.data())};
    GameString type{},axis{};
    copy(type,"fixture",7);copy(axis,"hydraulic",9);
    GameString* types[]={&type,&type};
    vectorAt(siteMemory.data(),0x15750,machines.data(),2);
    vectorAt(siteMemory.data(),0x15768,types,2);
    initializeBody(first);initializeBody(second);initializeBody(replacement);
    writeAt(second.data(),0xfc8,machines[0]);
    writeAt(control.data(),0,axis);
    vectorAt(definition.data(),0x520,control.data(),control.size());
    VehicleItem item{type,{},{},uintptr_t(definition.data()),0};
    vectorAt(registry.data(),0x18,&item,1);dirtyvehicles::fixtureRegistry=registry.data();

    DirtyVehicleInfo rows[2]{};
    assert(api->enumerate(nullptr,0)==2 && api->enumerate(rows,1)==1 && api->enumerate(rows,2)==2);
    auto a=rows[0].handle,b=rows[1].handle;
    assert(a && b && a!=b && api->atSlot(0)==a && api->seat()==b);
    assert(api->attachment(a,1)==b && api->attachment(b,0)==a && !api->attachment(a,0));
    DirtyVehiclePose pose{};
    assert(api->pose(a,0,&pose) && pose.origin.z==14 && pose.up.y==1 && !api->pose(b,1,&pose));
    DirtyWheelContact w{};
    assert(api->wheel(b,0,&w)&&w.touching&&w.normalLoad==1200 && api->wheel(a,1,&w)&&!w.touching);
    assert(!api->wheel(b,2,&w)&&!api->wheel(b,-1,&w));
    // The legacy reader still uses 128-byte bodies, with its own contact array.
    std::array<char,2*0x1a0> legacyContacts{};
    dirtywheels::Pose legacyHubs[2]{};
    for(int i=0;i<3;++i)legacyHubs[0].axes[i][i]=1;
    float springs[]={120000,210000},dampers[]={5000,7800};
    writeAt(legacyContacts.data(),0,17u);
    writeAt(body.data(),0,17u);
    writeAt(body.data(),0x20,legacyHubs[0]);
    vectorAt(first.data(),0xef8,legacyContacts.data(),legacyContacts.size());
    vectorAt(first.data(),0xf8,legacyHubs,2);
    vectorAt(first.data(),0x278,springs,2);
    vectorAt(first.data(),0x290,dampers,2);
    wheelMotion.size=sizeof(wheelMotion);
    assert(diagnostics->wheelMotion(a,0,&wheelMotion)==1&&wheelMotion.bodyId==17&&wheelMotion.tick==10);
    DirtyVehicleVec velocity{};
    assert(!api->velocity(a,&velocity));
    zPosition[0]=1;tick(40);
    assert(api->velocity(a,&velocity)&&velocity.z==2 && api->velocity(b,&velocity)&&velocity.z==0);

    char host[24]{};writeAt(host,0x10,siteMemory.data()+0x49e0);
    float value=-1;
    auto read=[&](uintptr_t m){return customAxis(host,reinterpret_cast<char*>(m),"hydraulic",&value);};
    assert(api->axis("Test",a,"hydraulic",.75f));
    assert(read(machines[0])&&value==.75f && !read(machines[1]));
    assert(!api->axis("Test",a,"unknown",0)&&!api->axis("Test",a,"hydraulic",NAN));
    assert(!api->axis("Rival",b,"hydraulic",.5f)&&!registerAxis("Rival","fixture","hydraulic",0));
    assert(registerAxis("Test","fixture","hydraulic",.25f));
    assert(read(machines[0])&&value==.75f && read(machines[1])&&value==.25f);
    assert(api->axis("Test",b,"hydraulic",-.5f)&&read(machines[1])&&value==-.5f);
    assert(!api->clearAxis("Rival",a,"hydraulic") && api->clearAxis("Test",a,"hydraulic"));
    assert(read(machines[0])&&value==.25f);

    // Exercise the exported machinery table and actual native-step dispatcher.
    // Only the terminal physics call is substituted; handles and binding are real.
    auto machinery=DirtyLib_GetMachineryAPI(1);
    assert(machinery&&machinery->size==sizeof(*machinery)&&!DirtyLib_GetMachineryAPI(2));
    DirtyMachinerySpec spec{};spec.size=sizeof(spec);strcpy_s(spec.vehicleClass,"fixture");
    spec.bodyCount=1;spec.wheelCount=2;spec.axisCount=1;strcpy_s(spec.axes[0],"hydraulic");
    spec.suspensionHz=2;spec.dampingRatio=.6f;
    std::array<char,0x130> bodySpec{};vectorAt(definition.data(),0x20,bodySpec.data(),bodySpec.size());
    machineryadapter::hooked=true;
    assert(machinery->registerRig("Test",&spec)==1 && machinery->registerRig("Test",&spec)==1);
    assert(machinery->registerRig("Rival",&spec)==-2);
    auto changed=spec;changed.suspensionHz=3;assert(machinery->registerRig("Test",&changed)==-2);
    changed=spec;changed.axisCount=17;assert(machinery->registerRig("Test",&changed)==-1);
    static float dispatched=0;
    machineryadapter::original=+[](char*,void*,float,const dirtymachinery::CabInput* cab){dispatched=cab?cab->levers[0]:-9;};
    DirtyMachineryCommand command{};command.size=sizeof(command);command.axisMask=1;command.axes[0]=.5f;
    assert(machinery->submit("Rival",a,&command)==-2);
    assert(machinery->submit("Test",a,&command)==1);
    command.axes[0]=-.25f;assert(machinery->submit("Test",b,&command)==1);
    command.axes[0]=NAN;assert(machinery->submit("Test",a,&command)==-1);
    dirtymachinery::CabInput cab{};cab.levers[0]=.9f;cab.base[0]=17;
    auto step=[&](uintptr_t machine){machineryadapter::step(reinterpret_cast<char*>(machine),siteMemory.data(),1.f/60,&cab);};
    step(machines[0]);assert(dispatched==.5f && cab.levers[0]==.9f && cab.base[0]==17);
    step(machines[1]);assert(dispatched==-.25f);
    tick(42);step(machines[0]);assert(dispatched==.5f);
    tick(43);step(machines[0]);assert(dispatched==.9f); // expiry fails through
    command.axes[0]=.5f;assert(machinery->submit("Test",a,&command)==1);
    assert(machinery->clear("Rival",a)==-2 && machinery->clear("Test",a)==1);
    step(machines[0]);assert(dispatched==.9f);
    command.axes[0]=.75f;assert(machinery->submit("Test",b,&command)==1);
    int32_t pressed=0;float toggles[]={1};vectorAt(first.data(),0x10a0,toggles,1);
    assert(machinery->cabToggle(a,"hydraulic",&pressed)==1 && pressed);
    assert(!machinery->cabToggle(a,"missing",&pressed));
    assert(machinery->bodyContact(a,-1,&pressed)==-1);
    puts("Machinery: version, immutable registration, ownership, named channels, twin input isolation, caller data preservation, expiry, clear and cab reads passed.");

    GameString stockType{};
    copy(stockType,"stock_hauler",12);
    types[1]=&stockType;
    machines[1]=uintptr_t(replacement.data());
    assert(!api->wheel(b,0,&w) && !api->axis("Test",b,"hydraulic",1));
    step(machines[1]);assert(dispatched==.9f && !machinery->submit("Test",b,&command));
    auto hauler=api->atSlot(1);
    DirtyVehicleVec position{};
    assert(hauler!=b && !api->pose(hauler,0,&pose));
    assert(api->position(hauler,&position) && position.y==2 && position.z==zPosition[1]);
    assert(!api->position(b,&position) && !api->position(hauler,nullptr));
    assert(!read(machines[1]));
    machines[0]=0;assert(!api->atSlot(0));machines[0]=uintptr_t(first.data());
    assert(api->atSlot(0)!=a);
    auto current=api->atSlot(0);tick(1);assert(api->atSlot(0)!=current);
    step(machines[0]);assert(dispatched==.9f);
    current=api->atSlot(0);walker=55;assert(api->atSlot(0)!=current);
    current=api->atSlot(0);siteMemory[8]=1;assert(!api->atSlot(0));
    siteMemory[8]=0;assert(api->atSlot(0)!=current);
    puts("Passed twin vehicle handles, seat, parent/child, body pose, wheel loads, velocity, independent axes, owner conflicts, class fallback, replacement, exit and save rewind.");

    auto caps=DirtyLib_GetCapabilityAPI(1);
    assert(caps&&caps->size==sizeof(*caps)&&!DirtyLib_GetCapabilityAPI(2));
    DirtyCapability capability{};
    assert(!caps->query(DIRTY_SERVICE_ROSTER,&capability));
    capability.size=sizeof(capability);
    auto state=[&](uint32_t service){
        assert(caps->query(service,&capability)&&capability.service==service&&capability.reason[0]);
        return capability.state;
    };
    assert(!caps->query(caps->lastService+1,&capability)&&!caps->query(0,&capability));
    assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_STARTING);
    nativeReady=false;runtimeadapter::initialize();
    assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_UNSUPPORTED);
    stationLayout=&station90801;runningGearReady=true;
    assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_UNSUPPORTED&&capability.build==27290801);
    assert(state(DIRTY_SERVICE_SIMULATION_SDK)==DIRTY_CAP_UNSUPPORTED);
    stationLayout=&station14317;dirtyvehicles::staging=true;runtimeadapter::initialize();
    assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_CONFLICT); // Wrong revision
    game::fixture().id="4b79ec0bbdee";
    assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_READY&&capability.build==27314317);
    dirtyvehicles::messageThread=0;assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_GAME_THREAD);
    dirtyvehicles::messageThread=GetCurrentThreadId();
    siteMemory[8]=1;assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_SOLO_SITE);siteMemory[8]=0;
    assert(state(DIRTY_SERVICE_OBSERVED_LIFECYCLE)==DIRTY_CAP_READY);
    assert(state(DIRTY_SERVICE_WHEEL_DIAGNOSTICS)==DIRTY_CAP_UNSUPPORTED);
    assert(state(DIRTY_SERVICE_SIMULATION)==DIRTY_CAP_UNSUPPORTED);
    assert(state(DIRTY_SERVICE_SIMULATION_SDK)==DIRTY_CAP_READY);
    assert(state(DIRTY_SERVICE_MATERIAL_TRANSFER)==DIRTY_CAP_UNSUPPORTED);
    assert(state(DIRTY_SERVICE_MACHINERY)==DIRTY_CAP_UNSUPPORTED);
    assert(state(DIRTY_SERVICE_SAVE_MIGRATION)==DIRTY_CAP_UNSUPPORTED);
    assert(state(DIRTY_SERVICE_NATIVE_FAMILIES)==DIRTY_CAP_REGISTER);
    nativefamilies::providerState=-1;assert(state(DIRTY_SERVICE_NATIVE_FAMILIES)==DIRTY_CAP_CONFLICT);
    nativefamilies::providerState=1;assert(state(DIRTY_SERVICE_NATIVE_FAMILIES)==DIRTY_CAP_READY);
    auto observed=DirtyLib_GetObservedRuntimeAPI(1);
    assert(observed&&observed->size==sizeof(*observed)&&!DirtyLib_GetObservedRuntimeAPI(2));
    DirtyRuntimeStatus status{sizeof(status)};
    assert(observed->status(&status)&&status.state==DIRTY_RUNTIME_READY);
    assert(DirtyLib_GetRuntimeAPI(1)->status(&status)&&status.state==DIRTY_RUNTIME_UNSUPPORTED);

    // Factory-shaped staging storage and the exact production dispatch path.
    // Do not inherit any handle, definition or channel from the older fixture.
    ++walker;tick(100);
    gameImage.resize(0x1dd3000);image=uintptr_t(gameImage.data());
    machineryadapter::hooked=false;
    machines[1]=uintptr_t(second.data());
    std::array<char,224> oldBody{};
    std::array<char,2*site3::contactStride> stageWheels{};
    writeAt(stageWheels.data(),0,37u);writeAt(oldBody.data(),0,37u);
    for(int i=0;i<3;++i)writeAt(oldBody.data(),0x20+i*20,1.f);
    writeAt(oldBody.data(),0x60,DirtyVehicleVec{2.,3.,4.});
    for(auto m:{first.data(),second.data()}){
        writeAt(m,0,image+0x1dd2b20);
        writeAt(m,0x1068,definition.data());
        vectorAt(m,0x1078,oldBody.data(),oldBody.size());
        vectorAt(m,0xf18,stageWheels.data(),2*0x1a0);
    }
    char oldChannels[5*0xb0]{};unsigned index=0;
    for(auto name:{"travel","turn","brake","lift","tilt"}){
        auto& label=*reinterpret_cast<GameString*>(oldChannels+0xb0*index++);
        assert(copy(label,name,strlen(name)));
    }
    vectorAt(definition.data(),0x6c0,oldChannels,sizeof(oldChannels));
    assert(api->enumerate(rows,2)==2);
    a=rows[0].handle;b=rows[1].handle;
    assert(a!=current&&api->seat()==b&&api->pose(a,0,&pose)&&pose.origin.z==4&&pose.forward.z==1);
    assert(!api->pose(a,1,&pose)&&!api->attachment(b,0)&&!api->wheel(b,0,&w));
    int32_t owner=-1;
    assert(DirtyLib_GetWheelOwnerV1(a,0,&owner)&&owner==0);
    assert(!DirtyLib_GetWheelOwnerV1(a,1,&owner)&&!DirtyLib_GetWheelOwnerV1(a,2,&owner));
    auto sim=DirtyLib_GetSimulationAPI(1);
    DirtySimSpec profile{sizeof(profile),DSIM_PROFILE,DSIM_HUB_LOADS,"RigLab","fixture","Test profile",123};
    assert(sim->publish(&profile)==DSIM_OK);
    dirtysimadapter::HubPose hubs[2]{};
    for(auto& h:hubs)for(int i=0;i<3;++i)h.axes[i][i]=1;
    hubs[0].position[2]=9.5;
    for(auto m:{first.data(),second.data()})vectorAt(m,0xf8,hubs,2);
    DirtySimInstance instance{sizeof(instance)};
    assert(sim->inspect(a,&instance)==DSIM_OK && instance.vehicle==a && instance.registered);
    assert(instance.backend==DSIM_PROFILE && instance.tick==100 && instance.wheelCount==2 && instance.bodyCount==1);
    assert(sim->inspect(b,&instance)==DSIM_OK && instance.vehicle==b && instance.registered);
    DirtySimHub h{sizeof(h)};
    assert(sim->hub(a,100,0,&h)==DSIM_OK && h.body==0 && h.center.z==9.5 && h.normalLoadN==loads[0]);
    assert(sim->hub(a,99,0,&h)==DSIM_STALE && sim->hub(a,100,1,&h)==DSIM_UNAVAILABLE);
    hubs[0].axes[0][0]=0;assert(sim->hub(b,100,0,&h)==DSIM_UNAVAILABLE);hubs[0].axes[0][0]=1;
    const float originalLoad=loads[0];loads[0]=-1;
    assert(sim->hub(a,100,0,&h)==DSIM_UNAVAILABLE && h.normalLoadN==originalLoad);loads[0]=originalLoad;
    vectorAt(first.data(),0xf8,hubs,1);
    assert(sim->hub(a,100,0,&h)==DSIM_UNAVAILABLE && sim->hub(b,100,0,&h)==DSIM_OK);
    vectorAt(first.data(),0xf8,hubs,2);
    // Use the actual surface call with a cached solo grid at the same tick.
    auto& terrainState=dirtyterrain::context;
    terrainState.site=11;terrainState.lastTick=100;
    terrainState.path=uintptr_t(path);terrainState.walker=game::Walker();
    auto& terrainGrid=terrainState.grid;
    terrainGrid.session=game::Session();terrainGrid.width=terrainGrid.depth=32;
    terrainGrid.cellArea=.25*.25;
    terrainGrid.reader=+[](uintptr_t,uint32_t)->const dirtyterrain::Cell*{
        static dirtyterrain::Cell c{};float floor=2.5f;
        std::memcpy(c.geometry,&floor,sizeof(floor));return &c;
    };
    DirtySimPoint points[]={{0,{0,-.25,1}},{DSIM_WORLD,{1,2,3}}};
    DirtySimSurface surfaces[2]{};
    assert(sim->surface(a,100,points,2,surfaces)==DSIM_OK);
    assert(surfaces[0].site==11 && surfaces[0].x==8 && surfaces[0].z==20);
    assert(surfaces[0].clearance==.25 && surfaces[1].clearance==-.5);
    surfaces[0].site=99;points[1].at.z=-1;
    assert(sim->surface(a,100,points,2,surfaces)==DSIM_OUTSIDE && surfaces[0].site==99);
    assert(sim->surface(b,99,points,1,surfaces)==DSIM_STALE);
    points[0].body=2;assert(sim->surface(a,100,points,1,surfaces)==DSIM_UNAVAILABLE);
    assert(!machinery->submit("Test",a,&command)&&!machinery->cabToggle(a,"travel",&pressed));
    wheelMotion.size=sizeof(wheelMotion);
    assert(!machinery->bodyContact(a,0,&pressed)&&!diagnostics->wheelMotion(a,0,&wheelMotion));
    assert(state(DIRTY_SERVICE_INSTANCE_AXES)==DIRTY_CAP_REGISTER);
    assert(!api->axis("Test",a,"travel",1)&&state(DIRTY_SERVICE_INSTANCE_AXES)==DIRTY_CAP_CONFLICT);
    writeAt(gameImage.data(),0x1dd2b20+24,image+0x1ca4c0);
    assert(api->axis("Test",a,"travel",.3f)&&state(DIRTY_SERVICE_INSTANCE_AXES)==DIRTY_CAP_READY);
    assert(!api->axis("Test",a,"missing",1)&&!api->axis("Rival",b,"travel",.3f));
    assert(api->axis("Test",b,"travel",-.1f)&&api->axis("Test",b,"tilt",.8f));
    static float tilt=0,pedal=0;
    machineryadapter::original=+[](char*,void*,float,const dirtymachinery::CabInput* c){
        dispatched=c?c->levers[0]:-9;tilt=c?c->levers[4]:0;
        if(c)std::memcpy(&pedal,c->base+0x3c,sizeof(pedal));
    };
    step(machines[0]);assert(dispatched==.3f&&pedal==.3f&&tilt==0);
    step(machines[1]);assert(dispatched==-.1f&&pedal==.1f&&tilt==.8f&&cab.levers[0]==.9f&&cab.levers[4]==0);
    assert(api->clearAxis("Test",a,"travel"));step(machines[0]);assert(dispatched==.9f);
    writeAt(second.data(),0x1068,uintptr_t(0));step(machines[1]);assert(dispatched==.9f&&api->atSlot(1)!=b);
    assert(sim->inspect(b,&instance)==DSIM_STALE && sim->hub(b,100,0,&h)==DSIM_STALE);
    assert(sim->inspect(a,&instance)==DSIM_OK);
    siteMemory[8]=1;assert(sim->inspect(a,&instance)==DSIM_STALE);siteMemory[8]=0;
    puts("27314317 fixture PASS: build, provider and site gates, independent cab axes, pose, replacement and legacy-service rejection");

    ++walker;tick(105);
    stationLayout=&stationStaging3;
    game::fixture().counted_arrays=stationStaging3.counted;
    game::fixture().site_path_cstr=game::staging3::profile.site_path_cstr;
    game::fixture().class_id_cstr=game::staging3::profile.class_id_cstr;
    {
        const auto offset=game::staging3::profile.classes;
        game::fixture().classes=offset;
        struct Placement { const char* id; size_t lengthOrFlags; };
        Placement record{"hauler",game::B().class_id_cstr ? SIZE_MAX : 6};
        Placement* rows[]{nullptr,&record};
        vectorAt(siteMemory.data(),offset,rows,2);
        char id[7]{};
        assert(game::ReadMachineClass(1,id,sizeof id) && !strcmp(id,"hauler"));
        assert(!game::ReadMachineClass(1,id,6) && !game::ReadMachineClass(0,id,sizeof id));
        assert(!game::ReadMachineClass(2,id,sizeof id));
        record.id=nullptr;
        assert(!game::ReadMachineClass(1,id,sizeof id));
        memset(siteMemory.data()+offset,0,3*sizeof(uintptr_t));
    }
    if(game::B().site_path_cstr)writeAt(siteMemory.data(),24,UINTPTR_MAX);
    dirtycore::candidate=true;dirtycore::failure=nullptr;
    game::fixture().id=game::staging3::profile.id;
    assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_CONFLICT);
    game::staging3::siteEnabled=true;
    assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_READY&&capability.build==game::staging3::steamBuild);
    assert(state(DIRTY_SERVICE_WHEELS)==DIRTY_CAP_READY);
    assert(state(DIRTY_SERVICE_WHEEL_DIAGNOSTICS)==DIRTY_CAP_UNSUPPORTED);
    site3::diagnosticsEnabled=true;
    assert(state(DIRTY_SERVICE_WHEEL_DIAGNOSTICS)==DIRTY_CAP_READY);
    dirtyvehicles::messageThread=0;
    assert(state(DIRTY_SERVICE_WHEEL_DIAGNOSTICS)==DIRTY_CAP_GAME_THREAD);
    dirtyvehicles::messageThread=GetCurrentThreadId();
    siteMemory[8]=1;
    assert(state(DIRTY_SERVICE_WHEEL_DIAGNOSTICS)==DIRTY_CAP_SOLO_SITE);
    siteMemory[8]=0;
    assert(state(DIRTY_SERVICE_RUNNING_GEAR)==DIRTY_CAP_REGISTER);
    assert(state(DIRTY_SERVICE_MATERIAL_TRANSFER)==DIRTY_CAP_UNSUPPORTED);
    dirtymaterials::stagingGrains=dirtymaterials::grainProfile(0,true);
    dirtyvehicles::messageThread=0;
    assert(state(DIRTY_SERVICE_MATERIAL_TRANSFER)==DIRTY_CAP_GAME_THREAD);
    dirtyvehicles::messageThread=GetCurrentThreadId();
    siteMemory[8]=1;assert(state(DIRTY_SERVICE_MATERIAL_TRANSFER)==DIRTY_CAP_SOLO_SITE);siteMemory[8]=0;
    assert(state(DIRTY_SERVICE_MATERIAL_TRANSFER)==DIRTY_CAP_CONFLICT); // No terrain in this fixture.
    {
        auto& build=game::fixture();
        const auto saved=build;
        build.materials=0x3218;build.tally=game::staging3::profile.tally;
        constexpr size_t stride=game::staging3::profile.material_stride;
        build.material_stride=stride;build.ground=0x39d0;
        char materials[3*stride]{};double ledger[3]{};
        const char* labels[]={"sand","ice","rock"};float densities[]={1600,917,2700};
        for(int i=0;i<3;++i){
            writeAt(materials,stride*i,labels[i]);writeAt(materials,stride*i+8,strlen(labels[i]));
            writeAt(materials,stride*i+0x44,densities[i]);
        }
        auto p=siteMemory.data();
        vectorAt(p,build.materials,materials,sizeof materials,stride);vectorAt(p,build.tally,ledger,3);
        writeAt(p,build.ground+0x9c,8u);writeAt(p,build.ground+0xa0,8u);writeAt(p,build.ground+0xa4,1u);
        game::materialGrid=true;
        assert(state(DIRTY_SERVICE_MATERIAL_TRANSFER)==DIRTY_CAP_READY);
        writeAt(p,site3::grainPool+0x4d0,uintptr_t(1));
        assert(state(DIRTY_SERVICE_MATERIAL_TRANSFER)==DIRTY_CAP_CONFLICT);
        assert(state(DIRTY_SERVICE_MATERIAL_PROPERTIES)==DIRTY_CAP_READY);
        writeAt(p,site3::grainPool+0x4d0,uintptr_t(0));
        game::materialGrid=false;build=saved;
        dirtyterrain::context.lastTick=-1;
    }
    dirtymaterials::stagingGrains={};
    assert(state(DIRTY_SERVICE_MACHINERY)==DIRTY_CAP_UNSUPPORTED);
    assert(state(DIRTY_SERVICE_IMPORT)==DIRTY_CAP_DISABLED);
    drops::active=true;
    assert(state(DIRTY_SERVICE_IMPORT)==DIRTY_CAP_READY);
    DirtySimPlan plan{sizeof(plan)};
    assert(sim->plan(&profile,&plan)==DSIM_OK && plan.maxItemLength==32);
    profile.item="123456789012345678901234567890123";
    assert(sim->plan(&profile,&plan)==DSIM_INVALID);

    gameImage.resize(game::staging3::imageSize);image=uintptr_t(gameImage.data());
    vectorAt(registry.data(),0x30,&item,1);
    constexpr size_t channelStride=game::staging3::steamBuild==27700264?0x108:stationStaging3.counted?0xf8:0xb0;
    constexpr size_t valueOffset=stationStaging3.counted?0xc8:0xa8;
    char channels[5*channelStride]{};
    std::array<char,site3::bodyStride> stageBody{};
    memcpy(stageBody.data(),oldBody.data(),oldBody.size());
    vectorAt(definition.data(),site3::controls,channels,sizeof(channels),channelStride);
    auto label=[&](int i,const char* name){
        auto& text=*reinterpret_cast<GameString*>(channels+channelStride*i);
        assert(copy(text,name,strlen(name)));
    };
    label(0,"throttle");label(1,"steer");label(2,"brake");label(3,"lift");label(4,"attach");
    channels[4*channelStride+0x41]=1;
    std::array<float,2> unrelated{};
    for(auto m:{first.data(),second.data()}){
        writeAt(m,0,image+site3::vehicleTable);
        vectorAt(m,0xf8,hubs,2);
        if constexpr (site3::staging4 || site3::staging5) {
            vectorAt(m,0x128,unrelated.data(),2);
            vectorAt(m,0x290,loads.data(),2);
        } else vectorAt(m,0x128,loads.data(),2);
        vectorAt(m,site3::touchArray,contacts.data(),2);
        vectorAt(m,site3::springArray,springs,2);
        vectorAt(m,site3::damperArray,dampers,2);
        writeAt(m,site3::definition,definition.data());
        vectorAt(m,site3::bodies,stageBody.data(),stageBody.size(),site3::bodyStride);
        vectorAt(m,site3::contacts,stageWheels.data(),stageWheels.size(),site3::contactStride);
    }
    placed=true;
    // A site placement has an empty class and a user-chosen name. Resolve
    // the item by the registered definition, including when a twin exists.
    assert(api->enumerate(rows,2)==2 && !strcmp(rows[0].vehicleClass,"fixture"));
    a=rows[0].handle;b=rows[1].handle;
    assert(a!=b && api->seat()==b && api->pose(a,0,&pose) && api->wheel(b,0,&w) && w.normalLoad==loads[0]);
    assert(api->axis("Test",a,"throttle",.6f) && !api->axis("Rival",b,"throttle",1));
    step(machines[0]);assert(dispatched==.6f);
    step(machines[1]);assert(dispatched==.9f);
    VehicleItem ambiguous[]={item,item};
    assert(copy(ambiguous[1].id,"other",5));
    vectorAt(registry.data(),0x30,ambiguous,2);
    assert(!api->pose(a,0,&pose) && !api->axis("Test",a,"throttle",1));
    assert(api->enumerate(rows,2)==2 && !rows[0].vehicleClass[0]);
    auto unknown=rows[0].handle;
    ambiguous[1]=item;
    ambiguous[1].definition=uintptr_t(replacement.data());
    assert(!api->pose(api->atSlot(0),0,&pose)); // same ID on two definitions
    ambiguous[1].definition=item.definition;
    assert(copy(ambiguous[1].id,"other",5));
    vectorAt(registry.data(),0x30,&item,1);
    assert(api->atSlot(0)!=unknown && api->atSlot(0)!=a);
    step(machines[0]);assert(dispatched==.9f);
    placed=false;
    // A conflicting nonempty class must never grant profile access.
    vectorAt(registry.data(),0x30,&ambiguous[1],1);
    assert(!api->pose(api->atSlot(0),0,&pose));
    vectorAt(registry.data(),0x30,&item,1);
    assert(api->enumerate(rows,2)==2);
    a=rows[0].handle;b=rows[1].handle;
    assert(api->pose(a,0,&pose)&&pose.origin.z==4&&api->wheel(a,0,&w)&&w.touching);
    assert(DirtyLib_GetWheelOwnerV1(a,0,&owner)&&owner==0);
    assert(sim->inspect(a,&instance)==DSIM_OK && instance.wheelCount==2 && instance.bodyCount==1);
    loads[0]=-1;assert(!api->wheel(a,0,&w));loads[0]=originalLoad;
    contacts[0]=2;assert(!api->wheel(a,0,&w));contacts[0]=1;
    assert(sim->hub(a,105,0,&h)==DSIM_OK && h.center.z==9.5 && h.normalLoadN==loads[0]);
    // The second wheel belongs to a rotated second body. Its up axis is
    // world Z, so measuring height along world Y would give the wrong answer.
    std::array<char,2*site3::bodyStride> bodies{};
    memcpy(bodies.data(),stageBody.data(),stageBody.size());
    dirtywheels::Pose rotated{},moving[2]={legacyHubs[0],{}};
    rotated.axes[0][1]=rotated.axes[1][2]=rotated.axes[2][0]=1;
    rotated.pos[0]=2;rotated.pos[1]=3;rotated.pos[2]=4;
    moving[0].pos[2]=12;
    moving[1].axes[0][1]=moving[1].axes[1][0]=1;
    moving[1].axes[2][2]=-1;
    moving[1].pos[0]=2;moving[1].pos[1]=4;moving[1].pos[2]=7;
    writeAt(bodies.data(),site3::bodyStride,98u);
    writeAt(bodies.data(),site3::bodyStride+0x20,rotated);
    writeAt(stageWheels.data(),site3::contactStride,98u);
    vectorAt(first.data(),site3::bodies,bodies.data(),bodies.size(),site3::bodyStride);
    vectorAt(first.data(),0xf8,moving,2);
    vectorAt(second.data(),site3::springArray,springs,2);
    vectorAt(second.data(),site3::damperArray,dampers,2);
    assert(diagnostics->wheelMotion(b,0,&wheelMotion)==1&&wheelMotion.hub.z==9.5);
    assert(diagnostics->wheelMotion(a,0,&wheelMotion)==1&&wheelMotion.hub.z==12&&wheelMotion.touching);
    assert(diagnostics->wheelMotion(a,1,&wheelMotion)==1&&!wheelMotion.touching);
    assert(DirtyLib_GetWheelOwnerV1(a,1,&owner)&&owner==1&&wheelMotion.body==owner&&wheelMotion.bodyId==98);
    assert(wheelMotion.tick==105&&wheelMotion.normalLoad==loads[1]&&wheelMotion.hubHeight==3&&
           wheelMotion.forward.x==1&&std::abs(wheelMotion.rollRadians-std::acos(0.))<1.e-9&&
           wheelMotion.springNPerM==springs[1]&&wheelMotion.damperNsPerM==dampers[1]);
    auto reject=[&](int i){
        const auto before=wheelMotion;
        assert(diagnostics->wheelMotion(a,i,&wheelMotion)==0&&!memcmp(&before,&wheelMotion,sizeof(before)));
    };
    reject(-1);reject(2);reject(64);
    assert(diagnostics->wheelMotion(a,0,nullptr)==-1);
    site3::diagnosticsEnabled=false;reject(0);site3::diagnosticsEnabled=true;
    dirtyvehicles::messageThread=0;reject(0);dirtyvehicles::messageThread=GetCurrentThreadId();
    writeAt(bodies.data(),site3::bodyStride,37u);reject(0);assert(!DirtyLib_GetWheelOwnerV1(a,0,&owner));
    writeAt(bodies.data(),site3::bodyStride,98u);
    writeAt(stageWheels.data(),site3::contactStride,99u);reject(1);
    writeAt(stageWheels.data(),site3::contactStride,UINT32_MAX);reject(1);
    writeAt(stageWheels.data(),site3::contactStride,98u);
    contacts[0]=2;reject(0);contacts[0]=1;
    loads[0]=-1;reject(0);loads[0]=originalLoad;
    springs[0]=NAN;reject(0);springs[0]=120000;
    dampers[1]=-1;reject(1);dampers[1]=7800;
    moving[0].pos[2]=INFINITY;reject(0);moving[0].pos[2]=12;
    moving[0].axes[1][1]=0;moving[0].axes[1][0]=1;reject(0);moving[0]=legacyHubs[0];
    vectorAt(first.data(),site3::damperArray,dampers,1);reject(0);
    vectorAt(first.data(),site3::damperArray,dampers,2);
    vectorAt(first.data(),site3::bodies,bodies.data(),bodies.size()-1,site3::bodyStride);reject(0);
    vectorAt(first.data(),site3::bodies,stageBody.data(),stageBody.size(),site3::bodyStride);
    vectorAt(first.data(),0xf8,hubs,2);
    writeAt(stageWheels.data(),site3::contactStride,0u);
    assert(diagnostics->wheelMotion(a,0,&wheelMotion)==1);
    assert(!api->axis("Test",a,"attach",1));
    label(1,"throttle");assert(!api->axis("Test",a,"throttle",1));label(1,"steer");
    assert(api->axis("Test",a,"throttle",-.4f));
    step(machines[0]);assert(dispatched==-.4f&&pedal==.4f&&cab.levers[0]==.9f);
    step(machines[1]);assert(dispatched==.9f);
    assert(api->axis("Test",b,"throttle",.7f));
    seatIndex=0;
    step(machines[1]);assert(dispatched==.9f && !api->clearAxis("Test",b,"throttle"));
    step(machines[0]);assert(dispatched==-.4f);
    runtimeadapter::fixtureFocus=false;
    runtimeadapter::poll();
    assert(!api->axis("Test",a,"throttle",.7f));
    runtimeadapter::fixtureFocus=true;
    step(machines[0]);assert(dispatched==.9f);
    assert(api->axis("Test",a,"throttle",.4f));
    assert(!api->clearAxis("Rival",a,"throttle") && api->clearAxis("Test",a,"throttle"));
    step(machines[0]);assert(dispatched==.9f);
    assert(api->axis("Test",a,"throttle",.4f));
    runtimeadapter::events.availability(DIRTY_RUNTIME_READY,"test");
    runtimeadapter::original=+[](uintptr_t){};
    runtimeadapter::installed=true;
    int delivered=0;
    auto runtime=DirtyLib_GetRuntimeAPI(1);
    auto token=runtime->subscribe("Test","current",+[](const DirtyRuntimeEvent* e,void* count){
        if(e->flags&DIRTY_RUNTIME_TICK)++*static_cast<int*>(count);
    },&delivered);
    assert(token&&state(DIRTY_SERVICE_SIMULATION)==DIRTY_CAP_READY);
    runtimeadapter::springs(game::Session());
    runtimeadapter::springs(game::Session());
    tick(106);runtimeadapter::springs(game::Session());
    assert(delivered==2);
    tick(107);runtimeadapter::springs(game::Session()+32);
    assert(delivered==2&&runtime->unsubscribe("Test",token));
    runtimeadapter::installed=false;
    writeAt(first.data(),site3::definition,uintptr_t(0));
    step(machines[0]);assert(dispatched==.9f&&api->atSlot(0)!=a);
    assert(sim->inspect(a,&instance)==DSIM_STALE);
    reject(0);
    assert(!diagnostics->wheelMotion(api->atSlot(0),0,&wheelMotion));
    assert(diagnostics->timing(DPROF_MACHINE_STEP,&timing)==1&&timing.calls>0&&timing.recentCount>0);
    puts("PASS staging3 diagnostics: twin hubs, rotated body, roll, suspension, invalid data, guards and stale handles");
    // Machinery shares the staging cab provider. Only the last native calls
    // for the mass setter, material name and step use fixture functions.
    ++walker;tick(120);placed=true;
    assert(copy(item.id,"twins",5));
    assert(copy(type,"twins",5));
    for(auto m:{first.data(),second.data()})writeAt(m,site3::definition,definition.data());
    assert(api->enumerate(rows,2)==2&&!strcmp(rows[0].vehicleClass,"twins"));
    a=rows[0].handle;b=rows[1].handle;
    DirtyMachinerySpec rig{sizeof(rig),"twins",2,2,2,2,{"throttle","lift"},
        {{0,"frame",2,3,4,600},{1,"bin",1,2,3,300}},2,.6f};
    DirtyMachineryCommand packet{sizeof(packet),1,1,{.65f},{120,60}};
    assert(machinery->registerRig("Rig",&rig)==0&&machinery->submit("Rig",a,&packet)==0);
    site3::machineryEnabled=true;
    machineryadapter::hooked=false;
    assert(state(DIRTY_SERVICE_MACHINERY)==DIRTY_CAP_REGISTER);
    assert(machinery->registerRig("Rig",&rig)==-2&&state(DIRTY_SERVICE_MACHINERY)==DIRTY_CAP_CONFLICT);
    writeAt(gameImage.data(),site3::vehicleTable+24,image+site3::step);
    assert(api->axis("Rig",a,"lift",.25f));
    assert(machinery->registerRig("Other",&rig)==-2);
    assert(machinery->registerRig("Rig",&rig)==1&&machinery->registerRig("Rig",&rig)==1);
    assert(state(DIRTY_SERVICE_MACHINERY)==DIRTY_CAP_READY);
    assert(!api->axis("Other",b,"throttle",.5f)&&machinery->submit("Other",a,&packet)==-2);
    auto badRig=rig;badRig.wheelCount=4;assert(machinery->registerRig("Rig",&badRig)==-2);
    static float lift=0;
    machineryadapter::original=+[](char*,void*,float,const dirtymachinery::CabInput* c){
        dispatched=c?c->levers[0]:-9;lift=c?c->levers[3]:-9;
        if(c)std::memcpy(&pedal,c->base+0x3c,sizeof(pedal));
    };
    std::array<char,2*site3::bodySpecStride> defs{};
    vectorAt(definition.data(),0x20,defs.data(),defs.size(),site3::bodySpecStride);
    for(int i=0;i<2;++i){
        const auto& c=rig.carriers[i];
        auto entry=defs.data()+i*site3::bodySpecStride;
        assert(copy(*reinterpret_cast<GameString*>(entry),c.name,strlen(c.name)));
        writeAt(entry,0x20,i?500.f:1000.f);
    }
    std::array<char,4*site3::bodyStride> pairs{};
    vectorAt(first.data(),site3::bodies,pairs.data(),2*site3::bodyStride,site3::bodyStride);
    vectorAt(second.data(),site3::bodies,pairs.data()+2*site3::bodyStride,2*site3::bodyStride,site3::bodyStride);
    float k[]={30000,10000,70000,30000},d[]={400,200,800,300};
    vectorAt(first.data(),site3::springArray,k,2);vectorAt(first.data(),site3::damperArray,d,2);
    vectorAt(second.data(),site3::springArray,k+2,2);vectorAt(second.data(),site3::damperArray,d+2,2);
    std::array<char,0x50> physics{},manager{};
    std::array<char,0xe0> system{};
    static char nativeBodies[4][0x90]{},motions[4][0x90]{};
    char* entries[4]{};
    writeAt(siteMemory.data(),0x28,physics.data());
    writeAt(physics.data(),0x38,system.data());writeAt(system.data(),0xd8,manager.data());
    writeAt(manager.data(),0,size_t(4));writeAt(manager.data(),0x10,&entries[0]);
    for(int i=0;i<4;++i){
        auto id=0x800000u+i;
        writeAt(pairs.data(),site3::bodyStride*i,id);
        entries[i]=nativeBodies[i];
        writeAt(entries[i],0x80,id);writeAt(entries[i],0x58,&motions[i][0]);
        writeAt(motions[i],0x58,1.f/(i%2?500:1000));
        for(int j=0;j<3;++j)writeAt(motions[i],0x20+j*4,1.f/float(100+100*j));
        writeAt(motions[i],0x3c,1.f);
    }
    // A 45 degree turn gives a nonzero cross term in the unloaded tensor.
    writeAt(motions[0],0x38,.38268343f);writeAt(motions[0],0x3c,.92387953f);
    static int writes=0;
    static dirtymachinery::MassProperties applied[4]{};
    machineryadapter::profile::fixtureSetMass=+[](void* p,unsigned axes,const dirtymachinery::MassProperties* props){
        assert(axes==0x3f);
        int i=0;while(i<4&&motions[i]!=p)++i;
        assert(i<4);applied[i]=*props;++writes;writeAt(motions[i],0x58,1.f/props->kg);
    };
    machineryadapter::profile::fixtureContact=+[](GameString* s,const uintptr_t* host,int i){
        assert(host[2]==game::Session()&&host[1]==machines[0]&&(i==0||i==1));
        assert(copy(*s,i?"soil":"",i?4:0));return s;
    };
    assert(machinery->bodyContact(a,0,&pressed)==1&&!pressed);
    assert(machinery->bodyContact(a,1,&pressed)==1&&pressed&&machinery->bodyContact(a,2,&pressed)==-1);
    float values[]={0,.5f,1};
    vectorAt(first.data(),site3::values,values,3);writeAt(channels,4*channelStride+valueOffset,2);
    assert(machinery->cabToggle(a,"attach",&pressed)==1&&pressed);
    values[2]=.5f;assert(machinery->cabToggle(a,"attach",&pressed)==1&&!pressed);
    values[2]=NAN;assert(!machinery->cabToggle(a,"attach",&pressed));values[2]=1;
    writeAt(channels,4*channelStride+valueOffset,3);assert(!machinery->cabToggle(a,"attach",&pressed));
    label(1,"attach");assert(!machinery->cabToggle(a,"attach",&pressed));label(1,"steer");
    assert(!machinery->cabToggle(a,"missing",&pressed));
    vectorAt(first.data(),site3::contacts,stageWheels.data(),site3::contactStride,site3::contactStride);
    assert(machinery->submit("Rig",a,&packet)==-2);
    vectorAt(first.data(),site3::contacts,stageWheels.data(),stageWheels.size(),site3::contactStride);
    label(3,"wrong");assert(machinery->submit("Rig",a,&packet)==-2);label(3,"lift");
    auto name0=defs[16];defs[16]='x';assert(machinery->submit("Rig",a,&packet)==-2);defs[16]=name0;
    packet.kg[0]=601;assert(machinery->submit("Rig",a,&packet)==-1);packet.kg[0]=120;
    packet.kg[1]=NAN;assert(machinery->submit("Rig",a,&packet)==-1);packet.kg[1]=60;
    auto failBatch=[&](){
        assert(machinery->submit("Rig",a,&packet)==1);step(machines[0]);
        assert(!writes&&dispatched==.9f&&k[0]==30000&&d[1]==200);
    };
    writeAt(entries[1],0x80,1u);failBatch();writeAt(entries[1],0x80,0x800001u);
    writeAt(motions[1],0x58,0.f);failBatch();writeAt(motions[1],0x58,1.f/500);
    writeAt(motions[1],0x20,NAN);failBatch();writeAt(motions[1],0x20,.01f);
    writeAt(motions[1],0x3c,0.f);failBatch();writeAt(motions[1],0x3c,1.f);
    vectorAt(first.data(),site3::damperArray,d,1);failBatch();vectorAt(first.data(),site3::damperArray,d,2);
    assert(machinery->submit("Rig",a,&packet)==1);
    step(machines[0]);assert(dispatched==.65f&&pedal==.65f&&lift==.25f&&cab.levers[0]==.9f&&!cab.levers[3]);
    auto closeFloat=[](float a,float b){return std::abs(a-b)<.001f;};
    assert(writes==2&&applied[0].kg==1120&&applied[1].kg==560);
    assert(closeFloat(applied[0].inertia[0][0],400)&&closeFloat(applied[0].inertia[0][1],-50)&&
           closeFloat(applied[0].inertia[1][1],350)&&closeFloat(applied[1].inertia[0][0],165));
    const float omega=6.2831853f*2;
    assert(closeFloat((k[0]+k[1])/(omega*omega),1680)&&closeFloat(k[0]/k[1],3)&&closeFloat(d[0]/(1.2f*omega),1260));
    step(machines[0]);step(machines[1]);assert(writes==2&&dispatched==.9f&&k[2]==70000);
    assert(machinery->clear("Other",a)==-2&&machinery->clear("Rig",a)==1);
    step(machines[0]);assert(dispatched==.9f&&writes==2);
    packet.kg[0]=packet.kg[1]=0;packet.axisMask=0;
    assert(machinery->submit("Rig",a,&packet)==1);step(machines[0]);
    assert(writes==4&&applied[0].kg==1000&&applied[1].kg==500&&closeFloat(applied[0].inertia[0][0],150));
    assert(closeFloat((k[0]+k[1])/(omega*omega),1500)&&closeFloat(k[0]/k[1],3));
    packet.axisMask=1;packet.applyPayload=0;packet.axes[0]=-.4f;
    assert(machinery->submit("Rig",b,&packet)==1);
    tick(122);step(machines[1]);assert(dispatched==-.4f&&pedal==.4f&&writes==4);
    tick(123);step(machines[1]);assert(dispatched==.9f);
    assert(machinery->submit("Rig",a,&packet)==1);
    seatIndex=1;step(machines[0]);assert(dispatched==.9f&&!lift);
    assert(machinery->submit("Rig",b,&packet)==1);
    runtimeadapter::fixtureFocus=false;runtimeadapter::poll();
    assert(!machinery->submit("Rig",b,&packet));runtimeadapter::fixtureFocus=true;
    step(machines[1]);assert(dispatched==.9f);
    dirtyvehicles::messageThread=0;
    assert(state(DIRTY_SERVICE_MACHINERY)==DIRTY_CAP_GAME_THREAD&&!machinery->submit("Rig",a,&packet));
    dirtyvehicles::messageThread=GetCurrentThreadId();
    siteMemory[8]=1;assert(state(DIRTY_SERVICE_MACHINERY)==DIRTY_CAP_SOLO_SITE&&!machinery->submit("Rig",a,&packet));
    siteMemory[8]=0;assert(!machinery->submit("Rig",a,&packet)&&!machinery->clear("Rig",b));
    a=api->atSlot(0);assert(machinery->submit("Rig",a,&packet)==1);
    tick(1);step(machines[0]);assert(dispatched==.9f&&!machinery->submit("Rig",a,&packet));
    assert(diagnostics->timing(DPROF_PAYLOAD,&timing)&&timing.calls>=8);
    puts("PASS staging3 machinery: cab, contacts, ownership, preflight, rotated inertia, split suspension, twins and expiry");

    // Native trailer and hauler have no format 2 definition. Only a trailer
    // can supply the parent field. A detached or foreign child must not match.
    ++walker;tick(108);
    writeAt(first.data(),0,image+0x1f04670);
    writeAt(second.data(),0,image+site3::trailerTable);
    writeAt(second.data(),site3::parent,machines[0]);
    a=api->atSlot(0);b=api->atSlot(1);
    assert(a && b && api->attachment(a,1)==b && api->attachment(b,0)==a);
    writeAt(second.data(),site3::parent,uintptr_t(0));
    assert(!api->attachment(a,1)&&!api->attachment(b,0));
    writeAt(second.data(),site3::parent,machines[0]);writeAt(second.data(),0,image+0x1f04670);
    assert(!api->attachment(a,1)&&!api->attachment(b,0));
    // Only verified tool types may read the carrier. Reject dangling and
    // self references, even when the stock tool has no placement class.
    placed=true;
    for(auto table:{site3::bucketTable,site3::toolTable}){
        writeAt(second.data(),0,image+table);
        writeAt(second.data(),site3::parent,machines[0]);
        a=api->atSlot(0);b=api->atSlot(1);
        assert(api->attachment(a,1)==b && api->attachment(b,0)==a);
        assert(!api->pose(b,0,&pose) && !api->attachment(a,2));
        for(auto invalid:{uintptr_t(0),machines[1],uintptr_t(1234)}){
            writeAt(second.data(),site3::parent,invalid);
            assert(!api->attachment(a,1) && !api->attachment(b,0));
        }
    }
#ifdef DIRTYLIB_27634278
    tipperTest::exercise();
    a=api->atSlot(0);
#else
    assert(state(DIRTY_SERVICE_TIPPER_CRADLE)==DIRTY_CAP_UNSUPPORTED);
#endif
    tick(1);assert(!api->position(a,&position)&&api->atSlot(0)!=a);
    walker=machines[0];assert(!api->atSlot(0));
    siteMemory[9]=1;assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_SOLO_SITE);
    puts("PASS staging3 cab isolation, handles, bodies, wheel ownership, contacts, limits and solo checks");
}
