// Exercise the real Fly tick with deterministic keys, clock and placement receipts.
#include "../src/input.h"
#include <cassert>
#include <cstring>
namespace {
    int key, vertical, moves;
    bool toggle, readable = true;
    size_t active = 1;
    uintptr_t session = 1, machine = 101;
    long long site = 1, tick;
    double datum, floorY, actualY, targetY, readError;
    BOOL WINAPI sampleTime(LARGE_INTEGER* p) { p->QuadPart = ++tick; return TRUE; }
    BOOL WINAPI sampleFrequency(LARGE_INTEGER* p) { p->QuadPart = 60; return TRUE; }
}
namespace fakeInput { bool Down(int k) { return k == key; } }
#define input fakeInput
#define QueryPerformanceCounter sampleTime
#define QueryPerformanceFrequency sampleFrequency
#include "../src/features/fly.cpp"
#undef QueryPerformanceCounter
#undef QueryPerformanceFrequency
#undef input

namespace settings {
    float F(const char*,float v,float,float) { return v; }
    bool B(const char*,bool v) { return v; }
    void Set(const char*,float) {}
    void Set(const char*,bool) {}
}
namespace ImGui { void SameLine(float,float) {} }
namespace ui {
    void Toast(const char*,...) {}
    void Note(const char*,...) {}
    void Warn(const char*,...) {}
    float S() { return 1; }
    bool Toggle(const char*,bool*,const char*) { return false; }
    bool Slider(const char*,float*,float,float,const char*,bool) { return false; }
    float Key(const char*) { return 0; }
    void KeyHelp(const char*,const char*) {}
}
namespace keys {
    const char* Name(Id) { return "key"; }
    bool Pressed(Id id) { if (id!=Fly || !toggle) return false; toggle=false; return true; }
    bool Down(Id id) { return vertical>0 ? id==FlyUp : vertical<0 && id==FlyDown; }
}
namespace tp {
    long long SiteKey() { return site; }
    bool PlayerPos(game::Vec3& p) { p = {0,actualY,0}; return true; }
    float PlayerYaw() { return 0; }
    bool ClampToMap(game::Vec3&,double) { return true; }
}
namespace game {
    bool OnMainThread() { return true; }
    uintptr_t Session() { return session; }
    uintptr_t Machine(size_t index) { assert(index==active); return machine; }
    bool MachinePos(size_t index,Vec3& p) { assert(index==active); p={0,actualY+readError,0}; return readable; }
    int Seat() { return active ? int(active) : -1; }
    bool ControlSlots(size_t& walker,size_t& me) { walker=0; me=active; return true; }
    bool GroundHeight(double,double,float& g) { g=0; return true; }
    bool Camera(Vec3&,float& yaw,float& pitch,float*) { yaw=pitch=0; return true; }
    bool Place(size_t index,const Vec3& p,float) {
        assert(index==active);
        ++moves;
        targetY=p.y;
        actualY=std::max(p.y+datum,floorY);
        return true;
    }
}
void nearY(double a,double b) { assert(std::abs(a-b)<1e-7); }
int main() {
    auto& fly=g_feature_Fly;
    auto start=[&](double origin,double limit) {
        vertical=key=0; datum=origin; floorY=limit; actualY=2;
        toggle=true; fly.Tick();
        assert(fly::Active());
    };
    // A stale first receipt or a single low reading must not cause a climb.
    // The old running minimum added the difference back every subsequent frame.
    for (double error : {-.2, -1.0}) {
        readError=error;
        start(0,-100);
        readError=0;
        for(int i=0;i<600;++i) fly.Tick();
        if(std::abs(targetY-3)>1e-7) {
            printf("Hover drift after a %.2f m low reading: %.6f m in 600 ticks.\n",error,targetY-3);
            return 1;
        }
        key='D';
        for(int i=0;i<300;++i) { readError=i%2 ? .015 : -.015; fly.Tick(); }
        key='E'; vertical=1;
        for(int i=0;i<60;++i) { readError=i%2 ? .025 : -.025; fly.Tick(); }
        nearY(targetY,15);
        key=vertical=0; readError=-.9; fly.Tick();
        readError=0;
        for(int i=0;i<600;++i) fly.Tick();
        nearY(targetY,15);
        vertical=-1; fly.Tick(); nearY(targetY,14.8);
        for(int i=0;i<40;++i) { readError=i%2 ? .01 : -.01; fly.Tick(); }
        nearY(targetY,6.8);
        assert(!fly.altitude.limited);
        readError=0;
        fly.Stop();
    }
    // Recorded LVSR, XL Loader and DT10 receipts, including DT10's 1.2 m origin.
    for(auto sample : {std::pair{0.,-.555},std::pair{0.,-.705465},std::pair{1.2,1.25}}) {
        start(sample.first,sample.second);
        vertical=-1;
        for(int i=0;i<360;++i) fly.Tick();
        assert(fly.altitude.limited);
        nearY(actualY,floorY); nearY(targetY,floorY-datum);
        char badge[32];
        assert(fly.Badge(badge,sizeof badge) && !strcmp(badge,"FLY GROUND"));
        key='D'; floorY+=.8; fly.Tick();
        assert(fly.pos.x>0); nearY(actualY,floorY);
        key=0; vertical=1; fly.Tick();
        nearY(actualY,floorY+.2);
        assert(!fly.altitude.limited);
        vertical=-1;
        for(int i=0;i<5;++i) fly.Tick();
        assert(fly.altitude.limited);
        for(int i=0;i<120;++i) { readError=i%2 ? .015 : -.015; fly.Tick(); }
        nearY(targetY,floorY-datum);
        readError=0;
        toggle=true; fly.Tick();
        nearY(targetY,1.5); assert(!fly::Active());
    }
    // Stock hooklift can travel through the ground, including a sustained hover.
    start(1.01995,-100);
    vertical=-1;
    for(int i=0;i<40;++i) fly.Tick();
    nearY(targetY,-5); nearY(actualY,-3.98005);
    vertical=0; for(int i=0;i<240;++i) fly.Tick();
    nearY(targetY,-5);
    fly.Stop(); nearY(targetY,1.5);
    for(int reason=0;reason<5;++reason) {
        start(.98,-100);
        const int before=moves;
        switch(reason) {
            case 0: ++session; break;
            case 1: ++site; break;
            case 2: ++active; break;
            case 3: ++machine; break;
            case 4: fly.land=false; break;
        }
        fly.Stop(); assert(moves==before); fly.land=true;
    }
    start(1.2,1.25);
    ++active; actualY=5; datum=0; floorY=-.555;
    fly.Tick(); nearY(targetY,6); nearY(fly.altitude.datum,0);
    ++machine; actualY=3; datum=.91;
    fly.Tick(); nearY(targetY,4); nearY(fly.altitude.datum,.91);
    readable=false; fly.Tick(); assert(!fly::Active());
    active=0; start(0,-100); fly.Tick(); assert(!fly.altitude.known); fly.Stop();
    puts("Fly placement, recovery, landing, slot identity and on-foot controls passed.");
}
