// Included inside the build-specific station adapter. Public handles never expose engine pointers.
namespace machineryadapter {bool ensureCab();}
namespace runtimeadapter {bool focused();}
template<class T> bool validRange(const Vector<T>& rows,size_t limit);
namespace dirtyvehicles {
#ifdef DIRTYLIB_VEHICLE_FIXTURE
const char* fixtureRegistry;
void fixtureBodyPose(GradePose*,const uintptr_t*,int);
#endif
constexpr unsigned maxSlots=1024;
struct Instance {
    uintptr_t machine=0, definition=0;
    DirtyVehicleInfo info{};
    DirtyVehicleVec position{}, velocity{};
    int positionTick=-1,commandTick=-1;
    bool hasVelocity=false;
    std::map<std::string,AxisValue,std::less<>> overrides;
};
struct World {
    uintptr_t session=0, walker=0;
    int tick=-1;
    std::string path;
    int seat=-1;
};
World world;
std::vector<Instance> slots;
uint64_t generation=0;
std::atomic<DWORD> messageThread{0};
// Separate from nativeReady. The old post-springs, grain and machinery
// adapters must never run under a different build's layout.
std::atomic<bool> staging{false};
std::atomic<int> axisProvider{0},poseProvider{0};
bool requested=false;

bool currentProfile(){return stationLayout==&stationStaging3;}
size_t definitionOffset(){return currentProfile()?site3::definition:staging?0x1068:0x1048;}
size_t bodyOffset(){return currentProfile()?site3::bodies:0x1078;}
size_t bodyStride(){return currentProfile()?site3::bodyStride:224;}
size_t contactStride(){return currentProfile()?site3::contactStride:0x1a0;}
size_t loadOffset(){return currentProfile()?site3::loadArray:0x128;}
size_t contactOffset(){return currentProfile()?site3::contacts:0xf18;}
uintptr_t profileTable(){return image+(currentProfile()?site3::vehicleTable:0x1dd2b20);}
bool revisionMatches() {
    if(currentProfile())return game::staging3::siteEnabled && game::Known() &&
        game::B().id && !strcmp(game::B().id,game::staging3::profile.id);
    return game::Known() && game::B().id &&
        !strcmp(game::B().id,staging?"4b79ec0bbdee":"48a77946f76f");
}
bool siteReady() {
    if((!nativeReady && !staging) || !messageThread || GetCurrentThreadId()!=messageThread) return false;
    game::Update();
    return game::OnMainThread() && revisionMatches() && game::Session();
}

bool localSolo() {
    if(!siteReady()) return false;
    unsigned char network=1, guest=1;
    int player=-1;
    return game::Read(game::B().networked,network) && !network &&
           game::Read(game::B().guest,guest) && !guest &&
           game::Read(game::B().local_player,player) && player==0;
}

bool currentWorld(World& next) {
    uintptr_t path[2]{};
    char bytes[1024]{};
    if(!localSolo() || !game::Read(game::B().creative_tick,next.tick) ||
       next.tick<0 || !game::SitePath(path) || !path[0] || path[1]==0 || path[1]>=sizeof(bytes) ||
       !game::CopyIn(path[0],bytes,path[1]) || memchr(bytes,0,path[1])) return false;
    next.session=game::Session();
    next.walker=game::Walker();
    if(currentProfile())next.seat=game::Seat();
    next.path.assign(bytes,path[1]);
    return next.walker!=0;
}

void updateWorld(World next,size_t count) {
    if(next.session!=world.session || next.walker!=world.walker || next.path!=world.path || next.tick<world.tick)
        slots.clear();
    if(currentProfile() && world.seat!=next.seat && world.seat>=0 && size_t(world.seat)<slots.size()){
        slots[world.seat].overrides.clear();
        slots[world.seat].commandTick=-1;
    }
    slots.resize(std::min(count,size_t(maxSlots)));
    world=std::move(next);
}

bool syncWorld() {
    if(GetCurrentThreadId()!=messageThread) return false;
    requested=true;
    World next;
    if(!currentWorld(next)) {updateWorld({},0); return false;}
    updateWorld(std::move(next),game::MachineCount());
    return true;
}

// Site placements can omit the class. Resolve only a unique definition and
// item ID, and reject a placement that names a different class.
const VehicleItem* uniqueProfile(Vector<VehicleItem> items,uintptr_t definition,char (&type)[81]) {
    const VehicleItem* found=nullptr;
    for(auto item=items.begin;item!=items.end;++item){
        if(item->definition!=definition)continue;
        if(found)return nullptr;
        found=item;
    }
    if(!found)return nullptr;
    const auto& id=found->id;
    char key[33]{};
    if(!id.data || !id.length || id.length>=sizeof(key) ||
       !game::CopyIn(uintptr_t(id.data),key,id.length) || strlen(key)!=id.length ||
       !identifier(key) || (type[0] && strcmp(type,key)))return nullptr;
    for(auto item=items.begin;item!=items.end;++item)
        if(item!=found && matches(item->id,key))return nullptr;
    strcpy_s(type,key);
    return found;
}

// Match the exact definition pointer to a registered format-2 vehicle before
// accessing format-2-only fields; stock machines still offer seat, ID and velocity.
uintptr_t registeredDefinition(uintptr_t machine,char (&type)[81]) {
    uintptr_t definition=0;
    if(staging){
        uintptr_t table=0;
        if(!game::ReadAt(machine,table) || table!=profileTable())return 0;
    }
    if(!game::ReadAt(machine+definitionOffset(),definition) || !definition) return 0;
    __try {
#ifdef DIRTYLIB_VEHICLE_FIXTURE
        auto registry=fixtureRegistry;
#else
        auto registry=reinterpret_cast<const char*(*)()>(image+stationLayout->items)();
#endif
        if(!registry)return 0;
        Vector<VehicleItem> items{};
        if(!decodeRows(registry+(currentProfile()?stationStaging3.itemsOffset:0x18),4096,items))return 0;
        if(!currentProfile()){
            for(auto item=items.begin;item!=items.end;++item)
                if(item->definition==definition && matches(item->id,type))return definition;
            return 0;
        }
        return uniqueProfile(items,definition,type) ? definition : 0;
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    return 0;
}

void observe(Instance& row,int slot,uintptr_t machine,char (&type)[81],const char* name) {
    // Recheck staging3 registration even if the machine pointer did not change.
    const auto definition=currentProfile()?registeredDefinition(machine,type):0;
    if(row.machine==machine && !strcmp(row.info.vehicleClass,type) && !strcmp(row.info.name,name)){
        uintptr_t current=0;
        if(currentProfile()){
            if(row.definition==definition)return;
        }else if(!staging || !row.definition ||
                 (game::ReadAt(machine+definitionOffset(),current) && current==row.definition))return;
    }
    row={};
    if(!machine) return;
    row.machine=machine;
    row.info.handle=(++generation<<10)|slot;
    row.info.slot=slot;
    strcpy_s(row.info.vehicleClass,type);
    strcpy_s(row.info.name,name);
    row.definition=currentProfile()?definition:registeredDefinition(machine,type);
}
void sample(Instance& row,DirtyVehicleVec now,int tick) {
    if(row.positionTick==tick) return;
    row.hasVelocity=row.positionTick>=0 && tick>row.positionTick;
    if(row.hasVelocity) {
        const double hz=60./(tick-row.positionTick);
        row.velocity={(now.x-row.position.x)*hz,(now.y-row.position.y)*hz,(now.z-row.position.z)*hz};
    }
    row.position=now;
    row.positionTick=tick;
}
Instance* refresh(int slot) {
    if(slot<0 || size_t(slot)>=slots.size()) return nullptr;
    auto& row=slots[slot];
    uintptr_t machine=game::Machine(slot);
    char type[81]{},name[128]{};
    if(!machine || machine==world.walker || !game::MachineClass(slot,type,sizeof type) || !game::MachineName(slot,name,sizeof name) ||
       !strcmp(type,"walker")) {row={};return nullptr;}
    observe(row,slot,machine,type,name);
    if(row.positionTick!=world.tick) {
        game::Vec3 p{};
        if(game::MachinePos(slot,p)) sample(row,{p.x,p.y,p.z},world.tick);
        else {row.hasVelocity=false;row.positionTick=-1;}
    }
    return &row;
}
Instance* resolve(DirtyVehicle handle) {
    if(!handle || !syncWorld()) return nullptr;
    auto row=refresh(int(handle&(maxSlots-1)));
    return row && row->info.handle==handle ? row : nullptr;
}
int enumerate(DirtyVehicleInfo* out,uint32_t capacity) {
    if((capacity && !out) || !syncWorld()) return -1;
    unsigned count=0;
    for(unsigned i=0;i<slots.size();++i) if(auto row=refresh(i)) {
        if(out && count<capacity) out[count]=row->info;
        ++count;
    }
    return capacity ? int(std::min(count,capacity)) : int(count);
}
DirtyVehicle atSlot(int32_t slot) {
    if(!syncWorld()) return 0;
    auto row=refresh(slot);
    return row ? row->info.handle : 0;
}
DirtyVehicle seat() {
    if(!syncWorld()) return 0;
    auto row=refresh(game::Seat());
    return row ? row->info.handle : 0;
}
// Only registered profiles and known native tools expose a carrier field.
uintptr_t attachedTo(const Instance& child) {
    uintptr_t table=0,parent=0;
    if(!child.definition){
        if(!currentProfile() || !game::ReadAt(child.machine,table))return 0;
        if(table!=image+site3::trailerTable && table!=image+site3::bucketTable &&
#ifdef DIRTYLIB_27634278
           table!=image+site3::tipperTable &&
#endif
           table!=image+site3::toolTable)return 0;
    }
    return game::ReadAt(child.machine+(currentProfile()?site3::parent:0xfc8),parent)?parent:0;
}
DirtyVehicle attachment(DirtyVehicle id,int32_t direction) {
    if(staging && !currentProfile())return 0;
    auto row=resolve(id);
    if(!row || (!currentProfile() && !row->definition) || (direction!=0 && direction!=1)) return 0;
    const auto parent=direction?0:attachedTo(*row);
    if(!direction && !parent)return 0;
    for(unsigned i=0;i<slots.size();++i) {
        if(!direction && game::Machine(i)!=parent) continue;
        auto candidate=refresh(i);
        if(!candidate || candidate==row) continue;
        if(!direction) return candidate->info.handle;
        if(attachedTo(*candidate)==row->machine)return candidate->info.handle;
    }
    return 0;
}
bool span(uintptr_t machine,uintptr_t offset,size_t stride,int index,uintptr_t& address) {
    uintptr_t bounds[3]{};
    if(index<0 || !game::ReadArrayAt(machine+offset,bounds,stride) || !bounds[0] ||
       bounds[1]<bounds[0] || bounds[2]<bounds[1]) return false;
    auto bytes=bounds[1]-bounds[0];
    if(bytes%stride || bytes>4096*stride || size_t(index)>=bytes/stride) return false;
    address=bounds[0]+size_t(index)*stride;
    return true;
}
bool readPose(uintptr_t machine,int index,DirtyVehiclePose& out) {
    uintptr_t entry=0;
    // Staging builds store synchronized axes and world position on each body.
    // See tests/factory_27290801.hpp, including raised and dumped poses.
    if(staging){
        if(!span(machine,bodyOffset(),bodyStride(),index,entry))return false;
        float axes[3][4]{};
        DirtyVehicleVec p{};
        if(!game::ReadAt(entry+0x20,axes)||!game::ReadAt(entry+0x60,p)||
           !std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return false;
        for(auto& a:axes){
            float length=a[0]*a[0]+a[1]*a[1]+a[2]*a[2];
            if(!std::isfinite(length)||fabs(length-1)>.01f)return false;
        }
        auto vec=[](const float* v){return DirtyVehicleVec{v[0],v[1],v[2]};};
        out={p,vec(axes[0]),vec(axes[1]),vec(axes[2])};
        return true;
    }
    if(!span(machine,0x1058,128,index,entry)) return false;
    __try {
        uintptr_t host[]={0,machine,world.session+0x49e0};
        alignas(32) GradePose pose{};
        using ReadPose=void(*)(GradePose*,const uintptr_t*,int);
#ifdef DIRTYLIB_VEHICLE_FIXTURE
        fixtureBodyPose(&pose,host,index);
#else
        reinterpret_cast<ReadPose>(image+0x19b300)(&pose,host,index);
#endif
        for(auto v:{pose.position,pose.right,pose.up,pose.forward})
            if(!std::isfinite(v[0])||!std::isfinite(v[1])||!std::isfinite(v[2]))return false;
        auto vec=[](const double* v){return DirtyVehicleVec{v[0],v[1],v[2]};};
        out={vec(pose.position),vec(pose.right),vec(pose.up),vec(pose.forward)};
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
int pose(DirtyVehicle id,int32_t index,DirtyVehiclePose* out) {
    auto row=resolve(id);
    return row && row->definition && out && readPose(row->machine,index,*out);
}
int position(DirtyVehicle id,DirtyVehicleVec* out) {
    auto row=resolve(id);
    if(!row || !out || row->positionTick!=world.tick) return 0;
    *out=row->position;
    return 1;
}
int velocity(DirtyVehicle id,DirtyVehicleVec* out) {
    auto row=resolve(id);
    if(!row || !out || !row->hasVelocity) return 0;
    *out=row->velocity;
    return 1;
}
bool readWheel(uintptr_t machine,int index,DirtyWheelContact& out) {
    uintptr_t contact=0,normal=0;
    uint8_t touching=0;float load=0;
    if(!span(machine,currentProfile()?site3::touchArray:0x418,1,index,contact) || !span(machine,loadOffset(),sizeof(float),index,normal) ||
       !game::ReadAt(contact,touching) || !game::ReadAt(normal,load) || !std::isfinite(load)) return false;
    if(currentProfile() && (touching>1 || load<0))return false;
    out={touching!=0,load};
    return true;
}
int wheel(DirtyVehicle id,int32_t index,DirtyWheelContact* out) {
    if(staging && !currentProfile())return 0;
    auto row=resolve(id);
    return row && row->definition && out && readWheel(row->machine,index,*out);
}
// The resolved value index is for reads. A drive channel must be a lever.
int cabChannel(uintptr_t definition,const char* name,int* resolved=nullptr) {
    uintptr_t rows[3]{};
    const size_t stride=currentProfile()?site3::controlStride:0xb0;
    if(!definition||!game::ReadArrayAt(definition+(currentProfile()?site3::controls:0x6c0),rows,stride)||!rows[0]||rows[1]<rows[0]||rows[2]<rows[1])return -1;
    const auto size=rows[1]-rows[0];
    if(!name||!size||size%stride||size>32*stride)return -1;
    if(currentProfile()){
        int channel=-1;
        for(size_t i=0;i<size/stride;++i){
            auto at=rows[0]+i*stride;
            GameString id{}; char text[33]{}; unsigned char toggle=0;
            if(!game::ReadAt(at,id)||!id.data||!id.length||id.length>=sizeof(text)||
               !game::CopyIn(uintptr_t(id.data),text,id.length)||!game::ReadAt(at+0x41,toggle))return -1;
            if(id.length==strlen(name)&&!memcmp(text,name,id.length)){
                if(channel>=0||(!resolved&&toggle))return -1;
                if(resolved&&!game::ReadAt(at+(game::B().counted_arrays?0xc8:0xa8),*resolved))return -1;
                channel=int(i);
            }
        }
        return channel;
    }
    if(size<3*0xb0)return -1;
    auto named=[&](int i,const char* text){
        GameString id{};char data[16]{};
        return game::ReadAt(rows[0]+i*0xb0,id)&&id.data&&id.length<sizeof(data)&&id.length==strlen(text)&&
            game::CopyIn(uintptr_t(id.data),data,id.length)&&!memcmp(text,data,id.length);
    };
    if(!named(0,"travel")||!named(1,"turn")||!(named(2,"service_brake")||named(2,"brake")))return -1;
    int count=size==5*0xb0&&named(3,"lift")&&named(4,"tilt")?5:3;
    for(int i=0;i<count;++i)if(named(i,name))return i;
    return -1;
}
bool declared(uintptr_t definition,const char* name) {
    __try {
        auto rows=*reinterpret_cast<const Vector<char>*>(definition+0x520);
        const auto bytes=rows.end-rows.begin;
        if(!rows.begin || bytes<0 || bytes>0xb0*256 || bytes%0xb0) return false;
        for(auto p=rows.begin;p!=rows.end;p+=0xb0)
            if(p[0x41]==0 && matches(*reinterpret_cast<const GameString*>(p),name))return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    return false;
}
bool setOverride(const char* owner,Instance& row,const char* name,float value) {
    std::lock_guard guard(registryLock);
    Key key{row.info.vehicleClass,name};
    auto global=axes.find(key);
    if(global!=axes.end() && global->second.owner!=owner) return false;
    auto [claim,inserted]=instanceClaims.try_emplace(key,owner);
    if(claim->second!=owner) return false;
    row.overrides[name]={owner,value};
    axesActive=true;
    return true;
}
int setAxis(const char* owner,DirtyVehicle id,const char* name,float value) {
    if(!identifier(owner) || !identifier(name) || !std::isfinite(value) || fabs(value)>1) return 0;
    auto row=resolve(id);
    if(!row || !row->definition)return 0;
    if(staging){
        if((currentProfile() && !runtimeadapter::focused()) ||
           cabChannel(row->definition,name)<0 || !machineryadapter::ensureCab())return 0;
    }else{
        if(!declared(row->definition,name))return 0;
        const bool ok=ensureAxisProvider();axisProvider=ok?1:-1;
        if(!ok)return 0;
    }
    return setOverride(owner,*row,name,value);
}
int clearAxis(const char* owner,DirtyVehicle id,const char* name) {
    if(!identifier(owner) || !identifier(name))return 0;
    auto row=resolve(id);
    if(!row)return 0;
    auto it=row->overrides.find(name);
    if(it==row->overrides.end() || it->second.owner!=owner)return 0;
    row->overrides.erase(it);return 1;
}
// Called by the existing named-control reader on its simulation thread.
bool value(const char* site,ptrdiff_t slot,const char* machine,const char* name,float* out) {
    if(GetCurrentThreadId()!=messageThread || !requested || world.session!=reinterpret_cast<uintptr_t>(site) ||
       slot<0 || size_t(slot)>=slots.size())return false;
    auto& row=slots[slot];
    if(row.machine!=reinterpret_cast<uintptr_t>(machine) || row.overrides.empty())return false;
    int tick=-1;
    unsigned char network=1,guest=1;
    if(!game::ReadAt(world.session+game::B().creative_tick,tick) || tick<world.tick ||
       !game::ReadAt(world.session+game::B().networked,network) || network ||
       !game::ReadAt(world.session+game::B().guest,guest) || guest || game::Walker()!=world.walker)return false;
    auto it=row.overrides.find(name);
    if(it==row.overrides.end())return false;
    *out=it->second.value;return true;
}
void releaseUnfocused() {
    if(!currentProfile() || !axesActive || runtimeadapter::focused())return;
    for(auto& row:slots){row.overrides.clear();row.commandTick=-1;}
    axesActive=false;
}
void maintain() {
    if(!requested || !syncWorld())return;
    for(size_t i=0;i<slots.size();++i)if(slots[i].machine)refresh(int(i));
}
}
