#include "build.h"
#include "log.h"
#include <windows.h>
#include <cstdio>
#include <cstring>

namespace {
    const game::Build kBuilds[] = {
        {
            "32f1c090b71d", "public",
            { 0xE81E90, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x55, 0x57, 0x56, 0x53, 0x48, 0x81, 0xEC, 0x78 } },
            { 0xC4FB90, { 0xC5, 0xE0, 0x57, 0xDB, 0x44, 0x8B, 0x81, 0x18, 0x2B, 0x00, 0x00, 0xC5, 0xFA, 0x10, 0xA1, 0xDC } },
            { 0xC877F0, { 0x48, 0x83, 0xEC, 0x48, 0x49, 0x89, 0xCB, 0x41, 0x89, 0xD1, 0x49, 0x83, 0x78, 0x08, 0x0F, 0x74 } },
            { 0xFD65D0, { 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x55, 0x57, 0x56, 0x53, 0x48, 0x81, 0xEC, 0x10, 0x01, 0x00 } },
            { 0xF24FB0, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x55, 0x57, 0x56, 0x53, 0x48, 0x81, 0xEC, 0x38 } },
            { 0xAB130, { 0x56, 0x53, 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00, 0x0F, 0xB6, 0x05, 0xF0, 0x54, 0xD8, 0x01 } },
            { 0x12D54D0, { 0x41, 0x57, 0x41, 0x56, 0x57, 0x56, 0x53, 0x48, 0x81, 0xEC, 0x00, 0x01, 0x00, 0x00, 0x0F, 0xB6 } },
            { 0x186EC80, { 0x55, 0x57, 0x56, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0x35, 0x91, 0xBB, 0x49, 0x00, 0x48 }, 0x7800 },   // lea rsi, [the kind list]: its address may be a mod's
            { 0x1ABEDC0, { 0x84, 0xC9, 0x4C, 0x89, 0x42, 0x08, 0x48, 0x89, 0xD1, 0x48, 0xC7, 0x42, 0x10, 0x00, 0x00, 0x00 } },
            { 0xC6B440, { 0x48, 0x83, 0xEC, 0x68, 0xC5, 0xF8, 0x57, 0xC0, 0xC5, 0xF8, 0x2F, 0xC2, 0x49, 0x89, 0xC9, 0x73 } },
            { 0x71F470, { 0x57, 0x56, 0x53, 0x4C, 0x8B, 0x89, 0x18, 0x08, 0x00, 0x00, 0x89, 0xD0, 0x41, 0x89, 0xD0, 0x31 } },
            { 0x737520, { 0x41, 0x56, 0x57, 0x56, 0x53, 0x48, 0x83, 0xEC, 0x48, 0x8B, 0x7A, 0x04, 0x44, 0x8B, 0x0A, 0x48 } },
            { 0xC6B670, { 0x53, 0x48, 0x83, 0xC4, 0x80, 0xC5, 0xF8, 0x11, 0x74, 0x24, 0x50, 0xC5, 0xF8, 0x11, 0x7C, 0x24 } },
            0x1B0CF, 0x418,
            0x2B18, 0x2BA0, 0x2BB8, 0x3090, 0x3830, 0x38DC, 0x5988, 0x5B00,
            0x800,
            0x111E8, 0x111F8, 0x11200, 0x11208, 0x1133C,
            0x14B90, 0x14C60, 0x14C78, 0x14ED0, 0x14F70, 0x1506C, 0x15134, 0x15138, 0x15698,
            0x157E8, 0x157EA, 0x1CA80, 0x22CB8, 0x253A8,
            0x34, 0x54, 0x60, 0x6C, 0x78,
            0, 0,                                   // no cap and no snapping on this branch
            0xE60, 0xE80, 0xEB0, 0xF20, 0x14E0,
            0xF20, 0x570, 0x584, 0x300,
            { 0x115AD20, { 0x57, 0x56, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xB9, 0xC0, 0x06, 0x01, 0x00, 0x48, 0x69 } },
            0x106C0,
        },
        {
            // staging after its 2026-12-06 update (Steam build 27184849); the one before it was 6681a977bee2
            "9b728dc85f75", "staging",
            { 0xED7E50, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x55, 0x57, 0x56, 0x53, 0x48, 0x81, 0xEC, 0x78 } },
            { 0xC97BB0, { 0xC5, 0xD8, 0x57, 0xE4, 0x44, 0x8B, 0x81, 0x18, 0x2B, 0x00, 0x00, 0xC5, 0xFA, 0x10, 0x99, 0xFC } },
            { 0xCD1AD0, { 0x48, 0x83, 0xEC, 0x48, 0x49, 0x89, 0xCB, 0x41, 0x89, 0xD1, 0x49, 0x83, 0x78, 0x08, 0x0F, 0x74 } },
            { 0x1032450, { 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x55, 0x57, 0x56, 0x53, 0x48, 0x81, 0xEC, 0x10, 0x01, 0x00 } },
            { 0xF7DDF0, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x55, 0x57, 0x56, 0x53, 0x48, 0x81, 0xEC, 0x38 } },
            { 0xB8B30, { 0x56, 0x53, 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00, 0x0F, 0xB6, 0x05, 0xF0, 0xEA, 0xDF, 0x01 } },
            { 0x1348210, { 0x41, 0x57, 0x41, 0x56, 0x57, 0x56, 0x53, 0x48, 0x81, 0xEC, 0x00, 0x01, 0x00, 0x00, 0x0F, 0xB6 } },
            { 0x18E3580, { 0x55, 0x57, 0x56, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0x35, 0x31, 0x88, 0x4A, 0x00, 0x48 }, 0x7800 },   // lea rsi, [the kind list]: its address may be a mod's
            { 0x1B36440, { 0x84, 0xC9, 0x4C, 0x89, 0x42, 0x08, 0x48, 0x89, 0xD1, 0x48, 0xC7, 0x42, 0x10, 0x00, 0x00, 0x00 } },
            { 0xCB3CC0, { 0x48, 0x83, 0xEC, 0x68, 0xC5, 0xF8, 0x57, 0xC0, 0xC5, 0xF8, 0x2F, 0xC2, 0x49, 0x89, 0xC9, 0x73 } },
            { 0x750230, { 0x57, 0x56, 0x53, 0x4C, 0x8B, 0x89, 0x18, 0x08, 0x00, 0x00, 0x89, 0xD0, 0x41, 0x89, 0xD0, 0x31 } },
            { 0x7683E0, { 0x41, 0x56, 0x57, 0x56, 0x53, 0x48, 0x83, 0xEC, 0x48, 0x8B, 0x7A, 0x04, 0x44, 0x8B, 0x0A, 0x48 } },
            { 0xCB3EF0, { 0x53, 0x48, 0x83, 0xC4, 0x80, 0xC5, 0xF8, 0x11, 0x74, 0x24, 0x50, 0xC5, 0xF8, 0x11, 0x7C, 0x24 } },
            0x1AC5F, 0x4F8,
            0x2B18, 0x2BA0, 0x2BB8, 0x3090, 0x3850, 0x38FC, 0x59D8, 0x5B60,
            0x808,
            0x113A8, 0x113B8, 0x113C0, 0x113C8, 0x114FC,
            0x14E10, 0x14EE0, 0x14EF8, 0x15150, 0x151F0, 0x152EC, 0x153B4, 0x153B8, 0x15918,
            0x15A88, 0x15A8A, 0x1D0D8, 0x23320, 0x25A28,
            0x2C, 0x4C, 0x58, 0x64, 0x70,
            0x514, 0x520,
            0xE80, 0xEA0, 0xED0, 0xF40, 0x1500,     // the walker's fields moved up 0x20 in this update
            0xF40, 0x5A0, 0x5B4, 0x330,             // and the bike's tuning ones 0x30
            { 0x11B9A80, { 0x57, 0x56, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xB9, 0x60, 0x08, 0x01, 0x00, 0x48, 0x69 } },
            0x10860,
            {0x10A1330, {0x57,0x56,0x53,0x48,0x83,0xEC,0x60,0xC5,0xF8,0x11,0x74,0x24,0x50,0x48,0x8B,0x81}},
            0x1D108, true,
        },
    };

    #include "staging_27212622.h"
    #include "staging_27236198.h"
    #include "staging_27267753.h"
    #include "staging_27290801.h"
    #include "staging_27314317.h"
    #include "staging_27345207.h"
    #include "staging_27397682.h"
    #include "layout_27397682.h"
    #include "staging_27427751.h"
    #include "layout_27427751.h"
    #include "staging_27700264.h"
    #include "layout_27700264.h"
    #include "staging_27678834.h"
    #include "layout_27678834.h"
    #include "staging_27634278.h"
    #include "layout_27634278.h"
    #include "staging_27601761.h"
    #include "layout_27601761.h"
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
        {&kStaging27678834, "27678834", 1798236208, 0x2235000, 0x1fc43c0, 0x1fc43e0},
        {&kStaging27634278, "27634278", 1798058623, 0x224f000, 0x1fde380, 0x1fde3a0},
        {&kStaging27601761, "27601761", 1797955046, 0x2227000, 0x1fb6380, 0x1fb63a0},
        {&kStaging27535554, "27535554", 1797708350, 0x2305000, 0x20952C0, 0x20952E0},
        {&kStaging27427751, "27427751", 1797379799, 0x22E9000, 0x20792C0, 0x20792E0},
        {&kStaging27397682, "27397682", 1797296088, 0x22C2000, 0x2052280, 0x20522A0},
        {&kStaging27345207, "27345207", 1797100152, 0x21FB000, 0x1F8B5A0, 0x1F8B5C0},
        {&kStaging27314317, "27314317", 1796986490, 0x2184000, 0x1F155C0, 0x1F155E0},
        {&kStaging27290801, "27290801", 1796913938, 0x2173000, 0x1F045C0, 0x1F045E0},
        {&kStaging27267753, "27267753", 1796842308, 0x212C000, 0x1EBD600, 0x1EBD620},
        {&kStaging27236198, "27236198", 1796746653, 0x2116000, 0x1EA75C0, 0x1EA75E0},
    };

    const game::Build* g_build = nullptr;
    bool g_currentMenu = false;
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
        for (const auto& b : kBuilds) {
            if (!HasText(b.id)) continue;
            // the id alone could be a coincidence: two of its routines must be where the table says
            if (!Same(b.place_at) || !Same(b.ground_height)) {
                snprintf(g_name, sizeof g_name, "%s %s, but its code differs", b.branch, b.id);
                Log("build: %s", g_name);
                return;
            }
            g_build = &b;
            snprintf(g_name, sizeof g_name, "%s %s", b.branch, b.id);
            Log("build: Dirt Town 0.1.0 (%s), the %s branch", b.id, b.branch);
            return;
        }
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
                (&b != &kStaging27700264 || (Same(b.creative_reader) && Same(b.creative_pipe_setter) &&
                 Same(b.catalogue) && Same(b.ship_list) && Matches27700264(b, g_exe, pointerBase))) &&
                (&b != &kStaging27678834 || (Same(b.creative_reader) && Same(b.creative_pipe_setter) &&
                 Same(b.catalogue) && Same(b.ship_list) && Matches27678834(b, g_exe, pointerBase))) &&
                (&b != &kStaging27634278 || (Same(b.creative_reader) && Same(b.creative_pipe_setter) &&
                 Same(b.catalogue) && Same(b.ship_list) && Matches27634278(b, g_exe, pointerBase))) &&
                (&b != &kStaging27601761 || (Same(b.creative_reader) && Same(b.creative_pipe_setter) &&
                 Same(b.catalogue) && Same(b.ship_list) && Matches27601761(b, g_exe, pointerBase))) &&
                (&b != &kStaging27535554 || (Same(b.creative_reader) && Same(b.creative_pipe_setter) &&
                 Same(b.catalogue) && Same(b.ship_list) && Matches27535554(b, g_exe, pointerBase))) &&
                (&b != &kStaging27427751 || (Same(b.creative_reader) && Same(b.creative_pipe_setter) &&
                 Same(b.catalogue) && Same(b.ship_list) && Matches27427751(b, g_exe, pointerBase))) &&
                (&b != &kStaging27397682 || (Same(b.creative_reader) && Same(b.creative_pipe_setter) &&
                 Same(b.catalogue) && Same(b.ship_list) && Matches27397682(b, g_exe, pointerBase)))) {
                g_build = &b;
                snprintf(g_name, sizeof g_name, "%s %s (%s)", b.branch, profile.steam, b.id);
                Log("build: %s; full DirtyTools runtime selected", g_name);
            } else {
                // Keep native controls disabled for a mismatched image.
                snprintf(g_name, sizeof g_name, "%s %s with different native code", b.branch, profile.steam);
            }
            return;
        }
        if (HasText(kStaging27212622.id)) {
            const auto& b = kStaging27212622;
            const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_exe);
            const auto image = reinterpret_cast<const IMAGE_NT_HEADERS64*>(g_exe + dos->e_lfanew);
            const bool release = image->FileHeader.TimeDateStamp == 1796672552 &&
                                 image->OptionalHeader.SizeOfImage == 34504704;
            if (release && Same(b.place_at) && Same(b.ground_height) && Same(b.cell_at) && Same(b.discharge)) {
                g_build = &b;
                snprintf(g_name, sizeof g_name, "staging 27212622 (%s)", b.id);
                Log("build: %s; full DirtyTools runtime selected", g_name);
            } else {
                g_currentMenu = true;
                snprintf(g_name, sizeof g_name, "staging 27212622 with different native code");
            }
            return;
        }
        // no id found where it should be: a build whose every routine is where its column says is that build
        for (const auto& b : kBuilds) {
            const game::Code* all[] = { &b.place_at, &b.ground_height, &b.can_spawn, &b.spawn, &b.truck_leaves,
                                        &b.catalogue, &b.ship_list, &b.kind_index, &b.tree_insert,
                                        &b.lay_snow, &b.cell_at, &b.put_cell, &b.set_season };
            bool every = true;
            for (auto c : all) every = every && Same(*c);
            if (!every) continue;
            g_build = &b;
            snprintf(g_name, sizeof g_name, "%s %s", b.branch, b.id);
            Log("build: no build id found, but all 13 routines are the %s branch's (%s)", b.branch, b.id);
            return;
        }
        snprintf(g_name, sizeof g_name, "a build the trainer does not know");
        Log("build: none of the known build ids is in dirttown.exe; the trainer stays off");
    }
}

