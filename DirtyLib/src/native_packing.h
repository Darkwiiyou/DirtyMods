#pragma once
#include "packing.h"
#ifdef DIRTYLIB_27489676
#include "roller_27489676.h"
#else
#include "roller_27427751.h"
#endif

namespace dirtywork {
bool supported(){
    return (game::staging3::steamBuild==27427751||game::staging3::steamBuild==27489676)&&
        runtimeadapter::initialized&&dirtycore::candidate&&
        !dirtycore::failure&&dirtyvehicles::currentProfile()&&dirtyvehicles::staging&&game::staging3::siteEnabled;
}
bool seated(DirtyVehicle handle){
    return handle&&GetCurrentThreadId()==dirtyvehicles::messageThread&&supported()&&dirtyvehicles::seat()==handle&&
        dirtyvehicles::world.seat==int(handle&(dirtyvehicles::maxSlots-1));
}
bool fresh(int tick){
    int now=dirtyvehicles::world.tick;
    return tick>=0&&now>=tick&&now-tick<=1;
}
}
namespace dirtypacking {
using BodyPass=void(*)(uintptr_t);
using Pack=void(*)(uintptr_t,uint32_t,float,float,float,float,float);
using Wetness=float(*)(uintptr_t,const dirtyterrain::Cell*);
BodyPass original=nullptr;
Pack nativePack=nullptr;
Wetness wetness=nullptr;
std::atomic<int> provider{0};

struct Binding {
    DirtyVehicle handle=0;
    char owner[81]{};
    int tick=-1;
    uint32_t id=UINT32_MAX;
    DirtyPackingCommand command{};
    DirtyPackingStatus last{};
};
Binding binding;
bool identify(const dirtyvehicles::Instance& row,const DirtyPackingCommand& c,uint32_t& id){
    uintptr_t def=0,body=0,physics=0,api=0,manager=0,motion=0;
    float inverse=0;
    return row.definition&&dirtyvehicles::span(row.definition,0x20,site3::bodySpecStride,c.body,def)&&
        machineryadapter::profile::carrier(def,c.bodyName)&&
        dirtyvehicles::span(row.machine,site3::bodies,site3::bodyStride,c.body,body)&&game::ReadAt(body,id)&&
        game::ReadAt(dirtyvehicles::world.session+game::B().physics+0x28,physics)&&physics&&
        game::ReadAt(physics+0x38,api)&&api&&game::ReadAt(api+0xd8,manager)&&manager&&
        machineryadapter::profile::motionOf(manager,id,motion,inverse);
}

struct Pass {
    uintptr_t site=0;
    uint32_t id=0;
    DirtyVehiclePose pose{};
    DirtyPackingCommand command{};
    Contacts contacts;
    bool scanned=false,failed=false;
};
// The game retains the source lists while it packs each merged body list.
// Read them once per pass. Never keep native scratch pointers after this call.
bool scan(Pass& pass,uintptr_t frame){
    uintptr_t boxes[3]{},ids=0,slots=0,vectors=0,end=0,mask=0,idLimit=0,slotLimit=0;
    if(!game::ReadAt(pass.site+roller274::boxesOffset,boxes)||!boxes[0]||boxes[1]<=boxes[0]||boxes[2]<boxes[1]||
       (boxes[1]-boxes[0])%0xb0||!game::ReadAt(pass.site+roller274::maskOffset,mask)||!mask||
       !game::ReadAt(frame+roller274::idsAt,ids)||!ids||!game::ReadAt(frame+roller274::slotsAt,slots)||!slots||
       !game::ReadAt(frame+roller274::vectorsAt,vectors)||!vectors||!game::ReadAt(frame+roller274::endAt,end)||
       !game::ReadAt(frame+roller274::idLimitAt,idLimit)||!game::ReadAt(frame+roller274::slotLimitAt,slotLimit))return false;
    const size_t count=(boxes[1]-boxes[0])/0xb0;
    if(count>4096||end!=vectors+24*count||idLimit<ids+4*count||slotLimit<slots+4*count)return false;
    // Collect eligible cells first. A second pass vetoes shared cells in any order.
    for(int veto=0;veto<2;++veto){
        size_t budget=65536;
        for(size_t i=0;i<count;++i){
            uintptr_t list[3]{};
            if(!game::ReadAt(vectors+24*i,list))return false;
            if(list[0]==list[1])continue;
            if(!list[0]||list[1]<list[0]||list[2]<list[1]||(list[1]-list[0])%4||
               (list[1]-list[0])/4>budget)return false;
            budget-=(list[1]-list[0])/4;
            uint32_t id=0,slot=0,excluded=0;
            DirtyDrumBox box{};
            if(!game::ReadAt(ids+4*i,id)||!game::ReadAt(slots+4*i,slot)||
               !game::ReadAt(mask+4*(i/32),excluded)||!game::ReadAt(boxes[0]+0xb0*i+0x40,box))return false;
            const bool drum=id==pass.id&&slot==(id&0x7fffff)&&!(excluded&(1u<<(i%32)))&&workingBox(pass.command,box);
            if(veto?drum:!drum)continue;
            for(auto at=list[0];at<list[1];at+=4){
                uint32_t cell;
                if(!game::ReadAt(at,cell))return false;
                if(drum){if(!pass.contacts.add(cell))return false;}
                else if(auto p=pass.contacts.find(cell))p->blocked=true;
            }
        }
    }
    return true;
}
Pass* active=nullptr; // Only the local game thread may access this pointer.
float secondsFor(Pass& pass,uintptr_t frame,uint32_t cell,float load){
    if(!pass.scanned){
        pass.scanned=true;
        pass.failed=!scan(pass,frame);
    }
    if(pass.failed||!std::isfinite(load)||load<=0)return 0;
    auto p=pass.contacts.find(cell);
    if(!p||p->blocked||p->loaded)return 0;
    p->loaded=true;
    return pass.command.vibrating?pass.command.packSeconds:0;
}
__declspec(noinline) void pack(uintptr_t site,uint32_t cell,float load,float duration,float depth,float height,float seconds){
    if(GetCurrentThreadId()==dirtyvehicles::messageThread&&active&&active->site==site&&seconds==0&&
       uintptr_t(_ReturnAddress())==image+roller274::packCall+5)
        seconds=secondsFor(*active,uintptr_t(_AddressOfReturnAddress())+8,cell,load);
    nativePack(site,cell,load,duration,depth,height,seconds);
}

bool begin(Pass& pass,uintptr_t site){
    if(!binding.handle||!dirtywork::seated(binding.handle)||!dirtywork::fresh(binding.tick)||
       site!=dirtyvehicles::world.session||!runtimeadapter::focused())return false;
    auto& row=dirtyvehicles::slots[dirtyvehicles::world.seat];
    unsigned char disabled=1;
    if(!game::ReadAt(site+game::staging3::profile.guest,disabled)||disabled||!identify(row,binding.command,pass.id)||pass.id!=binding.id||
       !dirtyvehicles::readPose(row.machine,binding.command.body,pass.pose)||
       dirtyterrain::current()!=DTERR_OK||dirtyterrain::context.poisoned)return false;
    pass.site=site;pass.command=binding.command;
    return true;
}
// Honor the packer's block exclusion before making any leveling edits.
bool editable(uintptr_t site,const dirtyterrain::NativeGrid& g,uint32_t cell){
    uintptr_t blocks=0;
    unsigned char blocked=1;
    const auto index=(cell/g.width/32)*g.blockWidth+(cell%g.width)/32;
    return game::ReadAt(site+roller274::blocksOffset,blocks)&&blocks&&game::ReadAt(blocks+72ull*index+0x30,blocked)&&!blocked;
}
bool finish(Pass& pass,DirtyPackingStatus& out){
    auto& g=dirtyterrain::context.grid;
    const auto& c=pass.command;
    out={sizeof(out),dirtyvehicles::world.tick,DPACK_NO_GROUND,c.vibrating,-1,-1};
    if(pass.failed||g.session!=pass.site)return false;
    Surface points[maxCells]{};
    unsigned n=0,votes[32]{};
    int32_t asphalt=-1;
    if(c.vibrating&&c.levelSeconds>0)
        dirtyterrain::findMaterial(dirtyterrain::context.site,"asphalt",&asphalt);
    for(unsigned i=0;i<pass.contacts.count;++i){
        auto& hit=pass.contacts.data[i];
        if(!hit.loaded||hit.blocked)continue;
        dirtyterrain::Cell raw{};
        Surface p{};
        if(!g.read(hit.cell,raw)||dirtyterrain::describe(raw,p.sample)!=DTERR_OK||p.sample.top<0)continue;
        p.material=p.sample.material[p.sample.top];
        if(unsigned(p.material)>=g.materials)return false;
        const float wet=wetness(pass.site,&raw);
        if(!std::isfinite(wet))return false;
        out.wetness+=wet;out.packing+=p.sample.packing/65535.f;
        ++out.cells;++votes[p.material];
        if(!c.vibrating||!c.levelSeconds||!editable(pass.site,g,hit.cell))continue;
        unsigned char hard=0,overlay=0;
        const auto entry=g.table+p.material*game::B().material_stride;
        if(!game::ReadAt(entry+0x40,hard)||!game::ReadAt(entry+0x48,overlay))return false;
        if(overlay||(p.material==asphalt?!c.smoothAsphalt:hard))continue;
        p.x=hit.cell%g.width;p.z=hit.cell/g.width;
        if(surface(p,pass.pose,c,g.x+(p.x+.5)*.25,g.z+(p.z+.5)*.25))points[n++]=p;
    }
    if(!out.cells)return true;
    out.material=int(std::max_element(votes,votes+32)-votes);
    out.wetness/=out.cells;out.packing/=out.cells;
    const auto entry=g.table+out.material*game::B().material_stride;
    unsigned char hard=0;
    float wetPack=0;
    if(!game::ReadAt(entry+0x40,hard)||!game::ReadAt(entry+0x12c,out.normalMax)||
       !game::ReadAt(entry+0x130,out.vibratedMax)||!game::ReadAt(pass.site+roller274::wetPackOffset,wetPack)||
       !(wetPack>=0&&wetPack<=1)||(!hard&&!(out.normalMax>=0&&out.vibratedMax>0&&out.vibratedMax<=1)))return false;
    classify(out,hard!=0,wetPack);
    if(n>1)out.leveling=level(g,points,n,c.levelSeconds,out.movedM3);
    if(out.leveling==DTERR_ROLLBACK_FAILED)dirtyterrain::context.poisoned=true;
    return true;
}
void bodies(uintptr_t site){
    if(GetCurrentThreadId()!=dirtyvehicles::messageThread||provider!=1||!binding.handle||active){
        original(site);return;
    }
    Pass pass{};
    bool ok=false;
    try{ok=begin(pass,site);}catch(...){ok=false;}
    if(!ok){binding={};original(site);return;}
    {
        struct Reset {~Reset(){active=nullptr;}} reset;
        active=&pass;
        original(site);
    }
    DirtyPackingStatus result{};
    if(finish(pass,result))binding.last=result;
    else binding.last={};
}

// Redirect only the body pass call. Wheels and other packer callers keep their own arguments.
bool attach(){
    using namespace roller274;
    if(!packingMatch(image))return false;
    auto relay=dirtyrelay::allocate(image);
    if(!relay)return false;
    unsigned char jump[]={0xff,0x25,0,0,0,0};
    Pack next=pack;
    memcpy(relay,jump,6);memcpy(relay+6,&next,8);
    DWORD previous=0;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&previous)){VirtualFree(relay,0,MEM_RELEASE);return false;}
    FlushInstructionCache(GetCurrentProcess(),relay,14);
    nativePack=reinterpret_cast<Pack>(image+packer);
    wetness=reinterpret_cast<Wetness>(image+roller274::wetness);
    const auto at=image+packCall-2;
    LONG64 expected=0,patched=0;
    memcpy(&expected,roller274::callBytes,8);
    patched=expected;
    int32_t offset=int32_t(uintptr_t(relay)-(image+packCall+5));
    memcpy(reinterpret_cast<char*>(&patched)+3,&offset,4);
    if(!dirtyruntime::SpringHook::exchange(at,expected,patched)){
        VirtualFree(relay,0,MEM_RELEASE);return false;
    }
    if(dirtyrelay::install(image,roller274::bodies,bodyHead,9,dirtypacking::bodies,original))return true;
    // Keep the relay alive for any thread already forwarding a stock call.
    dirtyruntime::SpringHook::exchange(at,patched,expected);
    return false;
}
int submit(const char* owner,DirtyVehicle handle,const DirtyPackingCommand* c){
    if(!dirtymachinery::name(owner)||!c||!valid(*c))return -1;
    if(!dirtywork::seated(handle)||!site3::machineryEnabled||!runtimeadapter::focused())return 0;
    uint32_t id=0;
    if(!identify(dirtyvehicles::slots[dirtyvehicles::world.seat],*c,id))return 0;
    if(!provider){
        provider=attach()?1:-1;
        Log("DirtyLib body packing: %s",provider==1?"attached":"native code check or attachment failed");
    }
    if(provider!=1)return 0;
    if(binding.handle!=handle||!dirtywork::fresh(binding.tick))binding={};
    if(binding.handle&&strcmp(binding.owner,owner))return -2;
    if(binding.id!=id)binding.last={};
    strcpy_s(binding.owner,owner);binding.id=id;binding.handle=handle;
    binding.tick=dirtyvehicles::world.tick;binding.command=*c;
    return 1;
}
int clear(const char* owner,DirtyVehicle handle){
    if(!dirtymachinery::name(owner))return -1;
    if(GetCurrentThreadId()!=dirtyvehicles::messageThread||!handle||binding.handle!=handle)return 0;
    if(strcmp(binding.owner,owner))return -2;
    binding={};return 1;
}
int status(DirtyVehicle handle,DirtyPackingStatus* out){
    if(!out||out->size<sizeof(*out))return -1;
    if(!dirtywork::seated(handle)||binding.handle!=handle||!binding.last.size||
       !dirtywork::fresh(binding.last.tick))return 0;
    *out=binding.last;return 1;
}
}
extern "C" __declspec(dllexport) const DirtyPackingApi* DirtyLib_GetPackingAPI(uint32_t version){
    static const DirtyPackingApi api{sizeof(api),1,dirtypacking::submit,dirtypacking::clear,dirtypacking::status};
    return version==1?&api:nullptr;
}
