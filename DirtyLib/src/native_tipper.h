#pragma once
#include "tipper.h"
#ifdef DIRTYLIB_27634278
#include "tipper_27634278.h"
#endif

namespace dirtytipper {
inline Registry registry;
#ifdef DIRTYLIB_27634278
inline bool supported() {
    return dirtycore::candidate && runtimeadapter::initialized && !dirtycore::failure &&
           dirtyvehicles::currentProfile() && dirtyvehicles::staging && game::staging3::siteEnabled;
}

struct Pair {
    void* world;
    uintptr_t truck,bin,joint;
    uint32_t railId,binId;
    Pose local;
    bool gateArmed=false;
};
inline std::vector<Pair> pairs;
using Advance=void(*)(void*,float);
using Recover=void(*)(uintptr_t,void*,double*,float);
using Remove=void(*)(uintptr_t,void*);
inline Advance advance;
inline Recover recover;
inline Remove removeTruck,removeBin;

inline bool linked(const Pair& pair) {
    uintptr_t parent{};
    uint32_t id{};
    return game::ReadAt(pair.bin+layout::binId,id) && id==pair.binId &&
           game::ReadAt(pair.bin+site3::parent,parent) && parent==pair.truck;
}
inline bool owned(const Pair& pair) {
    uint8_t attached{};
    return linked(pair) && game::ReadAt(pair.bin+layout::binAttached,attached) && attached;
}
inline void detach(size_t index) {
    const Pair pair=pairs[index];
    pairs[index]=pairs.back();
    pairs.pop_back();
    layout::release(pair.world,pair.joint);
    if(linked(pair)){
        game::WriteAt(pair.bin+site3::parent,uintptr_t{});
        game::WriteAt(pair.bin+layout::binAttached,uint8_t{});
    }
    Log("Tipper released");
}
inline void unlink(uintptr_t item,void* world) {
    for(size_t i=pairs.size();i--;)
        if(pairs[i].world==world && (pairs[i].truck==item || pairs[i].bin==item))detach(i);
}
inline void dropTruck(uintptr_t truck,void* world) { unlink(truck,world);removeTruck(truck,world); }
inline void dropBin(uintptr_t bin,void* world) { unlink(bin,world);removeBin(bin,world); }
inline void relocate(uintptr_t truck,void* world,double* point,float yaw) {
    recover(truck,world,point,yaw);
    for(const auto& pair:pairs)if(pair.world==world && pair.truck==truck){
        Pose deck{};
        if(!owned(pair) || !layout::body(world,pair.railId) || !layout::body(world,pair.binId) ||
           !layout::engine.pose(&deck,world,pair.railId) || !rigid(deck))return;
        const Pose target=compose(deck,pair.local);
        layout::engine.place(pair.bin,world,&target);
        Log("Tipper moved with carrier");
        return;
    }
}

inline const DirtyTipperCradle* identify(size_t slot,uintptr_t def,Vector<VehicleItem> items) {
    char type[81]{};
    if(!game::MachineClass(slot,type,sizeof type))return nullptr;
    const auto found=dirtyvehicles::uniqueProfile(items,def,type);
    if(!found)return nullptr;
    const unsigned n=registry.count.load();
    for(unsigned i=0;i<n;++i){
        const auto& s=registry.rows[i].spec;
        if(!strcmp(type,s.vehicleClass) && matches(found->mod,s.modId))return &s;
    }
    return nullptr;
}

// Resolve names against this definition each pass. Array order, wheel count
// and the number of unrelated bodies can change between profile revisions.
struct Bodies {
    uintptr_t definitions{},live{};
    size_t count{};
    bool load(uintptr_t truck,uintptr_t def) {
        uintptr_t rows[3]{};
        if(!game::ReadArrayAt(def+0x20,rows,site3::bodySpecStride) || !rows[0])return false;
        count=(rows[1]-rows[0])/site3::bodySpecStride;
        definitions=rows[0];
        return count && count<=33 &&
            machineryadapter::profile::vectorData(truck+site3::bodies,count*site3::bodyStride,site3::bodyStride,live);
    }
    bool read(const char* name,Pose& pose,uint32_t& id)const {
        uintptr_t body{};
        for(size_t i=0;i<count;++i){
            if(!machineryadapter::profile::carrier(definitions+i*site3::bodySpecStride,name))continue;
            if(body)return false;
            body=live+i*site3::bodyStride;
        }
        return body && game::ReadAt(body,id) && id!=UINT32_MAX &&
               game::ReadAt(body+0x20,pose) && rigid(pose);
    }
};
inline bool ready(uintptr_t truck,uintptr_t def,const DirtyTipperCradle& s,Pose& deck,uint32_t& railId) {
    Bodies bodies;
    if(!bodies.load(truck,def) || !bodies.read(s.cradle,deck,railId))return false;
    if(s.lockControl[0]){
        int pressed{};
        if(!machineryadapter::profile::toggle(truck,def,s.lockControl,pressed) || !pressed)return false;
    }
    for(unsigned i=0;i<s.guardCount;++i){
        const auto& guard=s.guards[i];
        Pose pose{};
        uint32_t id{};
        if(!bodies.read(guard.body,pose,id) || id==railId || !home(guard,relative(deck,pose)))return false;
    }
    return true;
}

inline void capture(void* world,uintptr_t truck,uint32_t railId,const Pose& deck,
                    const DirtyTipperCradle& s,Vector<uintptr_t> bins) {
    if(pairs.size()>=dirtyvehicles::maxSlots)return;
    for(auto it=bins.begin;it!=bins.end;++it){
        const uintptr_t bin=*it;
        uintptr_t parent{};
        uint8_t attached{};
        uint32_t binId{};
        Pose pose{};
        if(!game::ReadAt(bin+layout::binAttached,attached) || attached ||
           !game::ReadAt(bin+site3::parent,parent) || parent ||
           !game::ReadAt(bin+layout::binId,binId) || binId==railId ||
           !game::ReadAt(bin+layout::binPose,pose) || !rigid(pose) || !seated(s,relative(deck,pose)))continue;
        // A recovery can move a body before its cached pose catches up. Check
        // both live poses and keep the offset that the joint will actually use.
        if(std::any_of(pairs.begin(),pairs.end(),[&](const Pair& p){return p.world==world && p.bin==bin;}))continue;
        const auto rail=layout::body(world,railId),load=layout::body(world,binId);
        Pose liveDeck{},liveBin{};
        if(!rail || !load || rail==load ||
           !layout::engine.pose(&liveDeck,world,railId) || !rigid(liveDeck) ||
           !layout::engine.pose(&liveBin,world,binId) || !rigid(liveBin))continue;
        const auto local=relative(liveDeck,liveBin);
        if(!seated(s,local))continue;
        const auto joint=layout::fixed(world,rail,load);
        if(!joint)continue;
        if(!game::WriteAt(bin+site3::parent,truck) || !game::WriteAt(bin+layout::binAttached,uint8_t{1})){
            game::WriteAt(bin+site3::parent,uintptr_t{});
            layout::release(world,joint);
            return;
        }
        pairs.push_back({world,truck,bin,joint,railId,binId,local});
        Log("Tipper secured to cradle for %s",s.vehicleClass);
        return;
    }
}

// Only an existing, still secured pair reaches this point. Consume the press
// here and let the stock Tipper simulate the lip, gate, chains and load.
inline void tailgate(Pair& pair,size_t slot,uintptr_t def,const DirtyTipperCradle& spec,
                     Vector<uintptr_t> machines) {
    int pressed{};
    if(game::Seat()!=int(slot) ||
       !machineryadapter::profile::toggle(pair.truck,def,spec.tailgateControl,pressed)){
        pair.gateArmed=false;
        return;
    }
    // Require a neutral sample after pickup, seat changes or a missing control.
    const bool toggle=pair.gateArmed && pressed;
    pair.gateArmed=!pressed;
    if(!toggle)return;

    const auto bin=std::find(machines.begin,machines.end,pair.bin);
    uintptr_t table{};
    uint8_t present{},locked{};
    if(bin==machines.end || game::Owner(slot)!=0 || game::Owner(bin-machines.begin)!=0 ||
       !game::ReadAt(pair.bin,table) || table!=image+site3::tipperTable ||
       !game::ReadAt(pair.bin+layout::hasTailgate,present) || !present ||
       !game::ReadAt(pair.bin+layout::tailgateLocked,locked) || locked>1)return;
    if(game::WriteAt(pair.bin+layout::tailgateLocked,uint8_t(!locked))){
        Log("Tipper tailgate %s for %s (carrier %zu, bin %zu)",locked?"unlocked":"locked",
            spec.vehicleClass,slot,size_t(bin-machines.begin));
        if(logFile)fflush(logFile);
    }
}

inline void update(void* world,Vector<uintptr_t> machines,Vector<VehicleItem> items) {
    // Check each machine's type once when looking for stock Tippers. Recheck
    // ownership during capture since several carriers may share this list.
    uintptr_t storage[dirtyvehicles::maxSlots];
    Vector<uintptr_t> bins{storage,storage,storage+std::size(storage)};
    for(auto it=machines.begin;it!=machines.end;++it){
        uintptr_t table{};
        if(*it && game::ReadAt(*it,table) && table==image+site3::tipperTable)
            *bins.end++ = *it;
    }
    if(bins.begin==bins.end && pairs.empty())return;
    for(auto it=machines.begin;it!=machines.end;++it){
        const auto truck=*it;
        uintptr_t table{},def{};
        if(!truck || !game::ReadAt(truck,table) || table!=image+site3::vehicleTable)continue;
        const auto spec=game::ReadAt(truck+site3::definition,def) && def ? identify(it-machines.begin,def,items) : nullptr;
        Pose deck{};
        uint32_t railId{};
        const bool closed=spec && ready(truck,def,*spec,deck,railId);
        auto pair=std::find_if(pairs.begin(),pairs.end(),[&](const Pair& p){return p.truck==truck && p.world==world;});
        if(pair!=pairs.end()){
            if(!closed || pair->railId!=railId || !owned(*pair))detach(size_t(pair-pairs.begin()));
            else if(spec->tailgateControl[0])tailgate(*pair,it-machines.begin,def,*spec,machines);
        }else if(closed)capture(world,truck,railId,deck,*spec,bins);
    }
}
inline void checkSite(void* world) {
    if(!registry.count || !dirtyvehicles::localSolo() ||
       uintptr_t(world)!=game::Session()+game::B().physics)return;
    Vector<uintptr_t> machines{};
    if(decodeRows(reinterpret_cast<void*>(game::FieldAddress(game::Session(),game::B().machines)),
                  dirtyvehicles::maxSlots,machines))update(world,machines,profileItems());
}
inline void step(void* world,float dt) {
    checkSite(world);
    advance(world,dt);
}
inline bool install() {
    using namespace layout;
    if(!matchesImage(image,image))return false;
    try { pairs.reserve(dirtyvehicles::maxSlots); }
    catch(...) { return false; }
    bind(image);
    // Install the step last. Nothing can attach before all cleanup paths exist.
    return dirtyrelay::install(image,truckDrop,truckHead,8,dropTruck,removeTruck) &&
           dirtyrelay::install(image,binDrop,binHead,8,dropBin,removeBin) &&
           dirtyrelay::install(image,placeTruck,placeHead,9,relocate,recover) &&
           dirtyrelay::install(image,physicsTick,tickHead,8,step,advance);
}
inline DirtyVehicle carried(DirtyVehicle carrier) {
    if(!registry.count)return 0;
    const auto row=dirtyvehicles::resolve(carrier);
    if(!row || !row->definition)return 0;
    for(const auto& pair:pairs){
        if(pair.truck!=row->machine || uintptr_t(pair.world)!=dirtyvehicles::world.session+game::B().physics)continue;
        for(size_t i=0;i<dirtyvehicles::slots.size();++i)
            if(game::Machine(i)==pair.bin && owned(pair)){
                const auto child=dirtyvehicles::refresh(int(i));
                return child?child->info.handle:0;
            }
    }
    return 0;
}
#else
inline bool supported(){return false;}
inline DirtyVehicle carried(DirtyVehicle){return 0;}
#endif

inline int registerCradle(const char* owner,const DirtyTipperCradle* spec) {
    // Earlier v1 clients end at guards. Never read past their record.
    constexpr auto originalSize=offsetof(DirtyTipperCradle,tailgateControl);
    if(!dirtymachinery::name(owner) || !spec ||
       (spec->size!=originalSize && spec->size!=sizeof(*spec)))return -1;
    DirtyTipperCradle request{};
    std::memcpy(&request,spec,spec->size);
    request.size=sizeof(request);
    if(!valid(request))return -1;
#ifdef DIRTYLIB_27634278
    if(dirtycore::awaitSite() && supported())return registry.add(owner,request,install);
#endif
    return 0;
}
}
extern "C" __declspec(dllexport) const DirtyTipperApi* DirtyLib_GetTipperAPI(uint32_t version) {
    static const DirtyTipperApi api{sizeof(api),1,dirtytipper::registerCradle,dirtytipper::carried};
    return version==1 ? &api : nullptr;
}
