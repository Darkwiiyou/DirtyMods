#pragma once
#include "road.h"

namespace dirtyroad {
bool supported(){
    return dirtytipper::supported()&&site3::diagnosticsEnabled&&site3::machineryEnabled;
}
using dirtygear::field;
// Native descriptors store element counts, including for opaque records.
inline Vector<char> records(char* base,size_t offset,size_t stride){
    uintptr_t bounds[3]{};
    if(!game::ReadArrayAt(uintptr_t(base)+offset,bounds,stride))return {};
    return {reinterpret_cast<char*>(bounds[0]),reinterpret_cast<char*>(bounds[1]),reinterpret_cast<char*>(bounds[2])};
}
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
        auto bodies=records(def,0x20,site3::bodySpecStride);
        size_t bytes=t.bodyCount*site3::bodySpecStride;
        if(validRange(bodies,bytes)&&bodies.begin&&size_t(bodies.end-bodies.begin)==bytes&&
           dirtygear::matches(field<dirtygear::String>(bodies.begin,0),t.rootName)&&partsMatch(bodies.begin,s))return &s;
    }
    return nullptr;
}
inline char* liveBodies(char* m,const DirtyRoadTarget& t){
    auto rows=records(m,site3::bodies,site3::bodyStride);
    size_t bytes=t.bodyCount*site3::bodyStride;
    return validRange(rows,bytes)&&rows.begin&&size_t(rows.end-rows.begin)==bytes?rows.begin:nullptr;
}

// The game constructs four pairs. Keep the imported definition intact.
struct alignas(16) Wheel {float x,y,z,w,lock;unsigned char rest[site3::dec26?60:28];};
static_assert(sizeof(Wheel)==(site3::dec26?80:48));
struct Binding {
    int node,wheel,halfTurn;
#ifdef DIRTYLIB_27700264
    int extra;
#endif
};
static_assert(sizeof(Binding)==(site3::dec26?16:12));
using Build=int(*)(char*,void*,uint32_t,Counted<Wheel>*,int);
using Drive=void(*)(char*,void*,float,void*,char*,void*,uint32_t,bool);
inline Build build;
inline Drive drive;
inline Vector<Binding> bindings(char* def){
    auto rig=field<char*>(def,layout::rig);
    Vector<Binding> nodes{};
    if(!rig||!decodeRows(rig+layout::bindingOffset,10,nodes))return {};
    return nodes;
}
inline bool onTrack(const DirtyRoadSpec& s,unsigned i,float x){
    return std::abs(x-(i%2?s.halfTrack:-s.halfTrack))<.001f;
}
inline bool station(const DirtyRoadSpec& s,unsigned i,float x,float z){
    return onTrack(s,i,x)&&std::abs(z-s.axleZ[i/2])<.001f;
}
inline bool prepare(const DirtyRoadSpec& s,const Counted<Wheel>& list,Vector<Binding> rig,Wheel (&rows)[10]){
    if(!list.data || list.count!=8 || list.capacity<8 ||
       list.capacity>(UINTPTR_MAX-uintptr_t(list.data))/sizeof(Wheel))return false;
    for(int i=0;i<8;i++){
        auto w=list.data[i];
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
__declspec(noinline) inline int assemble(char* m,void* world,uint32_t root,Counted<Wheel>* list,int count){
    if(uintptr_t(_ReturnAddress())==image+layout::assemblyCall+5&&count==8&&list&&wheels.count){
        auto def=field<char*>(m,site3::definition);
        auto s=identify(wheels,def,profileItems());
        Wheel rows[10]{};
        auto site=game::Session();
        if(s&&site&&solo(site)&&prepare(*s,*list,s->axleCount==5?bindings(def):Vector<Binding>{},rows)){
            int total=int(s->axleCount*2);
            Counted<Wheel> all{rows,size_t(total),size_t(total)};
            Log("Road wheels: %s, %d contacts",s->target.vehicleClass,total);
            return build(m,world,root,&all,total);
        }
    }
    return build(m,world,root,list,count);
}
inline bool compatible(const DirtyRoadSpec& s,Vector<char> contacts){
    if(!validRange(contacts,(10*site3::contactStride))||!contacts.begin||contacts.end-contacts.begin!=s.axleCount*2*site3::contactStride)return false;
    unsigned shifted=0;
    float y[10],z[10];
    for(unsigned i=0;i<s.axleCount*2;i++){
        auto c=contacts.begin+i*site3::contactStride;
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
        field<float>(contacts+i*site3::contactStride,layout::steering)=angle;
    }
}
__declspec(noinline) inline void road(char* m,void* world,float dt,void* input,char* spec,void* state,uint32_t body,bool held){
    if(uintptr_t(_ReturnAddress())==image+layout::gearboxCall+5&&wheels.count&&solo(game::Session())){
        auto def=field<char*>(m,site3::definition);
        auto contacts=records(m,site3::contacts,site3::contactStride);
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
    return layout::roadMatch(image)&&
        dirtyrelay::install(image,layout::gearbox,layout::gearboxHead,8,road,drive)&&
        dirtyrelay::install(image,layout::assembly,layout::assemblyHead,8,assemble,build);
}
inline int registerWheels(const char* owner,const DirtyRoadSpec* s){
    if(dirtycore::awaitSite()&&supported())return wheels.add(owner,s,installWheels);
    return 0;
}
}
extern "C" __declspec(dllexport) const DirtyRoadApi* DirtyLib_GetRoadAPI(uint32_t version){
    static const DirtyRoadApi api{sizeof(api),1,dirtyroad::registerWheels};
    return version==1?&api:nullptr;
}
