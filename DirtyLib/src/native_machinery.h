// Included inside the station adapter after vehicles.h.
namespace machineryadapter {
// Both profile calls cross aligned instruction blocks on this build. The
// common routines also serve stock vehicles. Only handle the profile caller.
__declspec(noinline) void assembleProfile(char* m,void* world,uint32_t root,dirtygear::Span<dirtygear::Center>* a,
                                        dirtygear::Span<dirtygear::Center>* b,void* tune){
    if(uintptr_t(_ReturnAddress())==image+site3::gearAssembleReturn)dirtygear::rear(m,world,root,a,b,tune);
    else dirtygear::nativeAssemble(m,world,root,a,b,tune);
}
__declspec(noinline) void finishProfile(char* m,dirtygear::Span<uint32_t>* bodies){
    if(uintptr_t(_ReturnAddress())==image+site3::gearFinishReturn)dirtygear::finish(m,bodies);
    else dirtygear::nativeFinish(m,bodies);
}
#if defined(DIRTYLIB_27700264) || defined(DIRTYLIB_27678834)
// Two pushes, stack allocation and the complete LEA of the body ID array.
constexpr unsigned char finish[]={0x56,0x53,0x48,0x83,0xec,0x48,0x48,0x8d,0x81,0xc8,0x0f,0,0,0x49,0x89,0xc9};
constexpr size_t finishBytes=13;
#else
constexpr unsigned char finish[]={0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,game::staging3::profile.counted_arrays?0x42:0x6a,0x08};
constexpr size_t finishBytes=10;
#endif
constexpr unsigned char assemble[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,site3::dec26?0xb8:game::staging3::profile.counted_arrays?0xa8:0x98};
bool profileGearMatches(uintptr_t base){
    if(!base ||
#ifdef DIRTYLIB_27700264
       !site3::bytes(base,0x1f717b,"\xe8\x40\xc7\x21\x00") ||
       !site3::bytes(base,0x1f9ee1,"\x49\x8d\x87\x60\x0d\x00\x00\x44") ||
       !site3::bytes(base,0x1f9f10,"\xe8\x7b\x53\x1a\x00"))return false;
#elif defined(DIRTYLIB_27678834)
       !site3::bytes(base,0x21806e,"\xe8\xbd\xc2\x1d\x00") ||
       !site3::bytes(base,0x21a609,"\x49\x8d\x84\x24\x50\x0d\x00\x00") ||
       !site3::bytes(base,0x21a636,"\xe8\x55\x1f\x17\x00"))return false;
#elif defined(DIRTYLIB_27634278)
       !site3::bytes(base,0x211174,"\xe8\xb7\x9e\x1d\x00") ||
       !site3::bytes(base,0x21337d,"\x49\x8d\x84\x24\x50\x0d\x00\x00") ||
       !site3::bytes(base,0x2133ab,"\xe8\x20\x0b\x17\x00"))return false;
#elif defined(DIRTYLIB_27601761)
       !site3::bytes(base,0x20f6f4,"\xe8\x37\x56\x1d\x00") ||
       !site3::bytes(base,0x2118fd,"\x49\x8d\x84\x24\x50\x0d\x00\x00") ||
       !site3::bytes(base,0x21192b,"\xe8\xe0\xc5\x16\x00"))return false;
#elif defined(DIRTYLIB_27535554)
       !site3::bytes(base,0x218d4b,"\xe8\xa0\xe1\x1b\x00") ||
       !site3::bytes(base,0x21adbe,"\x49\x8d\x85\x60\x0d\x00\x00") ||
       !site3::bytes(base,0x21adea,"\xe8\xd1\x8f\x15\x00"))return false;
#elif defined(DIRTYLIB_27397682)
       !site3::bytes(base,0x1f7cad,"\xe8\x3e\x9c\x1a\x00") ||
       !site3::bytes(base,0x1f945f,"\x48\x8d\x86\x58\x09\x00\x00") ||
       !site3::bytes(base,0x1f948e,"\xe8\x6d\x43\x14\x00"))return false;
#else
       !site3::bytes(base,0x1fa713, "\xe8\xb8\x0c\x1b\x00") ||
       !site3::bytes(base,0x1fb159, "\x48\x8d\x86\x78\x0a\x00\x00") ||
       !site3::bytes(base,0x1fb185, "\xe8\x36\xbe\x14\x00"))return false;
