#pragma once
#include "road.h"

namespace dirtyroad {
bool supported(){
    return dirtywork::supported()&&site3::diagnosticsEnabled&&site3::machineryEnabled;
}
#ifndef DIRTYLIB_27397682
namespace layout {
#ifdef DIRTYLIB_27489676
constexpr uintptr_t physicsWorld=0x48a8c0, bodyPose=0x48cd90, setBinPose=0x324010;
constexpr uintptr_t jointTable=0x1f47200, makeJoint=0x17e04e0, addJoint=0x488130;
constexpr uintptr_t removeJoint=0x17d7420, jointSlot=0x1f1ccb0, jointType=0x1f471f0;
constexpr uintptr_t truckDrop=0x1c6c80, binDrop=0x31f710, placeTruck=0x204ca0;
constexpr uintptr_t physicsTick=0x48fea0, assemblyReturn=0x1fd169, gearboxReturn=0x1d5a3c;
constexpr uintptr_t gearbox=0x3b6380, assembly=0x3dd7c0;
constexpr size_t rig=0x1a50, driveSpec=0xdb0, binId=0x14f0, binPose=0x1500, binAttached=0x1560;
constexpr unsigned char binStack=0x70, placeLow=0x30, placeHigh=2, savedVector=0x90;
inline bool callersMatch(){
    return site3::bytes(image,0x1fd164,"\xe8\x57\x06\x1e\x00")&&
           site3::bytes(image,0x1d5a37,"\xe8\x44\x09\x1e\x00");
}
#else
constexpr uintptr_t physicsWorld=0x480500, bodyPose=0x4829d0, setBinPose=0x31a590;
constexpr uintptr_t jointTable=0x1f2ef10, makeJoint=0x17ca120, addJoint=0x47dd70;
constexpr uintptr_t removeJoint=0x17c1060, jointSlot=0x1f049f0, jointType=0x1f2ef00;
constexpr uintptr_t truckDrop=0x1c3d80, binDrop=0x315c90, placeTruck=0x1fee80;
constexpr uintptr_t physicsTick=0x485ae0, assemblyReturn=0x1f730f, gearboxReturn=0x1d257c;
constexpr uintptr_t gearbox=0x3ac6c0, assembly=0x3d38c0;
constexpr size_t rig=0x1980, driveSpec=0xce0, binId=0x14a0, binPose=0x14c0, binAttached=0x1520;
constexpr unsigned char binStack=0x30, placeLow=0x40, placeHigh=1, savedVector=0x10;
inline bool callersMatch(){
    return site3::bytes(image,0x1f730a,"\xe8\xb1\xc5\x1d\x00")&&
           site3::bytes(image,0x1d2577,"\xe8\x44\xa1\x1d\x00");
}
#endif
}
using dirtygear::field;
using dirtygear::Span;
inline bool solo(uintptr_t site){
    auto& b=game::B();
    unsigned char network=1,guest=1;
    return game::ReadAt(site+b.networked,network)&&!network&&game::ReadAt(site+b.guest,guest)&&!guest;
}
inline bool bodyMatches(char* bodies,const DirtyRoadBody& part){
    return dirtygear::matches(field<dirtygear::String>(bodies,part.index*site3::bodySpecStride),part.name);
}
inline bool partsMatch(char* bodies,const DirtyRoadSpec& s){
    for(auto& p:s.pivots)if(p.index&&!bodyMatches(bodies,p))return false;
    return true;
}
inline bool partsMatch(char* bodies,const DirtyTipperSpec& s){
    return bodyMatches(bodies,s.cradle)&&bodyMatches(bodies,s.arm)&&bodyMatches(bodies,s.jib);
}
template<class T> const T* identify(const Registry<T>& specs,char* def,Vector<VehicleItem> items){
    if(!def)return nullptr;
    const VehicleItem* item=nullptr;
    for(auto it=items.begin;it!=items.end;it++)if(it->definition==uintptr_t(def)){
        if(item)return nullptr;
        item=it;
    }
    if(!item)return nullptr;
    auto n=specs.count.load();
    for(unsigned i=0;i<n;i++){
        auto& s=specs.rows[i].spec;
        const auto& t=s.target;
        if(!matches(item->id,t.vehicleClass)||!matches(item->mod,t.modId))continue;
        auto bodies=field<Vector<char>>(def,0x20);
        size_t bytes=t.bodyCount*site3::bodySpecStride;
        if(validRange(bodies,bytes)&&bodies.begin&&size_t(bodies.end-bodies.begin)==bytes&&
           dirtygear::matches(field<dirtygear::String>(bodies.begin,0),t.rootName)&&partsMatch(bodies.begin,s))return &s;
    }
    return nullptr;
}
inline char* liveBodies(char* m,const DirtyRoadTarget& t){
    auto rows=field<Vector<char>>(m,site3::bodies);
    size_t bytes=t.bodyCount*site3::bodyStride;
    return validRange(rows,bytes)&&rows.begin&&size_t(rows.end-rows.begin)==bytes?rows.begin:nullptr;
}

// The game constructs four pairs. Keep the imported definition intact.
struct alignas(16) Wheel {float x,y,z,w,lock;unsigned char rest[28];};
static_assert(sizeof(Wheel)==48);
struct Binding {int node,wheel,halfTurn;};
using Build=int(*)(char*,void*,uint32_t,Span<Wheel>*,int);
using Drive=void(*)(char*,void*,float,void*,char*,void*,uint32_t,bool);
inline Build build;
inline Drive drive;
inline Vector<Binding> bindings(char* def){
    auto rig=field<char*>(def,layout::rig);
    return rig?field<Vector<Binding>>(rig,0x198):Vector<Binding>{};
}
inline bool onTrack(const DirtyRoadSpec& s,unsigned i,float x){
    return std::abs(x-(i%2?s.halfTrack:-s.halfTrack))<.001f;
}
inline bool station(const DirtyRoadSpec& s,unsigned i,float x,float z){
    return onTrack(s,i,x)&&std::abs(z-s.axleZ[i/2])<.001f;
}
inline bool prepare(const DirtyRoadSpec& s,const Span<Wheel>& list,Vector<Binding> rig,Wheel (&rows)[10]){
    if(!validRange(Vector<Wheel>{list.begin,list.end,list.capacity},8)||!list.begin||list.end-list.begin!=8)return false;
    for(int i=0;i<8;i++){
        auto w=list.begin[i];
        if(!station(s,i,w.x,w.z))return false;
        w.lock=s.pivots[i].index?s.steeringDegrees:0;
        rows[i]=w;
    }
    if(s.axleCount==4)return true;
    if(!validRange(rig,10)||!rig.begin||rig.end-rig.begin!=10)return false;
    for(int i=0;i<10;i++){
        auto& r=rig.begin[i];
        if(r.node!=s.nodes[i]||(r.wheel!=i&&r.wheel!=i%8))return false;
    }
    for(int i=8;i<10;i++){
        rows[i]=rows[i-2];
        rows[i].z=rows[i].w=s.axleZ[4];
        rows[i].lock=0;
        rig.begin[i].wheel=i;
    }
    return true;
}
__declspec(noinline) inline int assemble(char* m,void* world,uint32_t root,Span<Wheel>* list,int count){
    if(uintptr_t(_ReturnAddress())==image+layout::assemblyReturn&&count==8&&list&&wheels.count){
        auto def=field<char*>(m,site3::definition);
        auto s=identify(wheels,def,profileItems());
        Wheel rows[10]{};
        auto site=game::Session();
        if(s&&(!site||solo(site))&&prepare(*s,*list,s->axleCount==5?bindings(def):Vector<Binding>{},rows)){
            int total=int(s->axleCount*2);
            Span<Wheel> all{rows,rows+total,rows+total};
            Log("Road wheels: %s, %d contacts",s->target.vehicleClass,total);
            return build(m,world,root,&all,total);
        }
    }
    return build(m,world,root,list,count);
}
inline bool compatible(const DirtyRoadSpec& s,Vector<char> contacts){
    if(!validRange(contacts,4160)||!contacts.begin||contacts.end-contacts.begin!=s.axleCount*2*416)return false;
    unsigned shifted=0;
    float y[10],z[10];
    for(unsigned i=0;i<s.axleCount*2;i++){
        auto c=contacts.begin+i*416;
        float x=field<float>(c,16);
        y[i]=field<float>(c,20);
        z[i]=field<float>(c,24);
        if(!onTrack(s,i,x)||!std::isfinite(y[i])||!std::isfinite(z[i]))return false;
        if(std::abs(z[i]-s.axleZ[i/2])>=.001f)shifted|=1u<<i;
    }
    // A walking beam pitches independently on each side. Its mounts keep
    // their midpoint along the frame and their distance in the YZ plane.
    // Only the four imported axles can form pairs. The extra axle is fixed.
    for(unsigned i=0;shifted&&i<8;i++){
        if(!(shifted&(1u<<i)))continue;
        for(unsigned j=i+2;j<8;j+=2){
            if(!(shifted&(1u<<j)))continue;
            float a=s.axleZ[i/2],b=s.axleZ[j/2],dz=z[i]-z[j];
            if(dz*(a-b)<=0||std::abs((z[i]-a)+(z[j]-b))>=.001f)continue;
            if(std::abs(std::hypot(y[i]-y[j],dz)-std::abs(a-b))>=.001f)continue;
            shifted&=~((1u<<i)|(1u<<j));
            break;
        }
        if(shifted&(1u<<i))return false;
    }
    return shifted==0;
}
inline void steer(const DirtyRoadSpec& s,char* bodies,char* contacts){
    float limit=s.steeringDegrees*radians;
    for(unsigned i=0;i<s.axleCount*2;i++){
        unsigned index=i<8?s.pivots[i].index:0;
        float angle=0;
        if(index){
            auto pivot=bodies+index*site3::bodyStride;
            float x=0,z=0;
            for(int k=0;k<3;k++){
                float f=field<float>(pivot,64+4*k);
                x+=f*field<float>(bodies,32+4*k);
                z+=f*field<float>(bodies,64+4*k);
            }
            if(z>0&&std::isfinite(z)&&std::isfinite(x))angle=std::clamp(std::atan2(x,z),-limit,limit);
        }
        field<float>(contacts+i*416,0xb4)=angle;
    }
}
__declspec(noinline) inline void road(char* m,void* world,float dt,void* input,char* spec,void* state,uint32_t body,bool held){
    if(uintptr_t(_ReturnAddress())==image+layout::gearboxReturn&&wheels.count){
        auto def=field<char*>(m,site3::definition);
        auto contacts=field<Vector<char>>(m,site3::contacts);
        auto s=identify(wheels,def,profileItems());
        auto bodies=s?liveBodies(m,s->target):nullptr;
        if(bodies&&spec==def+layout::driveSpec&&field<int>(spec,20)==4&&compatible(*s,contacts)){
            alignas(16) char packet[64];
            std::memcpy(packet,spec,sizeof(packet));
            field<int>(packet,20)=int(s->axleCount);
            drive(m,world,dt,input,packet,state,body,held);
            steer(*s,bodies,contacts.begin);
            return;
        }
    }
    drive(m,world,dt,input,spec,state,body,held);
}
inline bool installWheels(){
    constexpr unsigned char assembly[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0xc8,2,0,0};
    constexpr unsigned char gearbox[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0xe8,0,0,0};
    return layout::callersMatch()&&
        dirtyrelay::install(image,layout::gearbox,gearbox,8,road,drive)&&
        dirtyrelay::install(image,layout::assembly,assembly,8,assemble,build);
}
#include "native_cradle.h"
#endif
inline int registerWheels(const char* owner,const DirtyRoadSpec* s){
#ifndef DIRTYLIB_27397682
    if(dirtycore::awaitSite()&&supported())return wheels.add(owner,s,installWheels);
#endif
    return 0;
}
inline int registerCradle(const char* owner,const DirtyTipperSpec* s){
#ifndef DIRTYLIB_27397682
    if(dirtycore::awaitSite()&&supported())return cradles.add(owner,s,cradle::install);
#endif
    return 0;
}
}
extern "C" __declspec(dllexport) const DirtyRoadApi* DirtyLib_GetRoadAPI(uint32_t version){
    static const DirtyRoadApi api{sizeof(api),1,dirtyroad::registerWheels,dirtyroad::registerCradle};
    return version==1?&api:nullptr;
}
