// Independent host experiments inspired by CoreSimOpt. No game hooks, source
// copied from another repository, shader changes or FPS claims.
#include "../src/timing.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <random>
#include <vector>
#include <immintrin.h>
struct Slot {uint32_t id;bool alive,pending,bond,member;};
static size_t extent(const std::vector<Slot>& slots,bool downloaded,bool pendingBonded){
    size_t n=slots.size();if(!downloaded||pendingBonded)return n;
    while(n&&!slots[n-1].alive&&!slots[n-1].pending&&!slots[n-1].bond&&!slots[n-1].member)--n;
    return n;
}
static uint64_t scan(const std::vector<Slot>& slots,size_t n){uint64_t sum=0;for(size_t i=0;i<n;++i)if(slots[i].alive)sum+=slots[i].id;return sum;}
static void scalar(const uint32_t* flags,size_t n,uint8_t* out){
    for(size_t i=0;i<n;i+=8){uint8_t bits=0;for(int j=0;j<8;++j)bits|=uint8_t(bool(flags[i+j]&1u)<<j);out[i/8]=bits;}
}
static void wide(const uint32_t* flags,size_t n,uint8_t* out){
    auto mask=_mm256_set1_epi32(1),zero=_mm256_setzero_si256();
    for(size_t i=0;i<n;i+=8){auto v=_mm256_loadu_si256(reinterpret_cast<const __m256i*>(flags+i));
        auto eq=_mm256_cmpeq_epi32(_mm256_and_si256(v,mask),zero);
        out[i/8]=uint8_t(~_mm256_movemask_ps(_mm256_castsi256_ps(eq)));}
}
struct HullWork {
    std::vector<int> seen,planes,refs;
    void run(const std::vector<unsigned>& hulls){
        seen.assign(128,-1);planes.clear();refs.clear();
        for(auto mesh:hulls){if(seen[mesh]<0){seen[mesh]=int(planes.size());for(int j=0;j<16;++j)planes.push_back(int(mesh*16+j));}
            refs.push_back(seen[mesh]);}
    }
};
volatile uint64_t sink=0;
template<class F>static void bench(const char* name,F fn){
    dirtytiming::Meter meter;
    for(int batch=0;batch<300;++batch){auto start=std::chrono::steady_clock::now();
        for(int i=0;i<32;++i)fn();
        meter.add(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/32);}
    DirtyTiming t{};meter.read(t);printf("BENCH %s p50_us %.6f p95_us %.6f\n",name,t.p50Us,t.p95Us);
}
int main(){
    std::mt19937 rng(612);std::vector<Slot> slots(65536);
    for(size_t i=0;i<slots.size();++i)slots[i]={uint32_t(i),i<8192,false,false,false};
    auto n=extent(slots,true,false);assert(n==8192&&scan(slots,n)==scan(slots,slots.size()));
    for(auto flag:{&Slot::alive,&Slot::pending,&Slot::bond,&Slot::member}){slots.back().*flag=true;assert(extent(slots,true,false)==slots.size());slots.back().*flag=false;}
    assert(extent(slots,false,false)==slots.size()&&extent(slots,true,true)==slots.size());
    for(int trial=0;trial<100;++trial){auto sample=slots;for(int i=0;i<100;++i)sample[rng()%sample.size()].alive=true;
        assert(scan(sample,extent(sample,true,false))==scan(sample,sample.size()));}
    bench("tail_baseline_scan",[&]{sink=scan(slots,slots.size());});
    bench("tail_prevalidated_scan",[&]{sink=scan(slots,n);});
    bench("tail_validate_and_scan",[&]{sink=scan(slots,extent(slots,true,false));});
    std::vector<unsigned> hulls(1024);for(auto& id:hulls)id=rng()%128;
    HullWork expected,pooled;expected.run(hulls);pooled.run(hulls);
    assert(expected.planes==pooled.planes&&expected.refs==pooled.refs);
    bench("hulls_allocating_scratch",[&]{HullWork w;w.run(hulls);sink=w.planes.size()+w.refs[50];});
    bench("hulls_reused_scratch",[&]{pooled.run(hulls);sink=pooled.planes.size()+pooled.refs[50];});
    std::vector<uint32_t> flags(65536);std::vector<uint8_t> a(flags.size()/8),b(a.size());
    for(int trial=0;trial<100;++trial){for(auto& f:flags)f=rng();scalar(flags.data(),flags.size(),a.data());wide(flags.data(),flags.size(),b.data());assert(a==b);}
    bench("flags_scalar",[&]{scalar(flags.data(),flags.size(),a.data());sink=a[0];});
    bench("flags_avx2",[&]{wide(flags.data(),flags.size(),b.data());sink=b[0];});
    // Timestamp coalescing has no CPU surrogate for driver/GPU waits. Count the
    // minimal legal scopes for one bucket, forcing closure at command submit.
    unsigned baseline=0,coalesced=0,last=UINT32_MAX;
    for(unsigned command:{1u,1u,1u,2u,2u,3u}){++baseline;if(command!=last){++coalesced;last=command;}}
    assert(baseline==6&&coalesced==3);
    puts("PASS independent host equivalence: stable slot IDs, pending/bond/mirror guards, pooled hull references, 100 random flag buffers and command-submit boundaries");
    puts("DECISION no global grain patch: host microbenchmarks exclude GPU uploads, barriers, queue ownership and frame time; require loaded-site A/B capture before enabling");
}