#endif
    return !memcmp(reinterpret_cast<const void*>(base+site3::gearFinish),finish,sizeof(finish)) &&
           !memcmp(reinterpret_cast<const void*>(base+site3::gearAssemble),assemble,sizeof(assemble));
}
bool installProfileGear(){
    if(!game::staging3::siteEnabled || !dirtyvehicles::currentProfile() || !profileGearMatches(image))return false;
    dirtygear::layout={site3::bodySpecStride,site3::bodyStride,0xb4,site3::gearTune,site3::definition,site3::bodies,site3::contacts,stationStaging3.itemsOffset,stationStaging3.counted,site3::contactStride};
    dirtygear::registry=reinterpret_cast<dirtygear::Registry>(image+stationStaging3.items);
    static const bool active=dirtyrelay::install(image,site3::gearFinish,finish,finishBytes,finishProfile,dirtygear::nativeFinish) &&
                             dirtyrelay::install(image,site3::gearAssemble,assemble,8,assembleProfile,dirtygear::nativeAssemble);
    return active;
}


#include "machinery_27397682.h"
bool available(){
    return nativeReady||(dirtyvehicles::staging&&dirtyvehicles::currentProfile()&&
        game::staging3::siteEnabled&&site3::machineryEnabled);
}
struct Rig {std::string owner;DirtyMachinerySpec spec;};
struct Binding {
    DirtyVehicle handle=0;
    uintptr_t definition=0;
    const Rig* rig=nullptr;
    int channels[DMACH_MAX_AXES]{};
    profile::Payload payload{};
    DirtyMachineryCommand command{};
};
std::mutex mutex;
std::map<std::string,Rig> rigs; // immutable nodes; safe to retain after releasing mutex
std::array<Binding,dirtyvehicles::maxSlots> bindings{};
using Step=void(*)(char*,void*,float,const dirtymachinery::CabInput*);
Step original=nullptr;
std::atomic<bool> hooked{false},cabConflict{false};
bool bind(dirtyvehicles::Instance& row,Binding& b,const Rig& rig){
    using namespace dirtymachinery;
    if(dirtyvehicles::currentProfile()){
        Binding next;
        if(!profile::bind(row,rig.spec,next.channels))return false;
        next.handle=row.info.handle;next.definition=row.definition;next.rig=&rig;
        b=next;return true;
    }
    auto def=reinterpret_cast<char*>(row.definition);
    if(!def)return false;
    auto bodies=field<Span<char>>(def,0x20),controls=field<Span<char>>(def,0x520);
    if(!bodies.begin||bodies.end-bodies.begin!=ptrdiff_t(rig.spec.bodyCount)*0x130||!controls.begin||
       controls.end<controls.begin||controls.end-controls.begin>32*0xb0||(controls.end-controls.begin)%0xb0)return false;
    Binding next;next.handle=row.info.handle;next.definition=row.definition;next.rig=&rig;
    for(unsigned i=0;i<rig.spec.axisCount;++i){
        next.channels[i]=-1;
        for(auto p=controls.begin;p!=controls.end;p+=0xb0)
            if(matches(field<String>(p,0),rig.spec.axes[i]) && p[0x41]==0)next.channels[i]=int((p-controls.begin)/0xb0);
        if(next.channels[i]<0)return false;
    }
    for(unsigned i=0;i<rig.spec.carrierCount;++i){const auto& c=rig.spec.carriers[i];
        auto p=bodies.begin+c.body*0x130;
        if(!matches(field<String>(p,0),c.name)||!field<uint8_t>(p,0xb0))return false;
    }
    b=next;return true;
}
int submit(const char* owner,DirtyVehicle handle,const DirtyMachineryCommand* command){
    if(!available())return 0;
    if(!dirtymachinery::name(owner)||!command)return -1;
    auto row=dirtyvehicles::resolve(handle);if(!row||!row->definition)return 0;
    const Rig* rig=nullptr;
    {std::lock_guard lock(mutex);auto it=rigs.find(row->info.vehicleClass);if(it==rigs.end())return 0;rig=&it->second;}
    if(rig->owner!=owner)return -2;
    if(!dirtymachinery::valid(rig->spec,*command))return -1;
    auto& binding=bindings[row->info.slot];
    if(binding.handle!=handle||binding.definition!=row->definition||binding.rig!=rig)
        if(!bind(*row,binding,*rig))return -2;
    if(dirtyvehicles::currentProfile()){
        if(!runtimeadapter::focused())return 0;
        if(command->applyPayload&&!rig->spec.carrierCount)return -1;
        axesActive=true;
    }
    binding.command=*command;row->commandTick=dirtyvehicles::world.tick;return 1;
}
int clear(const char* owner,DirtyVehicle handle){
    if(!available())return 0;
    if(!dirtymachinery::name(owner))return -1;
    auto row=dirtyvehicles::resolve(handle);if(!row)return 0;
    auto& b=bindings[row->info.slot];if(b.handle!=handle||!b.rig)return 0;
    if(b.rig->owner!=owner)return -2;
    row->commandTick=-1;return 1;
}
bool fresh(const dirtyvehicles::Instance& row,const Binding& b){
    return b.handle==row.info.handle&&b.definition==row.definition&&b.rig&&
           dirtymachinery::fresh(dirtyvehicles::world.tick,row.commandTick);
}
void lever(dirtymachinery::CabInput& input,int channel,const char* name,float value){
    input.levers[channel]=value;
    if(!channel&&(!dirtyvehicles::currentProfile()||!strcmp(name,"travel")||!strcmp(name,"throttle"))){
        const float pedal=std::abs(value);
        std::memcpy(input.base+0x3c,&pedal,sizeof(pedal));
    }
}
bool stagingInput(dirtyvehicles::Instance& row,void* world,const dirtymachinery::CabInput* cab,
                  dirtymachinery::CabInput& copy){
    if(!row.definition)return false;
    dirtyvehicles::releaseUnfocused();
    auto& b=bindings[row.info.slot];
    const bool rig=available()&&fresh(row,b);
    if(!rig&&row.overrides.empty())return false;
    if(cab){
        if(!game::CopyIn(uintptr_t(cab),&copy,sizeof(copy)))return false;
        for(const auto& axis:row.overrides){
            int channel=dirtyvehicles::cabChannel(row.definition,axis.first.c_str());
            if(channel<0)return false;
            lever(copy,channel,axis.first.c_str(),axis.second.value);
        }
    }
    if(rig){
        const auto& spec=b.rig->spec;
        if(b.command.applyPayload){
            dirtytiming::Scope payload(dirtytiming::meters[DPROF_PAYLOAD]);
            if(!profile::applyPayload(row,uintptr_t(world),spec,b.command.kg,b.payload)){
                row.commandTick=-1;
                Log("DirtyLib machinery payload rejected for %s",spec.vehicleClass);return false;
            }
        }
        if(cab)for(unsigned i=0;i<spec.axisCount;++i)if(b.command.axisMask&(1u<<i))
            lever(copy,b.channels[i],spec.axes[i],b.command.axes[i]);
    }
    return cab!=nullptr;
}
void step(char* machine,void* world,float dt,const dirtymachinery::CabInput* cab){
    dirtytiming::Scope measured(dirtytiming::meters[DPROF_MACHINE_STEP]);
    // Fail through to the engine on unknown/stale/non-solo instances. The
    // native input object is copied; the engine's caller-owned data is untouched.
    if(game::OnMainThread() && dirtyvehicles::syncWorld() &&
       uintptr_t(world)==dirtyvehicles::world.session+game::B().physics){
        for(auto& row:dirtyvehicles::slots){
            if(row.machine!=uintptr_t(machine)||!row.info.handle)continue;
            auto* live=dirtyvehicles::refresh(row.info.slot);
            if(!live)break;
            if(dirtyvehicles::staging){
                struct alignas(32) YardInput {
                    dirtymachinery::CabInput input;
                    char padding[512-sizeof(input)];
                } copy{};
                static_assert(sizeof(copy)==512);
                if(!stagingInput(*live,world,cab,copy.input))break;
                original(machine,world,dt,&copy.input);
                return;
            }
            auto& b=bindings[live->info.slot];
            if(!fresh(*live,b))break;
            auto input=cab?*cab:dirtymachinery::CabInput{};
            if(!dirtymachinery::apply(input,b.rig->spec,b.command,b.channels))break;
            bool payloadOK=true;
            if(b.command.applyPayload){dirtytiming::Scope payload(dirtytiming::meters[DPROF_PAYLOAD]);
                payloadOK=dirtymachinery::applyPayload(image,machine,world,b.rig->spec,b.command.kg);}
            if(!payloadOK){
                live->commandTick=-1;Log("DirtyLib machinery payload rejected for %s",b.rig->spec.vehicleClass);break;
            }
            original(machine,world,dt,cab?&input:nullptr);return;
        }
    }
    original(machine,world,dt,cab);
}
int attachCab(){
    if(hooked)return 1;
    // The staging factory fixture checks the format-2 table and physics
    // method separately. Both staging services share this slot.
    const bool staging=dirtyvehicles::staging;
    auto slot=reinterpret_cast<void**>(staging?dirtyvehicles::profileTable()+3*sizeof(void*):image+0x1d7d1f8);
    original=reinterpret_cast<Step>(image+(dirtyvehicles::currentProfile()?site3::step:staging?0x1ca4c0:0x1b1040));
    if(*slot!=reinterpret_cast<void*>(original)){cabConflict=true;return -2;}
    DWORD old=0;if(!VirtualProtect(slot,sizeof(*slot),PAGE_READWRITE,&old)){cabConflict=true;return 0;}
    const auto prior=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(&step),reinterpret_cast<void*>(original));
    DWORD ignored;VirtualProtect(slot,sizeof(*slot),old,&ignored);
    if(prior!=reinterpret_cast<void*>(original)){cabConflict=true;return -2;}
    cabConflict=false;hooked=true;return 1;
}
bool ensureCab(){
    std::lock_guard lock(mutex);
    return dirtyvehicles::staging && attachCab()==1;
}
int registerRig(const char* owner,const DirtyMachinerySpec* spec){
    if(!dirtymachinery::name(owner)||!spec||!dirtymachinery::valid(*spec))return -1;
    if(!dirtycore::awaitSite()||!available())return 0;
    if(dirtyvehicles::currentProfile()&&strlen(spec->vehicleClass)>32)return -1;
    std::scoped_lock lock(mutex,registryLock);
    auto it=rigs.find(spec->vehicleClass);
    if(it!=rigs.end())return it->second.owner==owner && dirtymachinery::same(it->second.spec,*spec)?1:-2;
    if(rigs.size()>=64)return 0;
    // Reserve every declared channel together, including the vehicle API.
    if(dirtyvehicles::currentProfile())for(unsigned i=0;i<spec->axisCount;++i){
        auto claim=instanceClaims.find({spec->vehicleClass,spec->axes[i]});
        if(claim!=instanceClaims.end()&&claim->second!=owner)return -2;
    }
    const int ready=attachCab();
    if(ready!=1)return ready;
    if(dirtyvehicles::currentProfile())for(unsigned i=0;i<spec->axisCount;++i)
        instanceClaims.try_emplace(Key{spec->vehicleClass,spec->axes[i]},owner);
    rigs.emplace(spec->vehicleClass,Rig{owner,*spec});return 1;
}
int bodyContact(DirtyVehicle handle,int32_t body,int32_t* touching){
    if(!available())return 0;
    auto row=dirtyvehicles::resolve(handle);if(!row||!row->definition)return 0;
    if(!touching||body<0||body>=128)return -1;
    if(dirtyvehicles::currentProfile())return profile::contact(*row,body,*touching);
    uintptr_t at=0;if(!dirtyvehicles::span(row->machine,0x1058,128,body,at))return -1;
    GameString material{};const uintptr_t host[]={0,row->machine,dirtyvehicles::world.session+game::B().physics};
    reinterpret_cast<void(*)(GameString*,const uintptr_t*,int)>(image+0x19a710)(&material,host,body);
    *touching=material.length>0;
    if(material.data&&material.data!=material.small)
        reinterpret_cast<void(*)(void*,size_t)>(image+0x1b55120)(material.data,material.capacity+1);
    return 1;
}
int cabToggle(DirtyVehicle handle,const char* control,int32_t* pressed){
    if(!available())return 0;
    if(!dirtymachinery::name(control)||!pressed)return -1;
    auto row=dirtyvehicles::resolve(handle);if(!row||!row->definition)return 0;
    if(dirtyvehicles::currentProfile())return profile::toggle(row->machine,row->definition,control,*pressed);
    using namespace dirtymachinery;
    auto def=reinterpret_cast<char*>(row->definition),machine=reinterpret_cast<char*>(row->machine);
    const auto controls=field<Span<char>>(def,0x520);const auto values=field<Span<float>>(machine,0x10a0);
    if(!controls.begin||controls.end<controls.begin||controls.end-controls.begin>32*0xb0||
       (controls.end-controls.begin)%0xb0||!values.begin||values.end<values.begin||values.end-values.begin>256)return 0;
    for(auto p=controls.begin;p!=controls.end;p+=0xb0)if(matches(field<String>(p,0),control)){
        const auto i=field<int>(p,0xa8);if(i<0||i>=values.end-values.begin||!std::isfinite(values.begin[i]))return 0;
        *pressed=values.begin[i]>.5f;return 1;
    }
    return 0;
}
}
