#include "build.h"
#include "log.h"
#include <windows.h>
#include <cstdio>
#include <cstring>

namespace {
    #include "staging_27700264.h"
    #include "layout_27700264.h"
    #include "staging_27535554.h"
    #include "layout_27535554.h"

    struct StagingRelease {
        const game::Build* build;
        const char* steam;
        DWORD timestamp, imageSize;
        uintptr_t boardGuard, boardRows;
    };
    constexpr StagingRelease staging[] = {
        {&kStaging27700264, "27700264", 1798332739, 0x20b0000, 0x1e3f3c0, 0x1e3f3e0},
        {&kStaging27535554, "27535554", 1797708350, 0x2305000, 0x20952C0, 0x20952E0},
    };

    const game::Build* g_build = nullptr;
    bool g_looked = false;
    char g_name[64] = "not looked at yet";
#ifdef DIRTYTOOLS_OFFLINE_CHECK
    // The test maps the supplied game image as a resource. No game code executes.
    uintptr_t g_exe = 0;
#else
    const uintptr_t g_exe = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
#endif

    // the build id the game prints for --version sits in its read-only data, right before "0.1.0"
    bool HasText(const char* text) {
        __try {
            auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_exe);
            auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(g_exe + dos->e_lfanew);
            auto sec = IMAGE_FIRST_SECTION(nt);
            const size_t n = strlen(text) + 1;                         // with its terminating zero
            for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
                if (memcmp(sec->Name, ".rdata", 6)) continue;
                const char* p = reinterpret_cast<const char*>(g_exe + sec->VirtualAddress);
                const size_t size = sec->Misc.VirtualSize;
                for (size_t at = 1; at + n <= size; ++at)
                    if (p[at] == text[0] && p[at - 1] == 0 && !memcmp(p + at, text, n)) return true;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
        return false;
    }

    bool Same(const game::Code& c) {
        __try {
            const unsigned char* at = reinterpret_cast<const unsigned char*>(g_exe + c.rva);
            for (int i = 0; i < 16; ++i)
                if (!(c.loose >> i & 1) && at[i] != c.head[i]) return false;
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    void Look() {
        if (g_looked) return;
        g_looked = true;
        for (const auto& profile : staging) {
            const auto& b = *profile.build;
            if (!HasText(b.id)) continue;
            const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_exe);
            const auto image = reinterpret_cast<const IMAGE_NT_HEADERS64*>(g_exe + dos->e_lfanew);
            const bool release = image->FileHeader.TimeDateStamp == profile.timestamp &&
                                 image->OptionalHeader.SizeOfImage == profile.imageSize;
#ifdef DIRTYTOOLS_OFFLINE_CHECK
            const auto pointerBase = image->OptionalHeader.ImageBase;
#else
            const auto pointerBase = g_exe;
#endif
            if (release && Same(b.place_at) && Same(b.ground_height) && Same(b.cell_at) && Same(b.discharge) &&
                Same(b.creative_reader) && Same(b.creative_pipe_setter) && Same(b.catalogue) && Same(b.ship_list) &&
                ((&b == &kStaging27700264 && Matches27700264(b, g_exe, pointerBase)) ||
                 (&b == &kStaging27535554 && Matches27535554(b, g_exe, pointerBase)))) {
                g_build = &b;
                snprintf(g_name, sizeof g_name, "%s %s (%s)", b.branch, profile.steam, b.id);
                Log("build: %s; full DirtyTools runtime selected", g_name);
            } else {
                // Keep native controls disabled for a mismatched image.
                snprintf(g_name, sizeof g_name, "%s %s with different native code", b.branch, profile.steam);
            }
            return;
        }
        snprintf(g_name, sizeof g_name, "unsupported build");
        Log("Only public 27535554 and staging5 27700264 are supported");
    }
}

namespace game {
    ShopBoardStatus ReadShopMembership(const char* const* names, bool* present, size_t count) {
        Look();
        const StagingRelease* profile = nullptr;
        for (const auto& candidate : staging) {
            if (candidate.build == g_build) profile = &candidate;
        }
        if (profile) {
            struct StationKind { const char* name; unsigned char metadata[24]; };
            static_assert(sizeof(StationKind) == 32);
            __try {
                const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_exe);
                const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(g_exe + dos->e_lfanew);
                if (nt->FileHeader.TimeDateStamp != (profile->timestamp) ||
                    nt->OptionalHeader.SizeOfImage != (profile->imageSize))
                    return ShopBoardStatus::Unsupported;
                const uintptr_t initialized = profile->boardGuard;
                const uintptr_t registry = profile->boardRows;
                if (!*reinterpret_cast<const unsigned char*>(g_exe + initialized))
                    return ShopBoardStatus::Initializing;
                const auto bounds = reinterpret_cast<const uintptr_t*>(g_exe + registry);
                uintptr_t begin = bounds[0], end = bounds[1], capacity = bounds[2];
                if (!ArrayBounds(profile->build->counted_arrays,begin,end,capacity,sizeof(StationKind)))
                    return ShopBoardStatus::Unsupported;
                if ((!begin && end) || end < begin || end > capacity ||
                    (end - begin) % sizeof(StationKind))
                    return ShopBoardStatus::Unsupported;
                const size_t rows = (end - begin) / sizeof(StationKind);
                if (rows > 4096) return ShopBoardStatus::Unsupported;
                const auto list = reinterpret_cast<const StationKind*>(begin);
                for (size_t i = 0; i < count; ++i) {
                    present[i] = false;
                    for (size_t j = 0; j < rows; ++j) {
                        if (list[j].name && !strcmp(list[j].name, names[i])) {
                            present[i] = true;
                            break;
                        }
                    }
                }
                return ShopBoardStatus::Ready;
            } __except (EXCEPTION_EXECUTE_HANDLER) { return ShopBoardStatus::Unsupported; }
        }
        return ShopBoardStatus::Unsupported;
    }
#ifdef DIRTYTOOLS_OFFLINE_CHECK
    void SetOfflineGameImage(uintptr_t image) { g_exe = image; g_build = nullptr; g_looked = false; }
#endif
    const Build& B() {
        Look();
        if (g_build) return *g_build;
        static const Build unsupported{"",""};
        return unsupported;
    }
    bool CurrentMenuBuild() { return false; }
    bool Known() { Look(); return g_build != nullptr; }
    bool SupportsShopProfiles() {
        Look();
        for (const auto& profile : staging)
            if (profile.build == g_build) return true;
        return false;
    }
    const char* BuildName() { Look(); return g_name; }
    uintptr_t Fn(const Code& c) {
        Look();
        return c.rva && g_build && Same(c) ? g_exe + c.rva : 0;
    }
}
