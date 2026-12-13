#include "../src/runtime_events.h"
#include "../src/runtime_hook.h"
#include <cassert>
#include <condition_variable>
#include <cstdio>
#include <future>
#include <stdexcept>
#include <thread>
using namespace dirtyruntime;
void record(const DirtyRuntimeEvent* e,void* context){static_cast<std::vector<DirtyRuntimeEvent>*>(context)->push_back(*e);}
void fail(const DirtyRuntimeEvent*,void*){throw std::runtime_error("fixture callback");}
uintptr_t received=0;
unsigned allocationAttempts=0;
uintptr_t firstProbe=0;
LPVOID WINAPI collideOnce(LPVOID address,SIZE_T bytes,DWORD type,DWORD protect){
    if(++allocationAttempts==1){firstProbe=uintptr_t(address);return nullptr;}
    if(allocationAttempts==2){SYSTEM_INFO info{};GetSystemInfo(&info);assert(uintptr_t(address)==firstProbe+info.dwAllocationGranularity);}
    return VirtualAlloc(address,bytes,type,protect);
}
void relayTarget(uintptr_t value){received=value;}
struct Self {Events* hub;uint64_t token;int calls=0;};
void selfRemove(const DirtyRuntimeEvent*,void* context){auto& s=*static_cast<Self*>(context);++s.calls;assert(s.hub->unsubscribe("self",s.token));}
struct Nested {Events* hub;Observation* world;int calls=0;};
void nested(const DirtyRuntimeEvent*,void* context){auto& s=*static_cast<Nested*>(context);++s.calls;s.hub->observe(*s.world);}
int main(){
    Events events;std::vector<DirtyRuntimeEvent> a,b;
    DirtyRuntimeStatus status{sizeof(status)};
    assert(events.status(&status) && status.state==DIRTY_RUNTIME_STARTING && !status.active);
    assert(!events.subscribe("bad name","tick",record,&a));
    auto first=events.subscribe("first","tick",record,&a);assert(first);
    assert(events.subscribe("first","tick",record,&a)==first);
    assert(!events.subscribe("first","tick",record,&b));
    assert(!events.unsubscribe("other",first));
    Observation world;world.session=1;world.walker=2;world.path="site";world.tick=10;
    world.active=world.focused=true;world.roster={101,102};world.seat=101;
    events.observe(world);assert(a.empty()); // unsupported / starting never dispatches
    events.availability(DIRTY_RUNTIME_UNSUPPORTED,"test mismatch");events.observe(world);assert(a.empty());
    events.availability(DIRTY_RUNTIME_READY,"ready");
    Events sampled;sampled.availability(DIRTY_RUNTIME_READY,"observed");
    std::vector<DirtyRuntimeEvent> callbacks;
    assert(!sampled.subscribed());
    auto observationToken=sampled.subscribe("sample","site",record,&callbacks);
    assert(observationToken&&sampled.subscribed());
    auto observation=world;
    sampled.observe(observation,true,true);sampled.observe(observation,true,true);
    observation.tick+=7;sampled.observe(observation,true,true);
    assert(callbacks.size()==2&&callbacks.back().deltaTicks==7);
    for(const auto& callback:callbacks)assert((callback.flags&DIRTY_RUNTIME_OBSERVED)&&!(callback.flags&DIRTY_RUNTIME_TICK));
    observation.tick=1;sampled.observe(observation,true,true);
    assert(callbacks.size()==4&&callbacks[2].flags==DIRTY_RUNTIME_LEAVE&&(callbacks[3].flags&DIRTY_RUNTIME_REWIND));
    assert(sampled.unsubscribe("sample",observationToken)&&!sampled.subscribed());
    events.observe(world,false);assert(a.empty()); // message pump cannot enter
    events.observe(world);assert(a.size()==1 && a.back().deltaTicks==0 && a.back().epoch==1);
    assert((a.back().flags&(DIRTY_RUNTIME_ENTER|DIRTY_RUNTIME_TICK|DIRTY_RUNTIME_ROSTER))==25);
    events.observe(world);assert(a.size()==1); // two native phase calls / pause
    auto second=events.subscribe("second","tick",record,&b);assert(second);
    events.observe(world);assert(a.size()==1 && b.size()==1 && b.back().flags&DIRTY_RUNTIME_ENTER);
    world.tick=22;events.observe(world,false);assert(a.size()==1);
    events.observe(world);assert(a.back().deltaTicks==12 && a.back().flags==DIRTY_RUNTIME_TICK);
    world.roster[1]=103;world.seat=103;events.observe(world);
    assert(a.back().flags==(DIRTY_RUNTIME_ROSTER|DIRTY_RUNTIME_SEAT));
    assert(a.back().rosterRevision==2 && a.back().seat==103);
    auto count=a.size();world.focused=false;events.observe(world,false);
    assert(a.size()==count+1 && a.back().flags==DIRTY_RUNTIME_FOCUS && !a.back().focused);
    world.tick=4;events.observe(world,false);assert(a.back().flags==DIRTY_RUNTIME_LEAVE && !a.back().active);
    assert(a.back().epoch==1 && a.back().tick==22);
    events.observe(world);assert(a.back().epoch==2 && a.back().flags&DIRTY_RUNTIME_REWIND && a.back().deltaTicks==0);
    world.walker=3;count=a.size();events.observe(world);
    assert(a.size()==count+2 && a[count].flags==DIRTY_RUNTIME_LEAVE && a.back().epoch==3);
    assert(!(a.back().flags&DIRTY_RUNTIME_REWIND));
    world.path="other";events.observe(world);assert(a.back().epoch==4);
    events.observe({});assert(a.back().flags==DIRTY_RUNTIME_LEAVE);
    count=a.size();events.observe({});assert(a.size()==count);
    events.observe(world);assert(a.back().epoch==5);
    assert(events.unsubscribe("second",second));count=b.size();
    Self self{&events,0};self.token=events.subscribe("self","tick",selfRemove,&self);
    Nested recurse{&events,&world};events.subscribe("nested","tick",nested,&recurse);
    assert(events.subscribe("broken","tick",fail,nullptr));
    ++world.tick;events.observe(world);assert(self.calls==1 && recurse.calls==1);
    ++world.tick;events.observe(world);assert(self.calls==1 && recurse.calls==2 && b.size()==count);
    assert(events.status(&status) && status.callbackFailures==1 && status.active);
    assert(!events.status(nullptr));DirtyRuntimeStatus shortBuffer{};assert(!events.status(&shortBuffer));
    puts("Lifecycle: duplicate/pause, late join, roster replacement, seat, focus, reload, rewind, leave, ownership, reentrancy and fault isolation PASS");

    // Unsubscribe must not free a context while another thread is executing it.
    Events blocking;blocking.availability(DIRTY_RUNTIME_READY,"ready");
    struct Wait {std::promise<void> entered,release;};Wait wait;
    auto token=blocking.subscribe("wait","tick",[](const DirtyRuntimeEvent*,void* p){
        auto& w=*static_cast<Wait*>(p);w.entered.set_value();w.release.get_future().wait();
    },&wait);
    std::thread dispatcher([&]{blocking.observe(world);});wait.entered.get_future().wait();
    std::promise<void> trying;
    auto remove=std::async(std::launch::async,[&]{trying.set_value();return blocking.unsubscribe("wait",token);});
    trying.get_future().wait();assert(remove.wait_for(std::chrono::milliseconds(25))==std::future_status::timeout);
    wait.release.set_value();dispatcher.join();assert(remove.get());
    puts("Subscription lifetime: concurrent unsubscribe waits for callback PASS");

    // Exercise the production patcher on allocated fixture memory. Never patch
    // an installed game's files or call game routines from this fixture.
    auto memory=static_cast<unsigned char*>(VirtualAlloc(nullptr,0xeb1000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));assert(memory);
    auto base=reinterpret_cast<uintptr_t>(memory);
    for(const auto& s:SpringHook::sites)memcpy(memory+s.rva,s.bytes.data(),8);
    memory[SpringHook::sites[1].rva]=0x90;
    assert(!SpringHook::install(base,relayTarget));
    assert(!memcmp(memory+SpringHook::sites[0].rva,SpringHook::sites[0].bytes.data(),8));
    memcpy(memory+SpringHook::sites[1].rva,SpringHook::sites[1].bytes.data(),8);
    assert(SpringHook::install(base,relayTarget,collideOnce) && allocationAttempts>=2);
    for(const auto& s:SpringHook::sites){
        auto call=memory+s.rva+s.offset;int32_t relative;memcpy(&relative,call+1,4);
        auto relay=call+5+relative;assert(relay[0]==0xff && relay[1]==0x25);
        for(unsigned i=0;i<8;++i)if(i<s.offset+1 || i>s.offset+4)assert(memory[s.rva+i]==s.bytes[i]);
        reinterpret_cast<SpringHook::Function>(relay)(123);assert(received==123);received=0;
    }
    assert(!SpringHook::install(base,relayTarget));
    VirtualFree(memory,0,MEM_RELEASE);
    puts("Native phase adapter: preflight, allocation-race retry, owned call bytes, relay execution and repeat/conflict refusal PASS");
}
