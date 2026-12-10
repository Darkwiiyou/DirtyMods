#pragma once
#include "../sdk/dirtydiagnostics.h"
#include <array>
#include <algorithm>
#include <chrono>
#include <mutex>
namespace dirtytiming {
struct Meter {
    std::mutex mutex;
    std::array<double,256> recent{};uint64_t calls=0;double total=0,maximum=0;
    void add(double us){std::lock_guard lock(mutex);recent[calls++%recent.size()]=us;total+=us;maximum=std::max(maximum,us);}
    void read(DirtyTiming& out){std::lock_guard lock(mutex);const auto n=uint32_t(std::min<uint64_t>(calls,recent.size()));
        auto values=recent;std::sort(values.begin(),values.begin()+n);
        out={sizeof(out),n,calls,total,maximum,n?values[(n-1)/2]:0,n?values[(95*n+99)/100-1]:0};}
};
inline std::array<Meter,DPROF_PHASE_COUNT> meters;
struct Scope {
    Meter& meter;std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    explicit Scope(Meter& m):meter(m){};
    ~Scope(){meter.add(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());}
};
}
