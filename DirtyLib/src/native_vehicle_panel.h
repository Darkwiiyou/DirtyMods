#pragma once
#include "../sdk/dirtyvehiclepanel.h"

namespace dirtypanel {
inline bool supported(){return dirtytipper::supported();}
bool seated(DirtyVehicle handle){
    return handle&&GetCurrentThreadId()==dirtyvehicles::messageThread&&supported()&&dirtyvehicles::seat()==handle&&
        dirtyvehicles::world.seat==int(handle&(dirtyvehicles::maxSlots-1));
}
bool fresh(int tick){
    int now=dirtyvehicles::world.tick;
    return tick>=0&&now>=tick&&now-tick<=1;
}

using Panel=void(*)(uintptr_t);
using Flags=std::conditional_t<site3::dec26,uint64_t,uint16_t>;
using Row=void(*)(uintptr_t,const char*,const char*,bool,const char*,Flags,const uintptr_t*);
Panel original=nullptr;
Row drawRow=nullptr;
std::atomic<int> provider{0};
struct Page {
    char owner[81]{};
    int tick=-1;
    unsigned count=0;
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
void append(uintptr_t panel){
    if(!vehicle||!dirtyvehicles::localSolo()||!seated(vehicle))return;
    uintptr_t site=0,context=0;
    if(!game::ReadAt(panel+8,site)||site!=dirtyvehicles::world.session||
       !game::ReadAt(panel+layout::contextOffset,context)||!context)return;
    for(auto& page:pages){
        if(!fresh(page.tick))continue;
        for(unsigned i=0;i<page.count;++i){
            const auto& row=page.rows[i];
            char id[112]{};
            snprintf(id,sizeof(id),"##dirty.%s.%u",page.owner,i);
            const uintptr_t empty[3]{};
            drawRow(context,id,row.label,row.active!=0,row.value,Flags(site3::dec26?0xffffffff00000000ULL:0),empty);
        }
    }
}
__declspec(noinline) void panel(uintptr_t context){
    auto caller=uintptr_t(_ReturnAddress());
    original(context);
    if(GetCurrentThreadId()!=dirtyvehicles::messageThread||provider!=1||
       (caller!=image+layout::measureCall+5&&caller!=image+layout::drawCall+5))return;
    // Both width measurement and drawing use the same copied text and native row helper.
    try{append(context);}catch(...){Log("DirtyLib vehicle panel unavailable");}
}
bool attach(){
    if(!layout::panelMatch(image))return false;
    drawRow=reinterpret_cast<Row>(image+layout::row);
    return dirtyrelay::install(image,layout::panel,layout::panelHead,8,panel,original);
}
int publish(const char* owner,DirtyVehicle handle,const DirtyVehiclePanelRow* rows,uint32_t count,int32_t reserved){
    if(!dirtymachinery::name(owner)||count>DPANEL_MAX_ROWS||(!rows&&count)||reserved!=0)return -1;
    for(unsigned i=0;i<count;++i)
        if(!line(rows[i].label)||!line(rows[i].value)||unsigned(rows[i].active)>1)return -1;
    if(!seated(handle)||!dirtyvehicles::localSolo())return 0;
    if(vehicle!=handle){
        for(auto& page:pages)page={};
        vehicle=handle;
    }
    Page* slot=nullptr;
    unsigned used=0;
    for(auto& page:pages){
        if(!fresh(page.tick))page={};
        if(!strcmp(page.owner,owner))slot=&page;
        else if(!page.owner[0]){if(!slot)slot=&page;}
        else used+=page.count;
    }
    if(!count){if(slot)*slot={};return 1;}
    if(!slot||used+count>DPANEL_MAX_ROWS)return -2;
    if(!provider){
        provider=attach()?1:-1;
        Log("DirtyLib vehicle panel: %s",provider==1?"attached":"native code check or attachment failed");
    }
    if(provider!=1)return 0;
    strcpy_s(slot->owner,owner);slot->tick=dirtyvehicles::world.tick;
    slot->count=count;
    if(count)memcpy(slot->rows,rows,count*sizeof(*rows));
    return 1;
}
}
extern "C" __declspec(dllexport) const DirtyVehiclePanelApi* DirtyLib_GetVehiclePanelAPI(uint32_t version){
    static const DirtyVehiclePanelApi api{sizeof(api),1,dirtypanel::publish};
    return version==1?&api:nullptr;
}
