#pragma once
#include "road.h"

namespace dirtyroad {
bool supported(){
    return dirtywork::supported()&&site3::diagnosticsEnabled&&site3::machineryEnabled;
}
#ifndef DIRTYLIB_27397682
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
    auto rig=field<char*>(def,0x1980);
    return rig?field<Vector<Binding>>(rig,0x198):Vector<Binding>{};
}
inline bool station(const DirtyRoadSpec& s,unsigned i,float x,float z){
    return std::abs(x-(i%2?s.halfTrack:-s.halfTrack))<.001f&&std::abs(z-s.axleZ[i/2])<.001f;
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
    if(uintptr_t(_ReturnAddress())==image+0x1f730f&&count==8&&list&&wheels.count){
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
    for(unsigned i=0;i<s.axleCount*2;i++){
        auto c=contacts.begin+i*416;
        if(!station(s,i,field<float>(c,16),field<float>(c,24)))return false;
    }
    return true;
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
    if(uintptr_t(_ReturnAddress())==image+0x1d257c&&wheels.count){
        auto def=field<char*>(m,site3::definition);
        auto contacts=field<Vector<char>>(m,site3::contacts);
        auto s=identify(wheels,def,profileItems());
        auto bodies=s?liveBodies(m,s->target):nullptr;
        if(bodies&&spec==def+0xce0&&field<int>(spec,20)==4&&compatible(*s,contacts)){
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
    return site3::bytes(image,0x1f730a,"\xe8\xb1\xc5\x1d\x00")&&site3::bytes(image,0x1d2577,"\xe8\x44\xa1\x1d\x00")&&
        dirtyrelay::install(image,0x3ac6c0,gearbox,8,road,drive)&&
        dirtyrelay::install(image,0x3d38c0,assembly,8,assemble,build);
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
