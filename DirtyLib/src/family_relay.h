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
}
