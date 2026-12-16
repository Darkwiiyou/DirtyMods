#pragma once
#include <windows.h>
#include <cstdint>

namespace dirtyrelay {
// Readers and the shared factory can start on different DLL worker threads.
// Another client can reserve a candidate between the query and allocation.
inline unsigned char* allocate(uintptr_t image) {
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    const uintptr_t step = info.dwAllocationGranularity;
    const auto limit = image + 0x60000000;
    for (auto address = image + 0x3000000; address < limit;) {
        MEMORY_BASIC_INFORMATION region{};
        if (!VirtualQuery(reinterpret_cast<void*>(address), &region, sizeof region)) break;
        if (region.State == MEM_FREE && region.RegionSize >= 4096) {
            auto page = VirtualAlloc(reinterpret_cast<void*>(address), 4096,
                                     MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (page) return static_cast<unsigned char*>(page);
            address += step;
            continue;
        }
        const auto end = reinterpret_cast<uintptr_t>(region.BaseAddress) + region.RegionSize;
        if (end <= address) break;
        address = (end + step - 1) & ~(step - 1);
    }
    return nullptr;
}

template<class Fn, size_t N>
bool install(uintptr_t moduleBase, uintptr_t rva, const unsigned char (&signature)[N], size_t copied, Fn callback, Fn& next) {
    if(copied<8 || copied>N || copied>18 || (rva&7))return false;
    auto entry = reinterpret_cast<unsigned char*>(moduleBase + rva);
    if (memcmp(entry, signature, N)) return false;
    auto page = dirtyrelay::allocate(moduleBase);
    if (!page) return false;
    auto absoluteJump = [](unsigned char* out, const void* target) {
        constexpr unsigned char instruction[] = {0xff, 0x25, 0, 0, 0, 0};
        memcpy(out, instruction, sizeof instruction);
        memcpy(out + 6, &target, sizeof target);
    };
    memcpy(page, signature, copied);
    absoluteJump(page + copied, entry + copied);
    absoluteJump(page + 32, reinterpret_cast<void*>(callback));
    const auto displacement = static_cast<int32_t>(reinterpret_cast<intptr_t>(page + 32) -
                                                   reinterpret_cast<intptr_t>(entry + 5));
    unsigned char jump[8] = {0xe9,0,0,0,0,0x90,0x90,0x90};
    memcpy(jump + 1, &displacement, sizeof displacement);
    LONG64 expected{},replacement{};
    memcpy(&expected, signature, 8);
    memcpy(&replacement, jump, 8);
    DWORD previous{};
    if (!VirtualProtect(page, 4096, PAGE_EXECUTE_READ, &previous) ||
        !VirtualProtect(entry, 8, PAGE_EXECUTE_READWRITE, &previous)) {
        VirtualFree(page, 0, MEM_RELEASE);
        return false;
    }
    FlushInstructionCache(GetCurrentProcess(), page, 64);
    next = reinterpret_cast<Fn>(page);
    const auto before = InterlockedCompareExchange64(reinterpret_cast<volatile LONG64*>(entry),
                                                       replacement, expected);
    DWORD ignored;
    VirtualProtect(entry, 8, previous, &ignored);
    FlushInstructionCache(GetCurrentProcess(), entry, 8);
    if (before == expected) return true;
    next = nullptr;
    VirtualFree(page, 0, MEM_RELEASE);
    return false;
}

}
