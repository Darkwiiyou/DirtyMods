// Included inside machineryadapter. Use the selected staging3 layout.
namespace profile {
using dirtymachinery::MassProperties;
struct Base {
    MassProperties mass{};
    uint32_t id=0;
};
struct Payload {
    Base carriers[DMACH_MAX_CARRIERS]{};
    float fraction[64]{};
    bool ready=false;
};
bool vectorData(uintptr_t at,size_t bytes,size_t stride,uintptr_t& start){
    uintptr_t v[3]{};
    if(!game::ReadArrayAt(at,v,stride)||!v[0]||v[1]<v[0]||v[2]<v[1]||v[1]-v[0]!=bytes)return false;
    start=v[0];return true;
}
bool layout(const dirtyvehicles::Instance& row,const DirtyMachinerySpec& spec,uintptr_t& defs,uintptr_t& bodies){
    uintptr_t wheels=0;
    return vectorData(row.definition+0x20,spec.bodyCount*site3::bodySpecStride,site3::bodySpecStride,defs) &&
           vectorData(row.machine+site3::bodies,spec.bodyCount*site3::bodyStride,site3::bodyStride,bodies) &&
           vectorData(row.machine+site3::contacts,spec.wheelCount*site3::contactStride,site3::contactStride,wheels);
}
bool carrier(uintptr_t def,const char* name){
    GameString id{};
    char label[81]{};
    return game::ReadAt(def,id)&&id.data&&id.length==strlen(name)&&id.length<sizeof(label)&&
           game::CopyIn(uintptr_t(id.data),label,id.length)&&!memcmp(label,name,id.length);
}
bool bind(const dirtyvehicles::Instance& row,const DirtyMachinerySpec& spec,int* channels){
    uintptr_t defs=0,bodies=0;
    if(!layout(row,spec,defs,bodies))return false;
    for(unsigned i=0;i<spec.axisCount;++i){
        channels[i]=dirtyvehicles::cabChannel(row.definition,spec.axes[i]);
        if(channels[i]<0)return false;
    }
    for(unsigned i=0;i<spec.carrierCount;++i){
        const auto& c=spec.carriers[i];
        if(!carrier(defs+c.body*site3::bodySpecStride,c.name))return false;
    }
    return true;
}
int toggle(uintptr_t machine,uintptr_t definition,const char* name,int32_t& pressed){
    int i=-1;
    uintptr_t values[3]{};
    float value=0;
    if(dirtyvehicles::cabChannel(definition,name,&i)<0||i<0||
       !game::ReadArrayAt(machine+site3::values,values,4)||!values[0]||values[1]<values[0]||values[2]<values[1])return 0;
    const auto bytes=values[1]-values[0];
    if(bytes%sizeof(float)||bytes>256*sizeof(float)||size_t(i)>=bytes/sizeof(float)||
       !game::ReadAt(values[0]+sizeof(float)*i,value)||!std::isfinite(value))return 0;
    pressed=value>.5f;return 1;
}

using SetMass=void(*)(void*,unsigned,const MassProperties*);
using Contact=GameString*(*)(GameString*,const uintptr_t*,int);
#ifdef DIRTYLIB_VEHICLE_FIXTURE
SetMass fixtureSetMass=nullptr;
Contact fixtureContact=nullptr;
#endif
int contact(const dirtyvehicles::Instance& row,int body,int32_t& touching){
    uintptr_t entry=0;
    uint32_t id=0;
    if(!dirtyvehicles::span(row.machine,site3::bodies,site3::bodyStride,body,entry))return -1;
    if(!game::ReadAt(entry,id)||id==UINT32_MAX)return 0;
    const uintptr_t host[]={0,row.machine,dirtyvehicles::world.session+game::B().physics};
    GameString material{};
#ifdef DIRTYLIB_VEHICLE_FIXTURE
    auto query=fixtureContact;
#else
    auto query=reinterpret_cast<Contact>(image+site3::touching);
#endif
    if(!query||query(&material,host,body)!=&material||!material.data)return 0;
    touching=material.length!=0;
    if(material.data!=material.small)
        reinterpret_cast<void(*)(void*,size_t)>(image+site3::freeString)(material.data,material.capacity+1);
    return 1;
}

bool positive(float v){return std::isfinite(v)&&v>0;}
bool bodyOf(uintptr_t manager,uint32_t id,uintptr_t& body){
    uintptr_t count=0,entries=0;
    uint32_t found=0;
    const auto slot=id&0x7fffff;
    return id!=UINT32_MAX&&game::ReadAt(manager,count)&&slot<count&&
           game::ReadAt(manager+0x10,entries)&&entries&&game::ReadAt(entries+slot*sizeof(uintptr_t),body)&&
           body&&!(body&1)&&game::ReadAt(body+0x80,found)&&found==id;
}
bool motionOf(uintptr_t manager,uint32_t id,uintptr_t& motion,float& inverse){
    uintptr_t body=0;
    return bodyOf(manager,id,body)&&
           game::ReadAt(body+0x58,motion)&&motion&&game::ReadAt(motion+0x58,inverse)&&positive(inverse);
}
// Capture the unloaded tensor once. The definition can give moments, boxes
// or shapes. The motion stores their inverse principal moments and orientation.
bool unloaded(uintptr_t motion,float kg,MassProperties& out){
    float inv[3]{},q[4]{};
    if(!game::ReadAt(motion+0x20,inv)||!game::ReadAt(motion+0x30,q))return false;
    for(auto v:inv)if(!positive(v))return false;
    float norm=0;
    for(auto v:q)norm+=v*v;
    if(!std::isfinite(norm)||std::abs(norm-1)>.001f)return false;
    const float x=q[0],y=q[1],z=q[2],w=q[3],s=2/norm;
    const float r[3][3]={
        {1-s*(y*y+z*z),s*(x*y-z*w),s*(x*z+y*w)},
        {s*(x*y+z*w),1-s*(x*x+z*z),s*(y*z-x*w)},
        {s*(x*z-y*w),s*(y*z+x*w),1-s*(x*x+y*y)}};
    out={};out.kg=kg;out.inertia[3][3]=1;
    for(int i=0;i<3;++i)for(int j=i;j<3;++j){
        double v=0;
        for(int k=0;k<3;++k)v+=double(r[i][k])*r[j][k]/inv[k];
        if(!std::isfinite(float(v))||(i==j&&v<=0))return false;
        out.inertia[i][j]=out.inertia[j][i]=float(v);
    }
    return true;
}
bool applyPayload(const dirtyvehicles::Instance& row,uintptr_t world,const DirtyMachinerySpec& spec,
                  const float* loads,Payload& base){
    uintptr_t defs=0,bodies=0,springs=0,dampers=0,physics=0,api=0,manager=0;
    const auto bytes=sizeof(float)*spec.wheelCount;
    if(!spec.carrierCount||!layout(row,spec,defs,bodies)||
       !vectorData(row.machine+site3::springArray,bytes,4,springs)||!vectorData(row.machine+site3::damperArray,bytes,4,dampers)||
       (springs<dampers+bytes&&dampers<springs+bytes)||
       !game::ReadAt(world+0x28,physics)||!physics||!game::ReadAt(physics+0x38,api)||!api||
       !game::ReadAt(api+0xd8,manager)||!manager)return false;
    float masses[128]{},gross=0;
    for(unsigned i=0;i<spec.bodyCount;++i){
        if(!game::ReadAt(defs+i*site3::bodySpecStride+0x20,masses[i])||!positive(masses[i]))return false;
        gross+=masses[i];
    }
    uintptr_t motions[DMACH_MAX_CARRIERS]{};
    MassProperties props[DMACH_MAX_CARRIERS]{};
    bool change[DMACH_MAX_CARRIERS]{};
    for(unsigned i=0;i<spec.carrierCount;++i){
        const auto& c=spec.carriers[i];
        uint32_t id=0;
        float inverse=0;
        if(!carrier(defs+c.body*site3::bodySpecStride,c.name)||
           !game::ReadAt(bodies+c.body*site3::bodyStride,id)||!motionOf(manager,id,motions[i],inverse))return false;
        for(unsigned j=0;j<i;++j)if(motions[j]==motions[i])return false;
        auto& original=base.carriers[i];
        const float kg=masses[c.body],current=1.f/inverse;
        if(!positive(current))return false;
        if(!base.ready){
            if(std::abs(current-kg)>.02f||!unloaded(motions[i],kg,original.mass))return false;
            original.id=id;
        }
        if(id!=original.id||kg!=original.mass.kg)return false;
        auto& p=props[i];p=original.mass;
        p.kg+=loads[i];gross+=loads[i];
        if(!positive(p.kg))return false;
        change[i]=std::abs(current-p.kg)>std::max(.02f,p.kg*2.e-7f);
        const float lengths[]={c.width,c.height,c.length};
        for(int j=0;j<3;++j){
            const float a=lengths[(j+1)%3],b=lengths[(j+2)%3];
            p.inertia[j][j]+=loads[i]*(a*a+b*b)/12.f;
            if(!positive(p.inertia[j][j]))return false;
        }
    }
    // Preserve the factory's front/rear split when scaling to gross mass.
    float k[64]{},d[64]{},sum=0;
    if(!game::CopyIn(springs,k,bytes)||!game::CopyIn(dampers,d,bytes))return false;
    for(unsigned i=0;i<spec.wheelCount;++i){
        if(!positive(k[i])||!std::isfinite(d[i])||d[i]<0)return false;
        sum+=k[i];
    }
    if(!positive(sum))return false;
    const float omega=6.2831853f*spec.suspensionHz;
    for(unsigned i=0;i<spec.wheelCount;++i){
        if(!base.ready)base.fraction[i]=k[i]/sum;
        const float corner=gross*base.fraction[i];
        k[i]=corner*omega*omega;d[i]=2*corner*spec.dampingRatio*omega;
        if(!positive(k[i])||!std::isfinite(d[i]))return false;
    }
#ifdef DIRTYLIB_VEHICLE_FIXTURE
    auto set=fixtureSetMass;
#else
    auto set=reinterpret_cast<SetMass>(image+site3::massSetter);
#endif
    if(!set)return false;
    base.ready=true;
    for(unsigned i=0;i<spec.carrierCount;++i)if(change[i]){
        set(reinterpret_cast<void*>(motions[i]),0x3f,&props[i]);
        float inverse=0;
        if(!game::ReadAt(motions[i]+0x58,inverse)||!positive(inverse)||
           std::abs(inverse*props[i].kg-1.f)>1.e-5f)return false;
    }
    return game::CopyOut(springs,k,bytes)&&game::CopyOut(dampers,d,bytes);
}
}
