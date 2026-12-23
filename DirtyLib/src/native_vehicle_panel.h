#pragma once
#include "../sdk/dirtyvehiclepanel.h"

namespace dirtypanel {
using Panel=void(*)(uintptr_t);
using Row=void(*)(uintptr_t,const char*,const char*,bool,const char*,uint16_t,const uintptr_t*);
using Translate=const char*(*)(const char*);
Panel original=nullptr;
Row drawRow=nullptr;
Translate translate=nullptr;
std::atomic<int> provider{0};
struct Page {
    char owner[81]{};
    int tick=-1;
    unsigned count=0;
    bool packing=false;
    DirtyVehiclePanelRow rows[DPANEL_MAX_ROWS]{};
};
DirtyVehicle vehicle=0;
Page pages[DPANEL_MAX_ROWS]{};

template<size_t N>
bool line(const char (&text)[N]){
    size_t n=strnlen_s(text,N);
    if(!n||n==N)return false;
    for(size_t i=0;i<n;++i)if(static_cast<unsigned char>(text[i])<32)return false;
    return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text,int(n),nullptr,0)>0;
}
void packingRows(uintptr_t context,const DirtyPackingStatus& s){
    static const char* const states[]={"no ground","hard surface","packing","needs vibration","too wet","done"};
    const uintptr_t empty[3]{};
    drawRow(context,"##dirtyVibration",translate("VIBRATION"),s.vibrating!=0,
            translate(s.vibrating?"on":"off"),0,empty);
    const char* value=translate(states[s.state]);
    char text[256]{};
    if(s.percent>=0&&s.material>=0){
        auto& grid=dirtyterrain::context.grid;
        uintptr_t key=0;
        if(grid.session==dirtyvehicles::world.session&&unsigned(s.material)<grid.materials&&
           game::ReadAt(grid.table+s.material*game::B().material_stride+0x20,key)&&key){
            const char* material=translate(reinterpret_cast<const char*>(key));
            snprintf(text,sizeof(text),"%s %d%%  %s",material,s.percent,value);
            value=text;
        }
    }
    drawRow(context,"##dirtyGround",translate("GROUND"),s.state==DPACK_DONE,value,0,empty);
}
void append(uintptr_t panel){
    if(!vehicle||!dirtywork::seated(vehicle))return;
    uintptr_t site=0,context=0;
    if(!game::ReadAt(panel+8,site)||site!=dirtyvehicles::world.session||
       !game::ReadAt(panel+0xc8,context)||!context)return;
    bool packing=false;
    for(auto& page:pages){
        if(!dirtywork::fresh(page.tick))continue;
        packing|=page.packing;
        for(unsigned i=0;i<page.count;++i){
            const auto& row=page.rows[i];
            char id[112]{};
            snprintf(id,sizeof(id),"##dirty.%s.%u",page.owner,i);
            const uintptr_t empty[3]{};
            drawRow(context,id,row.label,row.active!=0,row.value,0,empty);
        }
    }
    if(packing){
        DirtyPackingStatus s{sizeof(s)};
        if(dirtypacking::status(vehicle,&s)==1)packingRows(context,s);
    }
}
__declspec(noinline) void panel(uintptr_t context){
    auto caller=uintptr_t(_ReturnAddress());
    original(context);
    if(GetCurrentThreadId()!=dirtyvehicles::messageThread||provider!=1||
       (caller!=image+roller274::panelCaller&&caller!=image+roller274::panelCallerAlt))return;
    // Both width measurement and drawing use the same copied text and native row helper.
    try{append(context);}catch(...){Log("DirtyLib vehicle panel unavailable");}
}
bool attach(){
    if(!roller274::panelMatch(image))return false;
    drawRow=reinterpret_cast<Row>(image+roller274::row);
    translate=reinterpret_cast<Translate>(image+roller274::translate);
    return dirtyrelay::install(image,roller274::panel,roller274::panelHead,8,panel,original);
}
int publish(const char* owner,DirtyVehicle handle,const DirtyVehiclePanelRow* rows,uint32_t count,int32_t packing){
    if(!dirtymachinery::name(owner)||count>DPANEL_MAX_ROWS||(!rows&&count)||unsigned(packing)>1)return -1;
    for(unsigned i=0;i<count;++i)
        if(!line(rows[i].label)||!line(rows[i].value)||unsigned(rows[i].active)>1)return -1;
    if(!dirtywork::seated(handle))return 0;
    if(vehicle!=handle){
        for(auto& page:pages)page={};
        vehicle=handle;
    }
    Page* slot=nullptr;
    unsigned used=0;
    for(auto& page:pages){
        if(!dirtywork::fresh(page.tick))page={};
        if(!strcmp(page.owner,owner))slot=&page;
        else if(!page.owner[0]){if(!slot)slot=&page;}
        else used+=page.count;
    }
    if(!count&&!packing){if(slot)*slot={};return 1;}
    if(!slot||used+count>DPANEL_MAX_ROWS)return -2;
    if(!provider){
        provider=attach()?1:-1;
        Log("DirtyLib vehicle panel: %s",provider==1?"attached":"native code check or attachment failed");
    }
    if(provider!=1)return 0;
    strcpy_s(slot->owner,owner);slot->tick=dirtyvehicles::world.tick;
    slot->count=count;slot->packing=packing!=0;
    if(count)memcpy(slot->rows,rows,count*sizeof(*rows));
    return 1;
}
}
extern "C" __declspec(dllexport) const DirtyVehiclePanelApi* DirtyLib_GetVehiclePanelAPI(uint32_t version){
    static const DirtyVehiclePanelApi api{sizeof(api),1,dirtypanel::publish};
    return version==1?&api:nullptr;
}
