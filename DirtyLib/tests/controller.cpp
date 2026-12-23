#define WIN32_LEAN_AND_MEAN
#include "../src/native_controller.h"
#define DIRTY_CONTROLLER_EXAMPLE_TEST
#include "../sdk/controller_example.cpp"
#include <cassert>
#include <cstdio>
#include <limits>

// The real timer runs against an atomic fake clock. No test drives a physical pad.
namespace {
std::atomic<ULONGLONG> clockMs{100};
std::atomic<bool> foreground{true}, connected{true}, failStop{false};
std::atomic<DWORD> output[4]{};
std::atomic<int> writes{};
XINPUT_STATE input{};
DWORD WINAPI getState(DWORD slot,XINPUT_STATE* out) noexcept {
    if(!connected)return ERROR_DEVICE_NOT_CONNECTED;
    *out=input;
    return ERROR_SUCCESS;
}
DWORD WINAPI setState(DWORD slot,XINPUT_VIBRATION* v) noexcept {
    if(!connected)return ERROR_DEVICE_NOT_CONNECTED;
    DWORD motors=MAKELONG(v->wLeftMotorSpeed,v->wRightMotorSpeed);
    if(!motors && failStop.exchange(false))return ERROR_GEN_FAILURE;
    output[slot]=motors;
    ++writes;
    return ERROR_SUCCESS;
}
ULONGLONG WINAPI now(){return clockMs;}
dirtycontroller::Service test({getState,setState,[]{return foreground.load();},now});
void awaitStop(unsigned slot){
    for(int i=0;i<200 && output[slot];++i)Sleep(5);
    assert(!output[slot]);
}
void example(){
    static DirtyControllerApi api{sizeof(api),1,
        [](uint32_t s,DirtyControllerState* o){return test.read(s,o);},
        [](const char* who,uint32_t s,float l,float h,uint32_t ms){return test.rumble(who,s,l,h,ms);},
        [](const char* who,uint32_t s){return test.stop(who,s);}};
    pad=&api;
    static DirtyVehicleApi vehicle{};
    vehicles=&vehicle;
    static float load=20000;
    vehicle.wheel=[](DirtyVehicle,int index,DirtyWheelContact* out){
        assert(index==0);
        *out={load>0,load};
        return 1;
    };
    testPulse(0);
    assert(output[0]);clockMs+=181;awaitStop(0);
    DirtyRuntimeEvent e{sizeof(e),DIRTY_RUNTIME_TICK};
    e.seat=1;e.deltaTicks=1;e.active=e.focused=1;
    sample(&e,nullptr);sample(&e,nullptr);assert(!output[0]);
    load=0;sample(&e,nullptr);assert(!output[0]);
    load=60000;sample(&e,nullptr);assert(output[0]);
    e.seat=2;sample(&e,nullptr);assert(!output[0]);
    e.deltaTicks=4;load=80000;sample(&e,nullptr);assert(!output[0]);
    e.deltaTicks=1;load=95000;sample(&e,nullptr);assert(output[0]);
    e.focused=0;sample(&e,nullptr);assert(!output[0]);
}
}

int main(){
    auto api=DirtyLib_GetControllerAPI(1);
    assert(api && api->size==sizeof(*api) && api->version==1 && !DirtyLib_GetControllerAPI(2));
    DirtyControllerState s{sizeof(s)};
    assert(api->read(0,&s)==0); // No registered game window
    dirtycontroller::Service missing({});
    assert(!missing.available() && !missing.read(0,&s) && !missing.rumble("a",0,1,0,50));
    assert(test.read(4,&s)==-1 && test.read(0,nullptr)==-1);
    s.size=4;s.buttons=42;assert(test.read(0,&s)==-1 && s.buttons==42);
    s.size=sizeof(s);
    input={19,{0xffff,30,255,-32768,0,32767,32767}};
    assert(test.read(3,&s)==1 && s.packet==19 && s.buttons==0xf3ff);
    assert(s.leftX==-1 && s.leftY==0 && s.rawLeftX==-32768);
    assert(s.rawLeftTrigger==30 && s.leftTrigger==0 && s.rightTrigger==1);
    assert(std::abs(s.rightX-0.70710678f)<1e-5 && s.rightY==s.rightX);
    input.Gamepad.sThumbLX=XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
    assert(test.read(0,&s)==1 && !s.leftX && !s.leftY);
    assert(test.rumble(nullptr,0,1,1,50)==-1 && test.rumble("bad id",0,1,1,50)==-1);
    assert(test.rumble("a",4,1,1,50)==-1 && test.stop("",0)==-1);
    assert(test.rumble("a",0,1,1,0)==-1 && test.rumble("a",0,1,1,1001)==-1);
    assert(test.rumble("a",0,-1,0,1)==-1 && test.rumble("a",0,1,2,1)==-1);
    assert(test.rumble("a",0,std::numeric_limits<float>::quiet_NaN(),0,1)==-1);
    assert(!writes);
    assert(test.rumble("a",0,1,0,100)==1 && output[0]==65535);
    assert(test.rumble("b",0,0.5f,1,250)==1 && output[0]==0xffffffffu);
    assert(test.rumble("c",2,1,1,500)==1);
    clockMs+=101;
    for(int i=0;i<200 && output[0]!=0xffff8000u;++i)Sleep(5);
    assert(output[0]==0xffff8000u);
    assert(test.stop("a",0)==1 && output[0]==0xffff8000u);
    assert(test.rumble("b",0,0,1,100)==1 && output[0]==0xffff0000u);
    assert(test.rumble("b",0,0,0,50)==1 && !output[0] && output[2]);
    foreground=false;awaitStop(2);
    assert(!test.read(0,&s) && !s.packet && !s.buttons && !s.rawLeftX);
    assert(test.rumble("x",0,1,1,100)==0);
    foreground=true;
    assert(test.rumble("a",1,1,0,1000)==1);
    connected=false;
    assert(!test.read(1,&s) && !test.rumble("b",1,1,1,10));
    output[1]=0;connected=true;assert(test.read(1,&s)==1 && !output[1]);
    for(int i=0;i<16;++i){
        char id[10];sprintf_s(id,"test%d",i);
        assert(test.rumble(id,3,1,1,20)==1);
    }
    assert(test.rumble("extra",3,1,1,20)==-2);
    failStop=true;clockMs+=21;awaitStop(3); // timer retries a transient failure
    assert(test.rumble("extra",3,1,1,20)==1);
    test.stop("extra",3);
    example();
    test.rumble("a",0,1,1,100);test.shutdown();
    assert(!output[0] && !test.rumble("a",0,1,1,100));
    puts("PASS controller ABI, dead zones, triggers, mixing, timeout, focus, reconnect, owner limits and wheel example");
}
