#pragma once
// Standalone Tipper cradle for the verified staging3 physics layout.
namespace cradle {
struct alignas(32) Pose { float axis[3][4]; float pad[4]; double p[4]; };
static_assert(sizeof(Pose)==96);
struct Pair {char *truck,*bin,*joint;void* world;Pose local;unsigned rail;};
inline std::vector<Pair> pairs;
using Advance=void(*)(void*,float);
using Recover=void(*)(char*,void*,double*,float);
using Remove=void(*)(char*,void*);
inline Advance advance;
inline Recover recover;
inline Remove removeTruck,removeBin;
inline char* physics(void* world){
    return reinterpret_cast<char*(*)(void*)>(image+layout::physicsWorld)(world);
}
inline char* body(char* system,unsigned id){
    if(!system)return nullptr;
    auto table=field<char*>(system,0xd8);
    unsigned i=id&0x7fffff;
    if(!table||i>=field<size_t>(table,0))return nullptr;
    auto b=field<char**>(table,16)[i];
    return b&&!(uintptr_t(b)&1)&&field<unsigned>(b,0x80)==id?b:nullptr;
}
inline Pose readPose(void* world,unsigned id){
    Pose p{};
    reinterpret_cast<Pose*(*)(Pose*,void*,unsigned)>(image+layout::bodyPose)(&p,world,id);
    return p;
}
inline void position(char* bin,void* world,const Pose& p){
    // Move the Tipper, tailgate and rollers together.
    reinterpret_cast<void(*)(char*,void*,const Pose*)>(image+layout::setBinPose)(bin,world,&p);
}
inline Pose relative(const Pose& a,const Pose& b){
    Pose out{};
    for(int i=0;i<3;i++)for(int k=0;k<3;k++){
        out.p[i]+=a.axis[i][k]*(b.p[k]-a.p[k]);
        for(int j=0;j<3;j++)out.axis[j][i]+=a.axis[i][k]*b.axis[j][k];
    }
    return out;
}
inline Pose compose(const Pose& a,const Pose& b){
    Pose out{};
    for(int i=0;i<3;i++){
        out.p[i]=a.p[i];
        for(int k=0;k<3;k++){
            out.p[i]+=a.axis[k][i]*b.p[k];
            for(int j=0;j<3;j++)out.axis[j][i]+=a.axis[k][i]*b.axis[j][k];
        }
    }
    out.p[3]=out.p[2];
    return out;
}
inline char* fixed(void* world,unsigned rail,unsigned load){
    auto sys=physics(world);
    auto a=body(sys,rail),b=body(sys,load);
    if(!a||!b||a==b)return nullptr;
    // Same fixed joint settings as the stock hooklift. Preserve the seated pose.
    alignas(32) char settings[192]{};
    field<uintptr_t>(settings,0)=image+layout::jointTable;
    settings[12]=1;
    field<float>(settings,28)=1;
    field<int>(settings,40)=1;
    settings[44]=1;
    for(int offset:{96,160}){
        field<float>(settings,offset)=1;
        field<float>(settings,offset+20)=1;
    }
    auto joint=reinterpret_cast<char*(*)(void*,void*,void*)>(image+layout::makeJoint)(settings,a,b);
    if(joint){
        InterlockedIncrement(reinterpret_cast<volatile LONG*>(joint+8));
        reinterpret_cast<void(*)(void*,void*)>(image+layout::addJoint)(world,joint);
    }
    return joint;
}
inline void release(size_t i){
    auto pair=pairs[i];
    pairs.erase(pairs.begin()+i);
    auto joint=pair.joint;
    reinterpret_cast<void(*)(void*,char**,int)>(image+layout::removeJoint)(physics(pair.world)+0x2a8,&joint,1);
    if(!InterlockedDecrement(reinterpret_cast<volatile LONG*>(joint+8)))
        reinterpret_cast<void(*)(void*)>(field<uintptr_t*>(joint,0)[1])(joint);
    if(field<char*>(pair.bin,site3::parent)==pair.truck){
        field<char*>(pair.bin,site3::parent)=nullptr;
        pair.bin[layout::binAttached]=0;
    }
    Log("Tipper released");
}
inline void unlink(char* item,void* world){
    for(size_t i=pairs.size();i--;)
        if(pairs[i].world==world&&(pairs[i].truck==item||pairs[i].bin==item))release(i);
}
inline void dropTruck(char* m,void* w){unlink(m,w);removeTruck(m,w);}
inline void dropBin(char* m,void* w){unlink(m,w);removeBin(m,w);}
inline void relocate(char* m,void* w,double* point,float yaw){
    recover(m,w,point,yaw);
    for(const auto& pair:pairs)if(pair.truck==m&&pair.world==w){
        if(!body(physics(w),pair.rail))return;
        position(pair.bin,w,compose(readPose(w,pair.rail),pair.local));
        Log("Tipper moved with truck");
    }
}
inline Pose cached(char* source){
    Pose pose{};
    memcpy(&pose,source,sizeof(pose));
    return pose;
}
inline bool folded(const DirtyTipperSpec& s,const Pose& deck,const Pose& arm,const Pose& jib){
    const float limit=std::cos(s.foldedDegrees*radians);
    return relative(deck,arm).axis[2][2]>limit&&relative(deck,jib).axis[2][2]>limit;
}
inline bool seated(const DirtyTipperSpec& s,const Pose& at){
    const float limit=std::cos(s.alignmentDegrees*radians);
    for(int i=0;i<3;i++)if(!(std::abs(at.p[i]-s.seat[i])<s.tolerance[i]&&
        at.axis[i][i]>limit&&at.axis[i][i]<1.001f))return false;
    return true;
}
inline void update(char* m,void* w,Vector<char*> machines,const DirtyTipperSpec& s){
    auto base=liveBodies(m,s.target);
    if(!base)return;
    auto part=[&](const DirtyRoadBody& b){return base+b.index*site3::bodyStride;};
    auto rail=part(s.cradle);
    auto deck=cached(rail+32);
    // Only the cradle captures cargo. The hook and its motion belong to the mod.
    bool home=folded(s,deck,cached(part(s.arm)+32),cached(part(s.jib)+32));
    for(size_t i=0;i<pairs.size();i++)if(pairs[i].truck==m&&pairs[i].world==w){
        if(!home)release(i);
        return;
    }
    if(!home)return;
    for(auto it=machines.begin;it!=machines.end;it++){
        auto bin=*it;
        if(!bin||field<uintptr_t>(bin,0)!=image+site3::tipperTable||bin[layout::binAttached]||field<char*>(bin,site3::parent))continue;
        auto pose=cached(bin+layout::binPose);
        if(!seated(s,relative(deck,pose)))continue;
        unsigned id=field<unsigned>(rail,0);
        auto joint=fixed(w,id,field<unsigned>(bin,layout::binId));
        if(!joint)continue;
        pairs.push_back({m,bin,joint,w,relative(readPose(w,id),pose),id});
        field<char*>(bin,site3::parent)=m;
        bin[layout::binAttached]=1;
        Log("Tipper secured to cradle for %s",s.target.vehicleClass);
        break;
    }
}
inline void step(void* w,float dt){
    auto site=reinterpret_cast<char*>(game::Session());
    if(site&&w==site+game::B().physics&&cradles.count&&solo(uintptr_t(site))){
        auto list=field<Vector<char*>>(site,game::B().machines);
        if(validRange(list,1024)){
            auto items=profileItems();
            for(auto it=list.begin;it!=list.end;it++){
                auto m=*it;
                if(!m||field<uintptr_t>(m,0)!=image+site3::vehicleTable)continue;
                if(auto s=identify(cradles,field<char*>(m,site3::definition),items))update(m,w,list,*s);
            }
        }
    }
    advance(w,dt);
}
inline bool install(){
    const uintptr_t base=image;
    pairs.reserve(1024);
    constexpr unsigned char truck[]={0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x20,0x48,0x89,0xcf};
    constexpr unsigned char bin[]={0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x48,0x48,0x8d,0x81,layout::binStack,0x15,0,0};
    constexpr unsigned char place[]={0x53,0x48,0x81,0xec,layout::placeLow,layout::placeHigh,0,0,0xc5,0xf8,0x11,0xb4,0x24,layout::savedVector,1,0,0};
    constexpr unsigned char tick[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x88,0,0,0};
    return *reinterpret_cast<uintptr_t*>(base+layout::jointSlot)==base+layout::jointType&&
        dirtyrelay::install(base,layout::truckDrop,truck,10,dropTruck,removeTruck)&&
        dirtyrelay::install(base,layout::binDrop,bin,8,dropBin,removeBin)&&
        dirtyrelay::install(base,layout::placeTruck,place,8,relocate,recover)&&
        dirtyrelay::install(base,layout::physicsTick,tick,8,step,advance);
}
}
