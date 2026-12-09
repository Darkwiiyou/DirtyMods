#pragma once
#include <cstddef>
#include <cstdint>

struct GameString {
    char* data;
    size_t size;
    union { char small[16]; size_t capacity; };
};
struct SharedSpec { void* object; void* owner; };
struct SpawnRequest { void* placement; GameString item; };
using Spawn = void* (*)(void* result, void* site, SpawnRequest* request);
using Reader = void* (*)(void*, const GameString*);
using FindSpec = SharedSpec* (*)(SharedSpec*, void*, SharedSpec*, const char*, void*, Reader);

// Entry points and instruction boundaries for the two Dirt Town 27267753 factories.

#include <windows.h>

#include <cstring>
#include <limits>

inline FindSpec gameSpec{};
inline uintptr_t gameImage{};

namespace {

constexpr uint64_t savedPushes = 0x5441554156415741ULL;
using Bytes = unsigned char;
struct Route {
    uintptr_t rva;
    const void* callback;
    Bytes* relay;
    long long replacement;
};

bool same(const void* addr, const void* bytes, size_t n) {
    return std::memcmp(addr, bytes, n) == 0;
}
// Both verified entries start with the same four nonvolatile-register pushes.
// Each relay has an original-entry path and a separate callback path.
void absoluteJump(Bytes* out, const void* to) {
    const Bytes jump[] = {0xff, 0x25, 0, 0, 0, 0};
    std::memcpy(out, jump, sizeof(jump));
    std::memcpy(out + sizeof(jump), &to, sizeof(to));
}
bool switchEntry(const Route& route) {
    auto entry = reinterpret_cast<volatile LONG64*>(gameImage + route.rva);
    DWORD old;
    if (!VirtualProtect(const_cast<LONG64*>(entry), 8, PAGE_EXECUTE_READWRITE, &old)) return false;
    auto before = static_cast<LONG64>(savedPushes);
    auto after = route.replacement;
    bool ok = InterlockedCompareExchange64(entry, after, before) == before;
    DWORD ignored;
    VirtualProtect(const_cast<LONG64*>(entry), 8, old, &ignored);
    FlushInstructionCache(GetCurrentProcess(), const_cast<LONG64*>(entry), 8);
    return ok;
}
}

enum class NativeSpecFamily { Compactor, Hooklift };
inline bool installSpecRoute(NativeSpecFamily family, FindSpec spec) {
    const bool hooklift = family == NativeSpecFamily::Hooklift;
    const uintptr_t specRva = hooklift ? 0x19b1760 : 0x19b21e0;
    gameImage = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(gameImage);
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(gameImage + dos->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != 1796842308 ||
        nt->OptionalHeader.SizeOfImage != 34783232) return false;
    auto specEntry = reinterpret_cast<const Bytes*>(gameImage + specRva);
    if (!same(specEntry, &savedPushes, 8) ||
        !same(specEntry + 8, hooklift ? "\x55\x57\x56\x53\x48\x81\xec\x68\x0a\x00\x00" : "\x55\x57\x56\x53\x48\x81\xec\xd8\x08\x00\x00", 11) ||
        *reinterpret_cast<const uintptr_t*>(gameImage + (hooklift ? 0x1d59e30 : 0x1d59e40)) != gameImage + (hooklift ? 0x2ab4a0 : 0xbcd0c0) ||
        *reinterpret_cast<const uintptr_t*>(gameImage + (hooklift ? 0x1c72888 : 0x1c72900)) != gameImage + (hooklift ? 0xe80910 : 0xe7df90))
        return false;
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    Bytes* page = nullptr;
    for (uintptr_t delta = 0x3000000; delta < 0x60000000 && !page;) {
        uintptr_t address = gameImage + delta;
        MEMORY_BASIC_INFORMATION region{};
        if (!VirtualQuery(reinterpret_cast<void*>(address), &region, sizeof(region))) break;
        if (region.State == MEM_FREE)
            page = static_cast<Bytes*>(VirtualAlloc(reinterpret_cast<void*>(address), 4096,
                                MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        auto next = reinterpret_cast<uintptr_t>(region.BaseAddress) + region.RegionSize;
        auto mask = uintptr_t(info.dwAllocationGranularity) - 1;
        if (next <= address) break;
        delta = ((next + mask) & ~mask) - gameImage;
    }
    if (!page) return false;
    Route route{specRva, reinterpret_cast<void*>(spec), page, 0};
    auto entry = reinterpret_cast<Bytes*>(gameImage + route.rva);
    std::memcpy(route.relay, entry, 8);
    absoluteJump(route.relay + 8, entry + 8);
    absoluteJump(route.relay + 32, route.callback);
    auto distance = reinterpret_cast<intptr_t>(route.relay + 32) - reinterpret_cast<intptr_t>(entry + 5);
    if (distance < INT32_MIN || distance > INT32_MAX) { VirtualFree(page, 0, MEM_RELEASE); return false; }
    int32_t displacement = static_cast<int32_t>(distance);
    Bytes jump[8] = {0xe9, 0, 0, 0, 0, 0x90, 0x90, 0x90};
    std::memcpy(jump + 1, &displacement, 4);
    std::memcpy(&route.replacement, jump, 8);
    DWORD old;
    if (!VirtualProtect(page, 4096, PAGE_EXECUTE_READ, &old)) { VirtualFree(page, 0, MEM_RELEASE); return false; }
    FlushInstructionCache(GetCurrentProcess(), page, 128);
    gameSpec = reinterpret_cast<FindSpec>(page);
    if (switchEntry(route)) return true;
    gameSpec = nullptr;
    VirtualFree(page, 0, MEM_RELEASE);
    return false;
}
