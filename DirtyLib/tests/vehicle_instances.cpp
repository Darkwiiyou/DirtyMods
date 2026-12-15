// Exercise the exported C table and the production control reader on native-shaped
// machine/definition/roster storage. The two engine function calls use test doubles.
#define DIRTYLIB_VEHICLE_FIXTURE
#include "../src/station.cpp"
#include <array>
#include <cassert>

namespace {
std::vector<char> siteMemory(0x20000),first(0x2500),second(0x2500),replacement(0x1200);
std::vector<char> definition(0xb00),control(0xb0),registry(0x50);
std::array<char,128> body{};
std::array<float,2> loads{1200,2400};
std::array<uint8_t,2> contacts{1,0};
std::array<uintptr_t,2> machines{};
std::array<double,2> zPosition{};
int seatIndex=1;
uintptr_t walker=44;
const char* names[]={"first","second"};
template<class T> void writeAt(char* dest,size_t offset,T value){memcpy(dest+offset,&value,sizeof value);}
template<class T> void vectorAt(char* dest,size_t offset,T* first,size_t n){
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
size_t MachineCount(){return machines.size();}
uintptr_t Machine(size_t i){return i<machines.size()?machines[i]:0;}
bool MachineName(size_t i,char* out,size_t n){return i<2 && !strcpy_s(out,n,names[i]);}
bool MachineClass(size_t i,char* out,size_t n){
    if(i>=2)return false;
    return !strcpy_s(out,n,machines[i]==uintptr_t(replacement.data())?"stock_hauler":"fixture");
}
bool MachinePos(size_t i,Vec3& p){if(i>=2)return false;p={0.,2.,zPosition[i]};return true;}
int Seat(){return seatIndex;}
bool MapRect(double&,double&,double&,double&){return false;}
bool GroundHeight(double,double,float&){return false;}
uintptr_t Fn(const Code&){return 0;}
}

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
    std::array<char,224> stageBody{};
    std::array<char,2*0x1a0> stageWheels{};
    writeAt(stageWheels.data(),0,37u);writeAt(stageBody.data(),0,37u);
    for(int i=0;i<3;++i)writeAt(stageBody.data(),0x20+i*20,1.f);
    writeAt(stageBody.data(),0x60,DirtyVehicleVec{2.,3.,4.});
    for(auto m:{first.data(),second.data()}){
        writeAt(m,0,image+0x1dd2b20);
        writeAt(m,0x1068,definition.data());
        vectorAt(m,0x1078,stageBody.data(),stageBody.size());
        vectorAt(m,0xf18,stageWheels.data(),stageWheels.size());
    }
    char channels[5*0xb0]{};unsigned index=0;
    for(auto name:{"travel","turn","brake","lift","tilt"}){
        auto& label=*reinterpret_cast<GameString*>(channels+0xb0*index++);
        assert(copy(label,name,strlen(name)));
    }
    vectorAt(definition.data(),0x6c0,channels,sizeof(channels));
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
    stationLayout=&station97682;
    dirtycore::candidate=true;dirtycore::failure=nullptr;
    game::fixture().id="2d4db417ddf2";
    assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_CONFLICT);
    game::staging3::siteEnabled=true;
    assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_READY&&capability.build==27397682);
    assert(state(DIRTY_SERVICE_WHEELS)==DIRTY_CAP_READY);
    assert(state(DIRTY_SERVICE_RUNNING_GEAR)==DIRTY_CAP_REGISTER);
    assert(state(DIRTY_SERVICE_MATERIAL_TRANSFER)==DIRTY_CAP_UNSUPPORTED);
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
    vectorAt(definition.data(),0x910,channels,sizeof(channels));
    auto label=[&](int i,const char* name){
        auto& text=*reinterpret_cast<GameString*>(channels+0xb0*i);
        assert(copy(text,name,strlen(name)));
    };
    label(0,"throttle");label(1,"steer");label(4,"attach");
    channels[4*0xb0+0x41]=1;
    for(auto m:{first.data(),second.data()}){
        writeAt(m,0,image+0x1f02630);
        writeAt(m,0x1930,definition.data());
        vectorAt(m,0x1940,stageBody.data(),stageBody.size());
        vectorAt(m,0xf20,stageWheels.data(),stageWheels.size());
    }
    assert(api->enumerate(rows,2)==2);
    a=rows[0].handle;b=rows[1].handle;
    assert(api->pose(a,0,&pose)&&pose.origin.z==4&&api->wheel(a,0,&w)&&w.touching);
    assert(DirtyLib_GetWheelOwnerV1(a,0,&owner)&&owner==0);
    assert(sim->inspect(a,&instance)==DSIM_OK && instance.wheelCount==2 && instance.bodyCount==1);
    loads[0]=-1;assert(!api->wheel(a,0,&w));loads[0]=originalLoad;
    contacts[0]=2;assert(!api->wheel(a,0,&w));contacts[0]=1;
    assert(sim->hub(a,105,0,&h)==DSIM_OK && h.center.z==9.5 && h.normalLoadN==loads[0]);
    assert(!api->axis("Test",a,"attach",1));
    label(1,"throttle");assert(!api->axis("Test",a,"throttle",1));label(1,"steer");
    assert(api->axis("Test",a,"throttle",-.4f));
    step(machines[0]);assert(dispatched==-.4f&&pedal==.4f&&cab.levers[0]==.9f);
    step(machines[1]);assert(dispatched==.9f);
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
    writeAt(first.data(),0x1930,uintptr_t(0));
    step(machines[0]);assert(dispatched==.9f&&api->atSlot(0)!=a);
    assert(sim->inspect(a,&instance)==DSIM_STALE);
    // Native trailer and hauler have no format 2 definition. Only a trailer
    // can supply the parent field. A detached or foreign child must not match.
    ++walker;tick(108);
    writeAt(first.data(),0,image+0x1f04670);
    writeAt(second.data(),0,image+0x1f052c0);
    writeAt(second.data(),0xff0,machines[0]);
    a=api->atSlot(0);b=api->atSlot(1);
    assert(a && b && api->attachment(a,1)==b && api->attachment(b,0)==a);
    writeAt(second.data(),0xff0,uintptr_t(0));
    assert(!api->attachment(a,1)&&!api->attachment(b,0));
    writeAt(second.data(),0xff0,machines[0]);writeAt(second.data(),0,image+0x1f04670);
    assert(!api->attachment(a,1)&&!api->attachment(b,0));
    siteMemory[9]=1;assert(state(DIRTY_SERVICE_ROSTER)==DIRTY_CAP_SOLO_SITE);
    puts("PASS 27397682 cab isolation, handles, bodies, wheel ownership, contacts, limits and solo checks");
}
