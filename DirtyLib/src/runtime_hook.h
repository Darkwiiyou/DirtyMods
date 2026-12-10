#pragma once
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>

namespace dirtyruntime {
// Build 27267753 post-springs phase. The two call sites were identified by
// veilednet/DirtTownModLoader's LightBuild table and checked against our exact
// EXE. This adapter uses our aligned compare/exchange convention; no chaining
// over an unknown owner. Keep a relay alive even after partial rollback because
// a game thread may already have entered it.
struct SpringHook {
    using Function=void(*)(uintptr_t);
    using Allocate=LPVOID(WINAPI*)(LPVOID,SIZE_T,DWORD,DWORD);
    inline static const char* failure="Simulation adapter unavailable";
    static constexpr uintptr_t routine=0xc3ab30;
    struct Site {uintptr_t rva;unsigned offset;std::array<unsigned char,8> bytes;};
    inline static constexpr Site sites[]={
        {0xeadb98,1,{0xd9,0xe8,0x92,0xcf,0xd8,0xff,0x48,0x89}},
        {0xeafe60,0,{0xe8,0xcb,0xac,0xd8,0xff,0x48,0x89,0xd9}}
    };
    static bool matches(uintptr_t base) {
        for(const auto& s:sites)if(memcmp(reinterpret_cast<void*>(base+s.rva),s.bytes.data(),8))return false;
        return true;
    }
    static bool exchange(uintptr_t at,LONG64 expected,LONG64 replacement) {
        DWORD old=0;
        if(!VirtualProtect(reinterpret_cast<void*>(at),8,PAGE_EXECUTE_READWRITE,&old))return false;
        const auto prior=InterlockedCompareExchange64(reinterpret_cast<volatile LONG64*>(at),replacement,expected);
        DWORD ignored;VirtualProtect(reinterpret_cast<void*>(at),8,old,&ignored);
        FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(at),8);
        return prior==expected;
    }
    static bool install(uintptr_t base,Function target,Allocate allocate=VirtualAlloc) {
        failure="Simulation call sites owned or changed";
        if(!matches(base))return false;
        failure="No nearby simulation relay allocation";
        SYSTEM_INFO info{};GetSystemInfo(&info);
        const uintptr_t mask=info.dwAllocationGranularity-1;
        unsigned char* relay=nullptr;
        for(uintptr_t p=(base+0x3000000+mask)&~mask;p<base+0x70000000;) {
            MEMORY_BASIC_INFORMATION region{};
            if(!VirtualQuery(reinterpret_cast<void*>(p),&region,sizeof(region)))break;
            if(region.State==MEM_FREE && region.RegionSize>=4096) {
                relay=static_cast<unsigned char*>(allocate(reinterpret_cast<void*>(p),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
                // Another startup worker may claim this address after our query.
                // Probe the next allocation unit, not the end of a huge free region.
                if(!relay){p+=info.dwAllocationGranularity;continue;}
            }
            if(relay)break;
            auto next=(reinterpret_cast<uintptr_t>(region.BaseAddress)+region.RegionSize+mask)&~mask;
            if(next<=p)break;p=next;
        }
        if(!relay)return false;
        constexpr unsigned char jump[]={0xff,0x25,0,0,0,0};
        memcpy(relay,jump,6);memcpy(relay+6,&target,8);
        DWORD old;
        failure="Could not protect the simulation relay";
        if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return false;}
        FlushInstructionCache(GetCurrentProcess(),relay,14);
        LONG64 originals[2]{},patched[2]{};
        failure="Simulation call sites changed during installation";
        for(size_t i=0;i<2;++i) {
            const auto& s=sites[i];auto bytes=s.bytes;
            const auto displacement=reinterpret_cast<intptr_t>(relay)-intptr_t(base+s.rva+s.offset+5);
            if(displacement<INT32_MIN || displacement>INT32_MAX)return false;
            auto relative=static_cast<int32_t>(displacement);
            memcpy(&originals[i],bytes.data(),8);memcpy(bytes.data()+s.offset+1,&relative,4);
            memcpy(&patched[i],bytes.data(),8);
            if(!exchange(base+s.rva,originals[i],patched[i])) {
                for(size_t n=0;n<i;++n)exchange(base+sites[n].rva,patched[n],originals[n]);
                return false;
            }
        }
        return true;
    }
};
}
