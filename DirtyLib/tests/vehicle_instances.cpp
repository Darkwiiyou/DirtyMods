// Exercise the exported C table and the production control reader on native-shaped
// machine/definition/roster storage. The two engine function calls use test doubles.
#define DIRTYLIB_VEHICLE_FIXTURE
#include "../src/station.cpp"
#include <array>
#include <cassert>

namespace {
std::vector<char> siteMemory(0x20000),first(0x1200),second(0x1200),replacement(0x1200);
std::vector<char> definition(0x900),control(0xb0),registry(0x40);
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
const Build& B(){
    static const Build b=[](){Build v{};v.id="48a77946f76f";v.networked=8;v.guest=9;v.local_player=12;
        v.site_path=16;v.creative_tick=32;return v;}();
    return b;
}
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
}
