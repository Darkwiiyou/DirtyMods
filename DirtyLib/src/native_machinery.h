// Included inside the station adapter after vehicles.h.
namespace machineryadapter {
struct Rig {std::string owner;DirtyMachinerySpec spec;};
struct Binding {
    DirtyVehicle handle=0;
    uintptr_t definition=0;
    const Rig* rig=nullptr;
    int channels[DMACH_MAX_AXES]{};
    int issued=-1;
    DirtyMachineryCommand command{};
};
std::mutex mutex;
std::map<std::string,Rig> rigs; // immutable nodes; safe to retain after releasing mutex
std::array<Binding,dirtyvehicles::maxSlots> bindings{};
using Step=void(*)(char*,void*,float,const dirtymachinery::CabInput*);
Step original=nullptr;
bool hooked=false;
bool bind(dirtyvehicles::Instance& row,Binding& b,const Rig& rig){
    using namespace dirtymachinery;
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
    if(!dirtymachinery::name(owner)||!command)return -1;
    auto row=dirtyvehicles::resolve(handle);if(!row||!row->definition)return 0;
    const Rig* rig=nullptr;
    {std::lock_guard lock(mutex);auto it=rigs.find(row->info.vehicleClass);if(it==rigs.end())return 0;rig=&it->second;}
    if(rig->owner!=owner)return -2;
    if(!dirtymachinery::valid(rig->spec,*command))return -1;
    auto& binding=bindings[row->info.slot];
    if(binding.handle!=handle||binding.definition!=row->definition||binding.rig!=rig)
        if(!bind(*row,binding,*rig))return -2;
    binding.command=*command;binding.issued=dirtyvehicles::world.tick;return 1;
}
int clear(const char* owner,DirtyVehicle handle){
    if(!dirtymachinery::name(owner))return -1;
    auto row=dirtyvehicles::resolve(handle);if(!row)return 0;
    auto& b=bindings[row->info.slot];if(b.handle!=handle||!b.rig)return 0;
    if(b.rig->owner!=owner)return -2;b.issued=-1;return 1;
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
            auto& b=bindings[live->info.slot];
            if(b.handle!=live->info.handle||b.definition!=live->definition||!b.rig||
               !dirtymachinery::fresh(dirtyvehicles::world.tick,b.issued))break;
            auto input=cab?*cab:dirtymachinery::CabInput{};
            if(!dirtymachinery::apply(input,b.rig->spec,b.command,b.channels))break;
            bool payloadOK=true;
            if(b.command.applyPayload){dirtytiming::Scope payload(dirtytiming::meters[DPROF_PAYLOAD]);
                payloadOK=dirtymachinery::applyPayload(image,machine,world,b.rig->spec,b.command.kg);}
            if(!payloadOK){
                b.issued=-1;Log("DirtyLib machinery payload rejected for %s",b.rig->spec.vehicleClass);break;
            }
            original(machine,world,dt,cab?&input:nullptr);return;
        }
    }
    original(machine,world,dt,cab);
}
int registerRig(const char* owner,const DirtyMachinerySpec* spec){
    if(!dirtymachinery::name(owner)||!spec||!dirtymachinery::valid(*spec))return -1;
    if(!nativeReady)return 0;
    std::lock_guard lock(mutex);
    auto it=rigs.find(spec->vehicleClass);
    if(it!=rigs.end())return it->second.owner==owner && dirtymachinery::same(it->second.spec,*spec)?1:-2;
    if(rigs.size()>=64)return 0;
    if(!hooked){
        auto slot=reinterpret_cast<void**>(image+0x1d7d1f8);
        original=reinterpret_cast<Step>(image+0x1b1040);
        if(*slot!=reinterpret_cast<void*>(original))return -2;
        DWORD old=0;if(!VirtualProtect(slot,sizeof(*slot),PAGE_READWRITE,&old))return 0;
        const auto prior=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(&step),reinterpret_cast<void*>(original));
        DWORD ignored;VirtualProtect(slot,sizeof(*slot),old,&ignored);
        if(prior!=reinterpret_cast<void*>(original))return -2;hooked=true;
    }
    rigs.emplace(spec->vehicleClass,Rig{owner,*spec});return 1;
}
int bodyContact(DirtyVehicle handle,int32_t body,int32_t* touching){
    auto row=dirtyvehicles::resolve(handle);if(!row||!row->definition)return 0;
    if(!touching||body<0||body>=128)return -1;
    uintptr_t at=0;if(!dirtyvehicles::span(row->machine,0x1058,128,body,at))return -1;
    GameString material{};const uintptr_t host[]={0,row->machine,dirtyvehicles::world.session+game::B().physics};
    reinterpret_cast<void(*)(GameString*,const uintptr_t*,int)>(image+0x19a710)(&material,host,body);
    *touching=material.length>0;
    if(material.data&&material.data!=material.small)
        reinterpret_cast<void(*)(void*,size_t)>(image+0x1b55120)(material.data,material.capacity+1);
    return 1;
}
int cabToggle(DirtyVehicle handle,const char* control,int32_t* pressed){
    if(!dirtymachinery::name(control)||!pressed)return -1;
    auto row=dirtyvehicles::resolve(handle);if(!row||!row->definition)return 0;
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