namespace game {
    ShopBoardStatus ReadShopMembership(const char* const* names, bool* present, size_t count) {
        Look();
        const StagingRelease* profile = nullptr;
        for (const auto& candidate : staging) {
            if (candidate.build == g_build) profile = &candidate;
        }
        if (profile || g_currentMenu || g_build == &kStaging27212622) {
            // 27212622 constructs this list during station initialization. The
            // spawn predicate also filters flags, which would hide valid offers.
            struct StationKind { const char* name; unsigned char metadata[24]; };
            static_assert(sizeof(StationKind) == 32);
            __try {
                const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_exe);
                const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(g_exe + dos->e_lfanew);
                if (nt->FileHeader.TimeDateStamp != (profile ? profile->timestamp : 1796672552u) ||
                    nt->OptionalHeader.SizeOfImage != (profile ? profile->imageSize : 34504704u))
                    return ShopBoardStatus::Unsupported;
                const uintptr_t initialized = profile ? profile->boardGuard : 0x1e79540;
                const uintptr_t registry = profile ? profile->boardRows : 0x1e79560;
                if (!*reinterpret_cast<const unsigned char*>(g_exe + initialized))
                    return ShopBoardStatus::Initializing;
                const auto bounds = reinterpret_cast<const uintptr_t*>(g_exe + registry);
                uintptr_t begin = bounds[0], end = bounds[1], capacity = bounds[2];
                if (!ArrayBounds(profile && profile->build->counted_arrays,begin,end,capacity,sizeof(StationKind)))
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
        if (!g_build) return ShopBoardStatus::Unsupported;
        using KindIndex = int (*)(const void*);
        const auto lookup = reinterpret_cast<KindIndex>(Fn(g_build->kind_index));
        if (!lookup) return ShopBoardStatus::Unsupported;
        __try {
            for (size_t i = 0; i < count; ++i) {
                struct { size_t length; const char* name; } view{ strlen(names[i]), names[i] };
                present[i] = lookup(&view) >= 0;
            }
            return ShopBoardStatus::Ready;
        } __except (EXCEPTION_EXECUTE_HANDLER) { return ShopBoardStatus::Unsupported; }
    }
#ifdef DIRTYTOOLS_OFFLINE_CHECK
    void SetOfflineGameImage(uintptr_t image) { g_exe = image; }
#endif
    const Build& B() {
        Look();
        if (g_build) return *g_build;
        return g_currentMenu ? kStaging27212622 : kBuilds[0];
    }
    bool CurrentMenuBuild() { Look(); return g_currentMenu; }
    bool Known() { Look(); return g_build != nullptr; }
    bool SupportsShopProfiles() {
        Look();
        if (g_build == &kStaging27212622) return true;
        for (const auto& profile : staging)
            if (profile.build == g_build) return true;
        return false;
    }
    const char* BuildName() { Look(); return g_name; }
    uintptr_t Fn(const Code& c) {
        Look();
        const bool sceneReader = g_currentMenu && &c == &kStaging27212622.cell_at;
        return c.rva && (g_build || sceneReader) && Same(c) ? g_exe + c.rva : 0;
    }
}
