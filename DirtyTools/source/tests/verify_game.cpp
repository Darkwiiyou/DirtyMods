#include "../src/build.h"
#include <windows.h>
#include <cstdio>

namespace game { void SetOfflineGameImage(uintptr_t image); }
void Log(const char*, ...) {}

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) {
        std::fputs("Supply the path to dirttown.exe.\n", stderr);
        return 2;
    }
    HANDLE file = CreateFileW(argv[1], GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        std::fprintf(stderr, "Could not open the game executable (Windows error %lu).\n", GetLastError());
        return 2;
    }
    HANDLE mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY | SEC_IMAGE_NO_EXECUTE, 0, 0, nullptr);
    void* image = mapping ? MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0) : nullptr;
    if (!image) {
        std::fprintf(stderr, "Could not map the executable for reading (Windows error %lu).\n", GetLastError());
        if (mapping) CloseHandle(mapping);
        CloseHandle(file);
        return 2;
    }
    game::SetOfflineGameImage(reinterpret_cast<uintptr_t>(image));
    std::printf("Game: %s\n", game::BuildName());
    bool compatible = game::FullRuntimeSupported();
    if (compatible) {
        const auto& b = game::B();
        struct Routine { const char* name; const game::Code& code; };
        const Routine routines[] = {
            {"relocation", b.place_at}, {"ground height", b.ground_height},
            {"spawn eligibility", b.can_spawn}, {"spawn", b.spawn}, {"truck departure", b.truck_leaves},
            {"catalogue", b.catalogue}, {"ship list", b.ship_list},
            {"tree insertion", b.tree_insert}, {"snow", b.lay_snow}, {"terrain read", b.cell_at},
            {"terrain write", b.put_cell}, {"season", b.set_season}, {"tree removal", b.remove_tree},
            {"material rain", b.discharge},
        };
        for (const auto& routine : routines) {
            if (routine.code.rva && game::Fn(routine.code)) continue;
            std::printf("Missing or mismatched routine: %s\n", routine.name);
            compatible = false;
        }
        if (b.rocks) {
            const Routine rockRoutines[] = {
                {"rock_find", b.rock_find},
                {"rock_pose", b.rock_pose},
                {"rock_sync", b.rock_sync},
                {"rock_contacts", b.rock_contacts},
                {"rock_place", b.rock_place},
                {"rock attachment check", b.rock_chain_release.rva ? b.rock_chain_release : b.rock_held},
                {"rock_remove", b.rock_remove},
                {"rock_crush", b.rock_crush},
                {"rock_planes", b.rock_planes},
                {"rock_vertices", b.rock_vertices},
            };
            for (const auto& routine : rockRoutines) {
                if (game::Fn(routine.code)) continue;
                std::printf("Missing or mismatched routine: %s\n", routine.name);
                compatible = false;
            }
        }
        if (b.creative_schedule &&
            (!game::Fn(b.creative_init) || !game::Fn(b.creative_destroy) || !game::Fn(b.creative_append) ||
             !game::Fn(b.creative_reader) || !game::Fn(b.creative_deliver) || !game::Fn(b.creative_pipe_setter) ||
             !game::Fn(b.creative_item_interlock) || !game::Fn(b.creative_remove_slot) || !game::Fn(b.remove_tree))) {
            std::puts("Missing Creative tick schedule or station delivery.");
            compatible = false;
        }
        if (b.recipe_block.rva && !game::Fn(b.recipe_block)) {
            std::puts("Missing site recipe block builder.");
            compatible = false;
        }
        // No game routine is called with an empty list. An on-disk image has
        // no initialized registry yet on builds with a dynamic station board.
        if (game::ReadShopMembership(nullptr, nullptr, 0) == game::ShopBoardStatus::Unsupported) {
            std::puts("Missing station membership lookup.");
            compatible = false;
        }
    }
    if (compatible) std::puts("Full runtime profile selected. Native routine and shop lookup checks passed. Gameplay requires separate testing.");
    else if (game::CurrentMenuBuild()) std::puts("Partial profile: station catalogue settings and material volume. Native gameplay controls are unresolved.");
    else std::puts("Full DirtyTools compatibility check failed.");
    UnmapViewOfFile(image);
    CloseHandle(mapping);
    CloseHandle(file);
    return compatible ? 0 : 1;
}
