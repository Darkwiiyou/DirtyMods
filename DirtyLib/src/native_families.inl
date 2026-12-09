#include "../sdk/dirtyfamilies.h"
#include "native_family_dispatch.h"

namespace nativefamilies {
namespace {
Aliases aliases;
Factory original{};
uintptr_t moduleBase{};
void assignKey(NativeString& dest, const char* text) {
    NativeString source{};
    source.data = const_cast<char*>(text);
    source.size = source.capacity = strlen(text);
    reinterpret_cast<void (*)(NativeString*, const NativeString*)>(moduleBase + 0x1b0fc70)(&dest, &source);
}
void* spawn(void* result, void* site, Request* request) {
    return aliases.spawn(result, site, request, original, assignKey);
}
// The existing Walce factory relay, shared here so every client can dispatch
// its own item without competing with another client's installation.
bool install() {
    moduleBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(moduleBase);
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(moduleBase + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.TimeDateStamp != 1796842308 ||
        nt->OptionalHeader.SizeOfImage != 34783232 || !exactExecutable()) return false;
    auto entry = reinterpret_cast<unsigned char*>(moduleBase + 0xfb1180);
    constexpr unsigned char signature[] = {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,
        0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x28,0x02,0x00,0x00};
    if (memcmp(entry, signature, sizeof signature)) return false;
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    unsigned char* page = nullptr;
    const uintptr_t limit = moduleBase + 0x60000000;
    for (uintptr_t addr = moduleBase + 0x3000000; addr < limit && !page;) {
        MEMORY_BASIC_INFORMATION region{};
        if (!VirtualQuery(reinterpret_cast<void*>(addr), &region, sizeof region)) break;
        if (region.State == MEM_FREE)
            page = static_cast<unsigned char*>(VirtualAlloc(reinterpret_cast<void*>(addr), 4096,
                                                MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        const auto mask = static_cast<uintptr_t>(info.dwAllocationGranularity) - 1;
        const auto next = (reinterpret_cast<uintptr_t>(region.BaseAddress) + region.RegionSize + mask) & ~mask;
        if (next <= addr) break;
        addr = next;
    }
    if (!page) return false;
    auto absoluteJump = [](unsigned char* out, const void* target) {
        constexpr unsigned char instruction[] = {0xff, 0x25, 0, 0, 0, 0};
        memcpy(out, instruction, sizeof instruction);
        memcpy(out + 6, &target, sizeof target);
    };
    memcpy(page, signature, 8);
    absoluteJump(page + 8, entry + 8);
    absoluteJump(page + 32, reinterpret_cast<void*>(spawn));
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
    original = reinterpret_cast<Factory>(page);
    const auto before = InterlockedCompareExchange64(reinterpret_cast<volatile LONG64*>(entry),
                                                       replacement, expected);
    DWORD ignored;
    VirtualProtect(entry, 8, previous, &ignored);
    FlushInstructionCache(GetCurrentProcess(), entry, 8);
    if (before == expected) return true;
    original = nullptr;
    VirtualFree(page, 0, MEM_RELEASE);
    return false;
}
}
}
extern "C" __declspec(dllexport) int DirtyLib_RegisterNativeFamilyV1(const char* id, const char* family) {
    if (!identifier(id) || !identifier(family) || !strcmp(id, family)) return 0;
    if (strcmp(family, "dozer") && strcmp(family, "hauler") && strcmp(family, "compactor") &&
        strcmp(family, "hooklift")) return 0;
    static const bool ready = nativefamilies::install();
    return ready && nativefamilies::aliases.add(id, family);
}
extern "C" __declspec(dllexport) const char* DirtyLib_NativeFamilyVariantV1(const char* family, void* placement) {
    return family ? nativefamilies::aliases.variant(family, placement, nativefamilies::assignKey) : nullptr;
}
