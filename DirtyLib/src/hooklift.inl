#include "family_relay.h"
#include <filesystem>

namespace nativehooklift {
namespace {
using nativefamilies::NativeString;

struct SharedSpec { void* object; void* owner; };
using Reader = void* (*)(void*, const NativeString*);
using Finder = SharedSpec* (*)(SharedSpec*, void*, SharedSpec*, const char*, void*, Reader);

struct Spec { std::string path, defaultCarried; };
constexpr char family[] = "hooklift";
std::map<std::string, Spec, std::less<>> specs;
std::mutex specsLock;
Finder originalFinder{};
uintptr_t gameBase{};

SharedSpec* findSpec(SharedSpec* out, void* site, SharedSpec* cache, const char* key,
                     void* placement, Reader read) {
    bool newPlacement = false;
    const auto id = nativefamilies::aliases.variant(family, placement, nativefamilies::assignKey,
                                                    &newPlacement);
    const Spec* spec = nullptr;
    if (id) {
        std::lock_guard guard(specsLock);
        const auto it = specs.find(id);
        if (it != specs.end()) spec = &it->second;
    }
    if (!spec) return originalFinder(out, site, cache, key, placement, read);

    // The stock site parser owns the carried string in a saved placement.
    if (newPlacement && placement && !spec->defaultCarried.empty()) {
        auto& carried = *reinterpret_cast<NativeString*>(static_cast<char*>(placement) + 0x110);
        if (!carried.size) nativefamilies::assignKey(carried, spec->defaultCarried.c_str());
    }

    NativeString file{};
    file.data = const_cast<char*>(spec->path.c_str());
    file.size = file.capacity = spec->path.size();
    const bool current = game::staging3::siteEnabled;
    const bool latest = !current && latestExecutable();
    auto allocateSpec = reinterpret_cast<void* (*)(size_t)>(gameBase + (current ? site3::allocator : latest ? 0x1c0dc40 : 0x1ba5b40));
    auto owner = static_cast<unsigned char*>(allocateSpec(current && game::staging3::steamBuild == 27535554 ? 0x9e0 : 0x9d0));
    *reinterpret_cast<uintptr_t*>(owner) = gameBase + (current ? site3::hookliftOwner : latest ? 0x1e51100 : 0x1de1690);
    *reinterpret_cast<uint64_t*>(owner + 8) = 0x100000001ULL;
    auto object = owner + 0x10;
    read(object, &file);
    // Leave the stock finder cache available for stock hooklifts.
    *out = {object, owner};
    return out;
}

bool installFinder() {
    const bool current = game::staging3::siteEnabled;
    const bool latest = !current && latestExecutable();
    const bool prior = staging14317Executable();
    if (!current && !latest && !prior) return false;
    gameBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto entry = reinterpret_cast<unsigned char*>(gameBase + (current ? site3::hookliftSpec : latest ? 0x1a68fc0 : 0x1a015f0));
#ifdef DIRTYLIB_27700264
    // Seven register pushes. The first eight bytes end immediately after push rdi.
    const unsigned char currentHead[]={0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x55, 0x57, 0x56, 0x53, 0x48, 0x81, 0xec, 0x80, 0x0a, 0x00, 0x00};
#endif
    unsigned char legacyHead[] = {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,
        0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x68,0x0a,0x00,0x00};
    if(current && game::staging3::profile.counted_arrays)legacyHead[15]=site3::staging5 ? 0x88 : 0x78;
#ifdef DIRTYLIB_27700264
    const auto* prologue=current?currentHead:legacyHead;
    const size_t headSize=current?sizeof currentHead:sizeof legacyHead;
#else
    const auto* prologue=legacyHead;
    const size_t headSize=sizeof legacyHead;
#endif
    const auto reader = *reinterpret_cast<const uintptr_t*>(gameBase + (current ? site3::hookliftReaderSlot : latest ? 0x1e1ebb0 : 0x1daf650));
    if (memcmp(entry, prologue, headSize) ||
        reader != gameBase + (current ? site3::hookliftReader : latest ? 0x30dcd0 : 0x2e64d0)) return false;

    auto relay = dirtyrelay::allocate(gameBase);
    if (!relay) return false;

    auto jumpTo = [](unsigned char* bytes, const void* target) {
        constexpr unsigned char jump[] = {0xff,0x25,0,0,0,0};
        memcpy(bytes, jump, sizeof jump);
        memcpy(bytes + sizeof jump, &target, sizeof target);
    };
    memcpy(relay, prologue, 8);
    jumpTo(relay + 8, entry + 8);
    jumpTo(relay + 32, reinterpret_cast<const void*>(findSpec));
    const auto rel = static_cast<int32_t>(reinterpret_cast<intptr_t>(relay + 32) -
                                          reinterpret_cast<intptr_t>(entry + 5));
    unsigned char jump[8] = {0xe9,0,0,0,0,0x90,0x90,0x90};
    memcpy(jump + 1, &rel, sizeof rel);
    LONG64 expected{}, replacement{};
    memcpy(&expected, prologue, 8);
    memcpy(&replacement, jump, 8);
    DWORD protection{};
    if (!VirtualProtect(relay, 4096, PAGE_EXECUTE_READ, &protection) ||
        !VirtualProtect(entry, sizeof jump, PAGE_EXECUTE_READWRITE, &protection)) {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }
    FlushInstructionCache(GetCurrentProcess(), relay, 64);
    originalFinder = reinterpret_cast<Finder>(relay);
    const auto before = InterlockedCompareExchange64(reinterpret_cast<volatile LONG64*>(entry),
                                                      replacement, expected);
    DWORD ignored{};
    VirtualProtect(entry, sizeof jump, protection, &ignored);
    FlushInstructionCache(GetCurrentProcess(), entry, sizeof jump);
    if (before == expected) return true;
    originalFinder = nullptr;
    VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}
}
}

extern "C" __declspec(dllexport) int DirtyLib_RegisterHookliftV1(const char* id, const char* specPath,
                                                               const char* defaultCarried) {
    using namespace nativehooklift;
    if (!identifier(id) || strlen(id) > 64 || !strcmp(id, family) || !specPath || !*specPath ||
        (defaultCarried && *defaultCarried && !identifier(defaultCarried))) return 0;
    if (!defaultCarried) defaultCarried = "";

    // The native reader and the loose-resource loader resolve files relative
    // to the executable's data directory, independent of the working directory.
    std::string fullPath;
    try {
        const auto relative = std::filesystem::u8path(specPath);
        if (relative.has_root_path() || relative.extension() != ".toml" ||
            relative.begin() == relative.end() || *relative.begin() != "machines") return 0;
        for (const auto& part : relative) if (part == "..") return 0;
        wchar_t exe[32768]{};
        const auto length = GetModuleFileNameW(nullptr, exe, 32768);
        if (!length || length >= 32768) return 0;
        fullPath = (std::filesystem::path(exe).parent_path() / "data" / relative).generic_u8string();
    } catch (const std::exception&) { return 0; }
    if(!dirtycore::awaitSite())return 0;
    static const bool ready = installFinder();
    if (!ready) return 0;
    std::lock_guard guard(specsLock);
    const auto [it, inserted] = specs.try_emplace(id, Spec{fullPath, defaultCarried});
    if (!inserted) return it->second.path == fullPath && it->second.defaultCarried == defaultCarried;
    if (DirtyLib_RegisterNativeFamilyV1(id, family)) return 1;
    specs.erase(it);
    return 0;
}
