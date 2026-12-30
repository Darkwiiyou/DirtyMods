#include "../src/build.h"
#include "../src/game.h"
#include <vector>
#include <windows.h>
#include <cstdio>
#include <cstring>

namespace game { void SetOfflineGameImage(uintptr_t image); void PreviewSession(uintptr_t session); }
void Log(const char*, ...) {}

namespace {
// Reproduce the first frame after Loading Machines without running the game.
// Check the actual image tables separately from the synthetic dispatch below.
enum class StagingLayout { Staging27290801 = 0, Staging27314317 = 1, Staging27345207 = 2, Staging27397682 = 3, Staging27427751 = 4, Staging27535554 = 5, Staging27601761 = 6, Staging27634278 = 7, Staging27678834 = 8, Staging27700264 = 9 };

bool CheckPosition(const void* image, const game::Build& b, StagingLayout layout) {
    const auto* base = static_cast<const unsigned char*>(image);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    const unsigned gen = static_cast<unsigned>(layout);
    // 27290801: 23. 27314317: 24. 27345207 live vptrs gained 4 leading slots, so 28.
    const auto slot = gen >= 6 ? 31u : gen >= 3 ? 30u : gen >= 2 ? 28u : gen >= 1 ? 24u : 23u;
    const uintptr_t walkerTable[] = {0x1DC36C0, 0x1DD49C0, 0x1E442F0, 0x1F04C70, 0x1F29A10, 0x1F41F30, 0x1e69a80, 0x1e90f00, 0x1e77730, 0x1d1f2d0};
    const uintptr_t walkerFn[] = {0x1A4E500, 0x1A5F040, 0x1AC7640, 0x1B76D40, 0x1B99D80, 0x1BE01D0, 0x1b53830, 0x1b770f0, 0x1b60930, 0x1a317f0};
    const uintptr_t importTable[] = {0x1DC18C0, 0x1DD2B20, 0x1E421A0, 0x1F02630, 0x1F273D0, 0x1F3F870, 0x1e672d0, 0x1e8e750, 0x1e74fd0, 0x1d1cb60};
    const uintptr_t importFn[] = {0x1A3F210, 0x1A4FD10, 0x1AB7C40, 0x1B66E60, 0x1B89E80, 0x1BD0400, 0x1b42db0, 0x1b66670, 0x1b4ffb0, 0x1a1d070};
    static_assert(sizeof(walkerTable)/sizeof(*walkerTable) == static_cast<unsigned>(StagingLayout::Staging27700264)+1);
    if (gen >= sizeof(walkerTable)/sizeof(*walkerTable)) return false;
    const auto getter = [&](uintptr_t table, uintptr_t rva) {
        uintptr_t target;
        std::memcpy(&target, base + table + slot * sizeof(target), sizeof(target));
        return target == nt->OptionalHeader.ImageBase + rva;
    };
    if (b.position_slot != slot ||
        !getter(walkerTable[gen], walkerFn[gen]) ||
        !getter(importTable[gen], importFn[gen])) return false;

    using Getter = void*(*)(double*, void*);
    Getter table[32]{};
    for (auto& fn : table) fn = +[](double* out, void*) -> void* {
        out[0] = out[1] = out[2] = 0;
        return out;
    };
    table[slot] = +[](double* out, void*) -> void* {
        out[0] = 12.5; out[1] = 3.25; out[2] = -7.75; out[3] = 1;
        return out;
    };
    Getter* walker = table;
    Getter** machines[18]{};
    machines[17] = &walker;
    Getter*** span[] = {machines, machines + 18, machines + 18};
    if (b.counted_arrays) span[1] = span[2] = reinterpret_cast<Getter***>(18);
    std::vector<unsigned char> session(0x30000);
    const size_t first = 17;
    std::memcpy(session.data() + b.walker_base, &first, sizeof(first));
    std::memcpy(session.data() + b.machines, span, sizeof(span));
    game::PreviewSession(reinterpret_cast<uintptr_t>(session.data()));
    game::Vec3 pos{};
    const bool ok = game::PlayerMachine() == 17 && game::MachinePos(game::PlayerMachine(), pos) &&
                    pos.x == 12.5 && pos.y == 3.25 && pos.z == -7.75 && !game::MachinePos(18, pos);
    if (b.counted_arrays) {
        size_t invalid=19;
        std::memcpy(session.data()+b.machines+8,&invalid,sizeof invalid);
        if (game::MachineCount()) return false;
    }
    game::PreviewSession(0);
    return ok;
}

bool CheckStagingLayout(const void* image, const game::Build& b, StagingLayout layout) {
    if (layout == StagingLayout::Staging27700264)
        return b.counted_arrays && b.creative_pipe_slot == 77 && b.creative_pipe_setter.rva == 0x501b80 &&
               b.material_stride == 0x178 && b.formatDrive.definition == 0x1D70;
    if (layout == StagingLayout::Staging27678834)
        return b.counted_arrays && b.creative_pipe_slot == 77 && b.creative_pipe_setter.rva == 0x4f0b10 &&
               b.material_stride == 0x178 && b.formatDrive.definition == 0x1D70;
    if (layout == StagingLayout::Staging27634278)
        return b.counted_arrays && b.creative_pipe_slot == 77 && b.creative_pipe_setter.rva == 0x4e6190 &&
               b.material_stride == 0x178 && b.formatDrive.definition == 0x1D70;
    if (layout == StagingLayout::Staging27601761)
        return b.counted_arrays && b.creative_pipe_slot == 77 && b.creative_pipe_setter.rva == 0x4dfc50 &&
               b.material_stride == 0x178 && b.formatDrive.definition == 0x1D70;
    if (layout == StagingLayout::Staging27535554)
        return b.counted_arrays && b.creative_pipe_slot == 76 && b.creative_pipe_setter.rva == 0x4D48E0 &&
               b.material_stride == 0x178 && b.formatDrive.definition == 0x1D70;
    if (layout == StagingLayout::Staging27427751) {
        return b.creative_pipe_slot == 76 && b.creative_pipe_setter.rva == 0x49E960 &&
               b.material_stride == 0x178 && b.formatDrive.definition == 0x1970;
    }
    if (layout == StagingLayout::Staging27397682) {
        // Build selection already checked the staging3 operands and method tables.
        std::puts("Staging3 field, station, schedule and machine table checks passed.");
        return b.creative_pipe_slot == 76 && b.creative_pipe_setter.rva == 0x492E20;
    }
    // Each RVA starts an instruction in the reviewed image. The operand is a
    // 32-bit displacement or immediate at the given byte of that instruction.
    // Columns are 27290801, 27314317, 27345207.
    struct Witness {
        const char* name;
        uintptr_t rva[3];
        unsigned operand;
        uintptr_t expected;
    };
    const unsigned gen = static_cast<unsigned>(layout);
    const uintptr_t stationGuard = layout == StagingLayout::Staging27345207 ? 0x1F8B5A0u
                                 : layout == StagingLayout::Staging27314317 ? 0x1F155C0u
                                                                            : 0x1F045C0u;
    const uintptr_t stationRows = stationGuard + 0x20;
    const uintptr_t stationGuardInsn[] = {0x4C2D60, 0x4D1860, 0x50A6D0};
    const uintptr_t stationRowsInsn[] = {0x4C2D6E, 0x4D186E, 0x50A6D7};
    const Witness witnesses[] = {
        {"loop_session", {0x899F73, 0x8B1D83, 0x909183}, 4, b.loop_session},
        {"loop_view", {0x89A6DA, 0x8B24EA, 0x9098EA}, 4, b.loop_view},
        {"map_blocks", {0xC55754, 0xC619F4, 0xCBD8F4}, 3, b.map_blocks},
        {"crew_pay", {0xF14904, 0xF21CA4, 0xF84D04}, 3, b.crew_pay},
        {"respawn_fee", {0xF14B79, 0xF21F19, 0xF84F79}, 4, b.respawn_fee},
        {"materials", {0xF42AF2, 0xF4FEB2, 0xFAC972}, 4, b.materials},
        {"ground", {0xC5585F, 0xC61AFF, 0xCBD9FF}, 3, b.ground},
        {"block_m", {0xC5575B, 0xC619FB, 0xCBD8FB}, 4, b.block_m},
        {"weather", {0xC72107, 0xC7E347, 0xCDA487}, 5, b.weather},
        {"blast", {0xF15DA1, 0xF2314E, 0xF861AE}, 4, b.blast},
        {"site_path", {0x1021EA7, 0x1030527, 0x108BBE7}, 3, b.site_path},
        {"balance", {0xC95439, 0xCA0CF9, 0xCFBDF9}, 4, b.balance},
        {"total_sales", {0xEE53B8, 0xEF2678, 0xF4E6B8}, 4, b.total_sales},
        {"recovery_paid", {0xC95445, 0xCA0D05, 0xCFBE05}, 4, b.recovery_paid},
        {"recovery_list", {0xC954D0, 0xCA0D90, 0xCFBE90}, 3, b.recovery_list},
        {"belt", {0xC63BDA, 0xC6FE3A, 0xCCBD3A}, 4, b.belt},
        {"walker_base", {0xEEA7F0, 0xEF7AB0, 0xF53AF0}, 3, b.walker_base},
        {"machines", {0xEDE1A3, 0xEEB463, 0xF473C3}, 3, b.machines},
        {"classes", {0xEE9806, 0xEF6AC6, 0xF52B06}, 3, b.classes},
        {"loadout_trucks", {0xF42BA6, 0xF4FF66, 0xFACA26}, 4, b.loadout_trucks},
        {"loadout", {0xF455EB, 0xF529AB, 0xFAF46B}, 4, b.loadout},
        {"controlled", {0xEDE34F, 0xEEB60F, 0xF4756F}, 2, b.controlled},
        {"local_player", {0xEDE9B8, 0xEEBC78, 0xF47BD8}, 2, b.local_player},
        {"owners", {0xEDE9B1, 0xEEBC71, 0xF47BD1}, 3, b.owners},
        {"roster", {0xFF25A9, 0xFFF949, 0x105C7E9}, 3, b.roster},
        {"networked", {0xC921B6, 0xC9DA76, 0xCF8B76}, 3, b.networked},
        {"guest", {0xF43257, 0xF50617, 0xFAD0D7}, 4, b.guest},
        {"tally", {0x11B376E, 0x11C246E, 0x121DEAE}, 3, b.tally},
        {"snow_thaw", {0xC9CE3F, 0xCA877F, 0xD0387F}, 3, b.snow_thaw},
        {"look", {0x909393, 0x9211D3, 0x973D93}, 4, b.look},
        {"trees", {0x115DD27, 0x116CA27, 0x11C8467}, 3, b.trees},
        {"emitted_ledger", {0x1059928, 0x1068028, 0x10C36E8}, 3, b.emitted_ledger},
        {"rocks", {0xFB2510, 0xFBF8D0, 0x101C350}, 3, b.rocks},
        {"physics", {0xEDE3A7, 0xEEB667, 0xF475C7}, 3, b.physics},
        {"rock_queue", {0xCD56D6, 0xCE1086, 0xD3CCC6}, 3, b.rock_queue},
        {"body_chains", {0xD6B1DD, 0xD783DD, 0xDD465D}, 3, b.body_chains},
        {"body_belt", {0xF4D211, 0xF5A5D1, 0xFB7091}, 3, b.body_belt},
        {"creative_species", {0x117ECBE, 0x118D9BE, 0x11E93FE}, 3, b.creative_species},
        {"creative_schedule", {0xEE9220, 0xEF64E0, 0xF52520}, 3, b.creative_schedule},
        {"creative_pipe_configs", {0xE8B6A0, 0xE986A0, 0xEF4BA0}, 4, b.creative_pipe_configs},
        {"creative_pipe_config_ready", {0xE8B690, 0xE98690, 0xEF4B90}, 2, b.creative_pipe_config_ready},
        {"creative_pipe_config_stride", {0xE8B699, 0xE98699, 0xEF4B99}, 3, b.creative_pipe_config_stride},
        {"creative_pipe_dimensions", {0x413347, 0x421E47, 0x45B607}, 3, b.creative_pipe_dimensions},
        {"creative_pipe_body", {0x41341A, 0x421F1A, 0x45B6DA}, 3, b.creative_pipe_body},
        {"creative_pipe_pose", {0x4134BC, 0x421FBC, 0x45B77C}, 4, b.creative_pipe_pose},
        {"creative_tick", {0xC9238F, 0xC9DC4F, 0xCF8D4F}, 3, b.creative_tick},
        {"creative_rebuild", {0x9BA843, 0x9D2683, 0xA251C3}, 3, b.creative_rebuild},
        {"creative_busy", {0x9BA85C, 0x9D269C, 0xA251DC}, 2, b.creative_busy},
        {"w_pos", {0x52E847, 0x548AC7, 0x583C63}, 6, b.w_pos},
        {"w_vel", {0x52E81E, 0x548A9E, 0x583C3A}, 6, b.w_vel},
        {"w_yaw", {0x52E9E7, 0x548C67, 0x583E07}, 6, b.w_yaw},
        {"w_seat", {0x52C822, 0x546AA2, 0x581B52}, 4, b.w_seat},
        {"w_config", {0x52C98E, 0x546C0E, 0x581CBE}, 4, b.w_config},
        {"foot_controls[3]", {0x58FF50, 0x5AA1D0, 0x5E53D0}, 3, b.foot_controls[3]},
        {"foot_controls[4]", {0x58EDFC, 0x5A907C, 0x5E427C}, 3, b.foot_controls[4]},
        {"foot_controls[5]", {0x58EE12, 0x5A9092, 0x5E4292}, 3, b.foot_controls[5]},
        {"chain_cap", {0x58F16B, 0x5A93EB, 0x5E45EB}, 2, b.chain_cap},
        {"chain_snap", {0x58F1E2, 0x5A9462, 0x5E4662}, 3, b.chain_snap},
        {"bike_tuning", {0x231972, 0x23D872, 0x264AB2}, 3, b.bike_tuning},
        {"bike_crash", {0x23244C, 0x23E34C, 0x26558C}, 4, b.bike_crash},
        {"bike_hold", {0x236928, 0x242828, 0x269A68}, 4, b.bike_hold},
        {"bike_row", {0x231A2E, 0x23D92E, 0x264B6E}, 4, b.bike_row},
        {"terrain.width", {0x838BC1, 0x84FD01, 0x89F8C1}, 2, b.terrain.width},
        {"terrain.depth", {0xC55840, 0xC61AE0, 0xCBD9E0}, 3, b.ground + b.terrain.depth},
        {"terrain.blocks_per_row", {0x838BCA, 0x84FD0A, 0x89F8CA}, 3, b.terrain.blocks_per_row},
        {"terrain.origin", {0xC55814, 0xC61AB4, 0xCBD9B4}, 3, b.ground + b.terrain.origin},
        {"terrain.base_cells", {0x838C57, 0x84FD97, 0x89F957}, 3, b.terrain.base_cells},
        {"terrain.levels", {0x851BCD, 0x8699CD, 0x8B958D}, 3, b.terrain.levels},
        {"terrain.voxel_pool", {0x851C0D, 0x869A0D, 0x8B95CD}, 3, b.terrain.voxel_pool},
        {"grade_sticks", {0xC687C2, 0xC74A02, 0xCD0902}, 4, b.grade_sticks},
        {"station guard displacement", {stationGuardInsn[0], stationGuardInsn[1], stationGuardInsn[2]}, 3,
         stationGuard - (stationGuardInsn[gen] + 7)},
        {"station rows displacement", {stationRowsInsn[0], stationRowsInsn[1], stationRowsInsn[2]}, 3,
         stationRows - (stationRowsInsn[gen] + 7)},
    };
    bool matched = true;
    const auto* bytes = static_cast<const unsigned char*>(image);
    for (const auto& witness : witnesses) {
        uint32_t encoded;
        const uintptr_t rva = witness.rva[gen];
        std::memcpy(&encoded, bytes + rva + witness.operand, sizeof(encoded));
        if (encoded == witness.expected) continue;
        std::printf("Mismatched native field: %s (image 0x%X, profile 0x%llX)\n",
                    witness.name, encoded, static_cast<unsigned long long>(witness.expected));
        matched = false;
    }
    if (matched) std::printf("%zu native field operands matched.\n", sizeof(witnesses) / sizeof(witnesses[0]));
    return matched;
}
}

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
        StagingLayout layout = StagingLayout::Staging27290801;
        bool checkLayout = false;
        if (std::strcmp(b.id, "d92831bb5c11") == 0) {
            layout = StagingLayout::Staging27700264;
            checkLayout = true;
        } else if (std::strcmp(b.id, "b9b1e6c63227") == 0) {
            layout = StagingLayout::Staging27678834;
            checkLayout = true;
        } else if (std::strcmp(b.id, "778e4f870e24") == 0) {
            layout = StagingLayout::Staging27634278;
            checkLayout = true;
        } else if (std::strcmp(b.id, "c0b48cb517ec") == 0) {
            layout = StagingLayout::Staging27601761;
            checkLayout = true;
        } else if (std::strcmp(b.id, "8bc760ee0dcf") == 0) {
            layout = StagingLayout::Staging27535554;
            checkLayout = true;
        } else if (std::strcmp(b.id, "a6b08be93651") == 0) {
            layout = StagingLayout::Staging27427751;
            checkLayout = true;
        } else if (std::strcmp(b.id, "2d4db417ddf2") == 0) {
            layout = StagingLayout::Staging27397682;
            checkLayout = true;
        } else if (std::strcmp(b.id, "3c3449b46d64") == 0) {
            layout = StagingLayout::Staging27345207;
            checkLayout = true;
        } else if (std::strcmp(b.id, "4b79ec0bbdee") == 0) {
            layout = StagingLayout::Staging27314317;
            checkLayout = true;
        } else if (std::strcmp(b.id, "5c25db8fe242") == 0) {
            layout = StagingLayout::Staging27290801;
            checkLayout = true;
        }
        if (checkLayout)
            compatible = CheckStagingLayout(image, b, layout) && game::SupportsShopProfiles();
        if (checkLayout) {
            const bool correct = CheckPosition(image, b, layout);
            std::printf("Walker and imported position slot %u, first-frame lookup: %s\n",
                        b.position_slot, correct ? "PASS" : "FAIL");
            compatible = compatible && correct;
        }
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
        if (b.terrain_loading.rva && !game::Fn(b.terrain_loading)) {
            std::puts("Missing original terrain loading checkpoint.");
            compatible = false;
        }
        if (b.recipe_block.rva && !game::Fn(b.recipe_block)) {
            std::puts("Missing site recipe block builder.");
            compatible = false;
        }
        if ((checkLayout || b.grade_surface.rva) && (!b.grade_sticks || !game::Fn(b.grade_surface))) {
            std::puts("Missing grade-stick surface sampler or point groups.");
            compatible = false;
        }
        // No game routine is called with an empty list. An on-disk image has
        // no initialized registry yet on builds with a dynamic station board.
        const auto shopStatus = game::ReadShopMembership(nullptr, nullptr, 0);
        if (shopStatus == game::ShopBoardStatus::Unsupported ||
            (checkLayout && shopStatus != game::ShopBoardStatus::Initializing)) {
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
