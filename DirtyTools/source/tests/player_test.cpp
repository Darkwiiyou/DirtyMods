#include <cassert>
#include <cstring>
#include "../src/features/player.cpp"

namespace {
#include "../src/staging_27535554.h"
#include "../src/staging_27700264.h"
game::Build profile{};
alignas(8) unsigned char avatar[4096]{};
uintptr_t config=reinterpret_cast<uintptr_t>(avatar);
int network=0, writes=0, choice=-1, selected=-1, sliders=0;
float saved=1;
}
namespace game {
const Build& B(){return profile;}
bool Known(){return true;}
uintptr_t Session(){return 0x100000;}
uintptr_t Walker(){return 0x200000;}
size_t PlayerMachine(){return 0;}
int Owner(size_t){return 0;}
bool CopyIn(uintptr_t a,void* out,size_t n){
    if(a==Walker()+B().w_config) std::memcpy(out,&config,n);
    else if(a==Session()+B().networked) std::memcpy(out,&network,n);
    else if(a==Session()+B().guest || a==Session()+B().local_player) std::memset(out,0,n);
    else if(a>=config && a-config<=sizeof(avatar)-n) std::memcpy(out,avatar+(a-config),n);
    else return false;
    return true;
}
bool CopyOut(uintptr_t a,const void* v,size_t n){
    assert(a==config+B().push_force && n==sizeof(float));
    ++writes;
    std::memcpy(avatar+B().push_force,v,n);
    return true;
}
}
namespace ui {
void Hint(const char*,...){}
bool Mult(const char* label,float*,float,float){
    if (++sliders==7) assert(!strcmp(label,"Vehicle push strength"));
    return false;
}
int Pick(const char* label,const char* const* items,int count,int current){
    assert(!strcmp(label,"Attribute Preset") && count==3 && !strcmp(items[2],"Max"));
    assert(sliders==(network ? 6 : 7));
    sliders=0; selected=current;
    return choice;
}
}
namespace settings {
void Set(const char* key,float f){if(!strcmp(key,"foot.push"))saved=f;}
float F(const char* key,float def,float lo,float hi){
    return !strcmp(key,"foot.push") && saved>=lo && saved<=hi ? saved : def;
}
}

int main(){
    for(auto b:{kStaging27535554,kStaging27700264}){
        profile=b;
        const auto offset=b.push_force;
        assert(offset==(b.counted_arrays && !strcmp(b.branch,"staging5") ? 0x7c : 0x78));
        auto set=[&](float f){std::memcpy(avatar+offset,&f,sizeof f);};
        auto get=[&](){float f;std::memcpy(&f,avatar+offset,sizeof f);return f;};
        Player p;
        p.push=7;
        choice=2;p.Draw();assert(selected==-1 && p.push==10);
        for(auto& k:p.knobs)assert(k.mult==k.maximum);
        choice=1;p.Draw();assert(selected==2 && p.push==3);
        for(auto& k:p.knobs)assert(k.mult==3);
        choice=0;p.Draw();assert(selected==1 && p.push==1);
        for(auto& k:p.knobs)assert(k.mult==1);
        choice=-1;p.Draw();assert(selected==0);
        p.push=4;network=1;choice=2;p.Draw();assert(p.push==4);
        choice=0;p.Draw();assert(p.push==1);
        network=0;choice=-1;
        writes=0;
        set(9000);
        p.Tick(); assert(!writes);
        p.push=3; p.SaveSettings();p.Reset();p.LoadSettings();
        p.Tick();p.Tick();assert(get()==27000 && writes==1);
        p.push=10;p.Tick();assert(get()==90000);
        network=1;p.Tick();assert(get()==9000);
        p.Tick();assert(get()==9000);
        network=0;p.Tick();assert(get()==90000);
        p.Shutdown();assert(get()==9000);
        p.Tick();p.Reset();p.Tick();assert(get()==9000);
        set(7000);p.push=2;p.Tick();assert(get()==14000);
        set(6000);p.Shutdown();assert(get()==6000);
        for(float invalid:{NAN,INFINITY,20.f,0.f}){
            p.push=invalid;p.Tick();assert(get()==6000);
        }
        set(NAN);p.push=2;p.Tick();assert(std::isnan(get()));
    }
    std::puts("On-foot push: both profiles, scaling, persistence, role change, invalid values and restore passed.");
}
