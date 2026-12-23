#pragma once
#include "../sdk/dirtycontroller.h"
#include <windows.h>
#include <Xinput.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>

namespace dirtycontroller {
struct Backend {
    decltype(&XInputGetState) get;
    decltype(&XInputSetState) set;
    bool (*focused)();
    ULONGLONG (WINAPI *now)();
};

inline void stick(SHORT x,SHORT y,float zone,float& dx,float& dy) {
    const float length=std::hypot(float(x),float(y));
    if(length<=zone){dx=dy=0;return;}
    const float scale=(std::min(length,32767.f)-zone)/((32767.f-zone)*length);
    dx=x*scale;
    dy=y*scale;
}
inline float trigger(BYTE value) {
    return std::max(0,int(value)-XINPUT_GAMEPAD_TRIGGER_THRESHOLD)/float(255-XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
}

class Service {
    struct Pulse {
        char owner[81]{};
        WORD low=0,high=0;
        ULONGLONG until=0;
    };
    struct Pad {
        Pulse pulses[16]{};
        XINPUT_VIBRATION sent{};
    } pads[DIRTY_PAD_COUNT]{};
    Backend io;
    std::mutex mutex;
    PTP_TIMER timer=nullptr;
    bool armed=false,quitting=false;

    static bool valid(const char* owner) {
        if(!owner || !*owner)return false;
        for(unsigned i=0;owner[i];++i){
            const char c=owner[i];
            if(i>=80 || !((c>='a' && c<='z') || (c>='A' && c<='Z') ||
                (c>='0' && c<='9') || c=='.' || c=='_' || c=='-'))return false;
        }
        return true;
    }
    static bool active(const Pad& pad) {
        return pad.sent.wLeftMotorSpeed || pad.sent.wRightMotorSpeed;
    }
    // Only write a zero after our own nonzero output. Retry a failed stop
    // on the next timer callback, but forget a disconnected device entirely.
    bool apply(unsigned slot,ULONGLONG now,bool cancel=false) {
        auto& pad=pads[slot];
        XINPUT_VIBRATION next{};
        for(auto& p:pad.pulses){
            if(cancel || p.until<=now){p.owner[0]=0;continue;}
            if(!p.owner[0])continue;
            next.wLeftMotorSpeed=std::max(next.wLeftMotorSpeed,p.low);
            next.wRightMotorSpeed=std::max(next.wRightMotorSpeed,p.high);
        }
        if(next.wLeftMotorSpeed==pad.sent.wLeftMotorSpeed && next.wRightMotorSpeed==pad.sent.wRightMotorSpeed)return true;
        const DWORD result=io.set(slot,&next);
        if(result==ERROR_SUCCESS){pad.sent=next;return true;}
        for(auto& p:pad.pulses)p.owner[0]=0;
        if(result==ERROR_DEVICE_NOT_CONNECTED)pad.sent={};
        return false;
    }
    void cancelAll(){
        for(unsigned i=0;i<DIRTY_PAD_COUNT;++i)if(active(pads[i]))apply(i,0,true);
    }
    static void CALLBACK timeout(PTP_CALLBACK_INSTANCE,void* context,PTP_TIMER){
        static_cast<Service*>(context)->poll();
    }
    void arm(){
        // One shot, rearmed only while output is active. Never depend on a
        // game tick for a stop, since paused games can stop dispatching ticks.
        // Starting a second pad must not postpone a pending stop on the first.
        if(armed)return;
        armed=true;
        LARGE_INTEGER due{};
        due.QuadPart=-100000; // 10 ms
        FILETIME ft{due.LowPart,DWORD(due.HighPart)};
        SetThreadpoolTimer(timer,&ft,0,0);
    }
public:
    explicit Service(Backend backend):io(backend){}
    bool available() const {return io.get && io.set;}
    int read(uint32_t slot,DirtyControllerState* out){
        if(slot>=DIRTY_PAD_COUNT || !out || out->size<sizeof(*out))return -1;
        *out={sizeof(*out)};
        std::lock_guard guard(mutex);
        if(!available() || quitting)return 0;
        if(!io.focused()){cancelAll();return 0;}
        XINPUT_STATE state{};
        DWORD result=io.get(slot,&state);
        if(result!=ERROR_SUCCESS){
            if(result==ERROR_DEVICE_NOT_CONNECTED)pads[slot]={};
            else apply(slot,0,true);
            return 0;
        }
        const auto& g=state.Gamepad;
        out->packet=state.dwPacketNumber;
        out->buttons=g.wButtons & 0xf3ff;
        out->rawLeftX=g.sThumbLX;out->rawLeftY=g.sThumbLY;
        out->rawRightX=g.sThumbRX;out->rawRightY=g.sThumbRY;
        out->rawLeftTrigger=g.bLeftTrigger;out->rawRightTrigger=g.bRightTrigger;
        stick(g.sThumbLX,g.sThumbLY,XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE,out->leftX,out->leftY);
        stick(g.sThumbRX,g.sThumbRY,XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE,out->rightX,out->rightY);
        out->leftTrigger=trigger(g.bLeftTrigger);out->rightTrigger=trigger(g.bRightTrigger);
        return 1;
    }
    int rumble(const char* owner,uint32_t slot,float low,float high,uint32_t ms){
        if(slot>=DIRTY_PAD_COUNT || !valid(owner) || !(low>=0 && low<=1 && high>=0 && high<=1)
           || !ms || ms>DIRTY_PAD_MAX_MS)return -1;
        WORD l=WORD(low*65535.f+0.5f),h=WORD(high*65535.f+0.5f);
        if(!l && !h)return stop(owner,slot);
        std::lock_guard guard(mutex);
        if(!available() || quitting)return 0;
        if(!io.focused()){cancelAll();return 0;}
        const auto now=io.now();
        Pulse* target=nullptr;
        for(auto& p:pads[slot].pulses){
            if(!strcmp(p.owner,owner)){target=&p;break;}
            if(!p.owner[0] || p.until<=now)target=&p;
        }
        if(!target)return -2;
        if(!timer){
            timer=CreateThreadpoolTimer(timeout,this,nullptr);
            if(!timer)return 0;
        }
        strcpy_s(target->owner,owner);
        target->low=l;target->high=h;target->until=now+ms;
        if(!apply(slot,now))return 0;
        arm();
        return 1;
    }
    int stop(const char* owner,uint32_t slot){
        if(slot>=DIRTY_PAD_COUNT || !valid(owner))return -1;
        std::lock_guard guard(mutex);
        if(!available() || quitting)return 0;
        if(!io.focused()){cancelAll();return 1;}
        for(auto& p:pads[slot].pulses)if(!strcmp(p.owner,owner))p.owner[0]=0;
        return apply(slot,io.now());
    }
private:
    void poll(){
        std::lock_guard guard(mutex);
        armed=false;
        if(quitting)return;
        if(!io.focused())cancelAll();
        else for(unsigned i=0;i<DIRTY_PAD_COUNT;++i)if(active(pads[i])){
            XINPUT_STATE state{};
            auto status=io.get(i,&state);
            if(status==ERROR_DEVICE_NOT_CONNECTED)pads[i]={};
            else apply(i,io.now(),status!=ERROR_SUCCESS);
        }
        for(const auto& pad:pads)if(active(pad)){arm();break;}
    }
public:
    void shutdown(){
        std::lock_guard guard(mutex);
        quitting=true;
        cancelAll();
        if(timer){
            SetThreadpoolTimer(timer,nullptr,0,0);
            CloseThreadpoolTimer(timer);
            timer=nullptr;
        }
    }
};
}
