#pragma once
#include "../sdk/dirtyruntime.h"
#include <array>
#include <chrono>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace dirtyruntime {
struct Observation {
    uintptr_t session=0, walker=0;
    std::string path;
    int64_t tick=-1;
    DirtyVehicle seat=0;
    std::vector<DirtyVehicle> roster;
    bool active=false, focused=false;
};
// No engine access here. This is also the production lifecycle regression seam.
class Events {
    struct Subscription {
        std::string owner,id;
        DirtyRuntimeCallback callback=nullptr;
        void* context=nullptr;
        uint64_t token=0,epoch=0;
    };
    std::recursive_mutex mutex;
    std::array<Subscription,64> subscribers{};
    Observation previous;
    uint64_t nextToken=0,epoch=0,revision=0;
    uint64_t dispatches=0,failures=0,maxMicros=0;
    uint32_t state=DIRTY_RUNTIME_STARTING;
    std::string reason="Waiting for the native adapter";
    bool dispatching=false,pendingRewind=false;
    static bool name(const char* s) {
        if(!s || !*s)return false;
        size_t n=0;
        for(;s[n] && n<80;++n)if(!((s[n]>='a'&&s[n]<='z') || (s[n]>='A'&&s[n]<='Z') ||
            (s[n]>='0'&&s[n]<='9') || s[n]=='_' || s[n]=='-' || s[n]=='.'))return false;
        return n<80;
    }
    void deliver(uint32_t flags,int64_t delta=0,bool allowJoin=true) {
        std::array<uint64_t,64> pending{};
        for(size_t i=0;i<subscribers.size();++i)pending[i]=subscribers[i].token;
        for(size_t i=0;i<subscribers.size();++i) {
            auto& s=subscribers[i];
            if(!pending[i] || s.token!=pending[i])continue;
            auto send=flags;
            const bool joining=previous.active && s.epoch!=epoch;
            if(joining && !allowJoin)continue;
            if(joining)send|=DIRTY_RUNTIME_ENTER|DIRTY_RUNTIME_ROSTER|DIRTY_RUNTIME_SEAT|DIRTY_RUNTIME_FOCUS;
            if(!send || ((send&DIRTY_RUNTIME_LEAVE) && s.epoch!=epoch))continue;
            s.epoch=previous.active?epoch:0;
            const DirtyRuntimeEvent event={sizeof(event),send,epoch,previous.tick,joining?0:delta,
                revision,previous.seat,int(previous.active),int(previous.focused)};
            const auto callback=s.callback;auto context=s.context;
            const auto before=std::chrono::steady_clock::now();
            ++dispatches;
            try {callback(&event,context);} catch(...) {
                ++failures;
                if(s.token==pending[i])s={}; // quarantine only the throwing registration
            }
            const auto elapsed=std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now()-before).count();
            if(uint64_t(elapsed)>maxMicros)maxMicros=uint64_t(elapsed);
        }
    }
public:
    uint64_t subscribe(const char* owner,const char* id,DirtyRuntimeCallback callback,void* context) {
        if(!name(owner)||!name(id)||!callback)return 0;
        std::lock_guard lock(mutex);
        for(auto& s:subscribers)if(s.token && s.owner==owner && s.id==id)
            return s.callback==callback && s.context==context?s.token:0;
        for(auto& s:subscribers)if(!s.token){s={owner,id,callback,context,++nextToken,0};return s.token;}
        return 0;
    }
    int unsubscribe(const char* owner,uint64_t token) {
        if(!name(owner)||!token)return 0;
        std::lock_guard lock(mutex);
        for(auto& s:subscribers)if(s.token==token && s.owner==owner){s={};return 1;}
        return 0;
    }
    void availability(uint32_t value,const char* why) {
        std::lock_guard lock(mutex);state=value;reason=why;
    }
    int status(DirtyRuntimeStatus* out) {
        if(!out || out->size<sizeof(*out))return 0;
        std::lock_guard lock(mutex);
        *out={sizeof(*out),state,epoch,dispatches,failures,maxMicros,previous.tick,int(previous.active),int(previous.focused),{}};
        const char* text=state==DIRTY_RUNTIME_READY && !previous.active?"Waiting for a local solo site":reason.c_str();
        std::strncpy(out->reason,text,sizeof(out->reason)-1);return 1;
    }
    bool subscribed(){
        std::lock_guard lock(mutex);
        for(const auto& s:subscribers)if(s.token)return true;
        return false;
    }
    void observe(Observation next,bool simulation=true,bool sampled=false) {
        std::lock_guard lock(mutex);
        if(dispatching || state!=DIRTY_RUNTIME_READY)return;
        dispatching=true;
        struct Guard {bool& flag;~Guard(){flag=false;}} guard{dispatching};
        const bool changed=next.session!=previous.session || next.walker!=previous.walker || next.path!=previous.path;
        const bool rewind=next.active && previous.active && !changed && next.tick<previous.tick;
        if(previous.active && (!next.active || changed || rewind)) {
            pendingRewind=rewind;
            // LEAVE carries the old epoch/tick; no handle may be used to mutate it.
            previous.active=false;deliver(DIRTY_RUNTIME_LEAVE);
            previous={};
        }
        if(!next.active)return;
        // Message polling may revoke a lifetime or focus, never publish a new
        // simulation tick, roster or seat. A native phase must re-enter it.
        if(!simulation) {
            if(previous.active && next.focused!=previous.focused){previous.focused=next.focused;deliver(DIRTY_RUNTIME_FOCUS,0,false);}
            return;
        }
        uint32_t flags=0;int64_t delta=0;
        if(!previous.active){++epoch;flags|=DIRTY_RUNTIME_ENTER;if(pendingRewind)flags|=DIRTY_RUNTIME_REWIND;pendingRewind=false;}
        if(!previous.active || next.tick!=previous.tick){
            flags|=sampled?DIRTY_RUNTIME_OBSERVED:DIRTY_RUNTIME_TICK;
            delta=previous.active?next.tick-previous.tick:0;
        }
        if(!previous.active || next.roster!=previous.roster){++revision;flags|=DIRTY_RUNTIME_ROSTER;}
        if(!previous.active || next.seat!=previous.seat)flags|=DIRTY_RUNTIME_SEAT;
        if(!previous.active || next.focused!=previous.focused)flags|=DIRTY_RUNTIME_FOCUS;
        previous=std::move(next);deliver(flags,delta);
    }
};
}
