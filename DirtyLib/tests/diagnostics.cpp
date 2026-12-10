#include "../src/timing.h"
#include "../src/wheel_sample.h"
#include <cassert>
#include <cstdio>
#include <cstring>
int main(){
    dirtytiming::Meter meter;DirtyTiming t{};meter.read(t);assert(!t.calls&&!t.recentCount);
    for(int i=1;i<=300;++i)meter.add(i);meter.read(t);
    assert(t.calls==300&&t.recentCount==256&&t.p50Us==172&&t.p95Us==288&&t.maxUs==300&&t.totalUs==45150);
    dirtywheels::Rolling r;DirtyWheelMotion w{};w.bodyId=10;w.touching=1;w.forward={0,0,1};w.tick=1;
    double ground=0,tread=0,ratio=0;assert(!r.observe(w,1,ground,tread,ratio));
    ++w.tick;w.hub.z=1./60;w.rollRadians=1./60;
    assert(r.observe(w,1,ground,tread,ratio)&&std::abs(ground-1)<1e-8&&std::abs(ratio)<1e-8);
    assert(!r.observe(w,1,ground,tread,ratio));w.tick+=2;assert(!r.observe(w,1,ground,tread,ratio));
    ++w.tick;w.bodyId=11;assert(!r.observe(w,1,ground,tread,ratio));
    ++w.tick;w.touching=0;assert(!r.observe(w,1,ground,tread,ratio));
    ++w.tick;w.touching=1;assert(!r.observe(w,1,ground,tread,ratio));
    w.rollRadians=3.14;++w.tick;r.observe(w,1,ground,tread,ratio);
    w.rollRadians=-3.14;++w.tick;assert(r.observe(w,1,ground,tread,ratio)&&tread>0&&tread<.2);
    assert(!r.observe(w,NAN,ground,tread,ratio));
    DirtyWheelMotion out{};out.bodyId=123;
    assert(!dirtywheels::sample(1,0,0,[](uintptr_t,auto&){return false;},out)&&out.bodyId==123);
    puts("PASS diagnostics: bounded timing percentiles, rolling/sign/wrap, pause, gaps, replacement, contact loss, invalid input and unavailable native reads");
}
