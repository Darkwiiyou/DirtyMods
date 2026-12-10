// The builds of Dirt Town the trainer knows, and where each keeps what the trainer uses.
//
// Steam has two branches of Dirt Town 0.1.0 with different code: the public one (32f1c090b71d) and the
// staging beta (9b728dc85f75; it was 6681a977bee2 before its 2026-12-06 update). Their session differs by a few fields here and there, so every place that
// differs is in the table below, one column per build. At start the trainer reads which build the game is
// (the build id it prints for --version), picks that column, and checks each game routine's first 16 bytes
// before it is ever called. A build that is in neither column leaves the trainer off.
//
// How a new column is found: each routine of a known build is looked for in the new code by its
// instructions (addresses masked out), and each field by lining up the code around every instruction that
// reads it (tools: scratchpad memscan\sigmap.py, fuzzy.py, offmap.py, fdiff.py), then checked in a live game.
#pragma once
#include <cstdint>
#include <cstddef>

namespace game {
    // a routine of dirttown.exe and its first 16 bytes. Bit i of `loose` lets byte i differ: an address in the
    // code that another mod may point somewhere else (the Spawn Menu kit gives the shop's kind list more rows).
    struct Code { uintptr_t rva; unsigned char head[16]; unsigned short loose = 0; };

    struct Build {
        const char* id;                 // what `dirttown --version` prints after the version
        const char* branch;             // the Steam branch it ships on
        // routines
        Code place_at, ground_height, can_spawn, spawn, truck_leaves;
        Code catalogue, ship_list, kind_index, tree_insert;             // the shop
        Code lay_snow, cell_at, put_cell, set_season;                   // weather and snow
        // the play loop: session = align32(rsp + loop_session); [rsp + loop_view] is the camera's view
        uintptr_t loop_session, loop_view;
        // session offsets
        uintptr_t map_blocks, crew_pay, respawn_fee, materials, ground, block_m, blast, site_path;
        uintptr_t weather;              // the weather's block: +0 snow waiting to settle, +4 snowfall, +0xC air,
                                        // +0x28 melt rate, +0x60 rain, +0x64 wetness, +0x84 season
        uintptr_t balance, total_sales, recovery_paid, recovery_list, belt;
        uintptr_t walker_base, machines, classes, loadout_trucks, loadout, controlled, local_player, owners, roster;
        uintptr_t networked, guest, tally, snow_thaw, look;
        // inside the blast settings (rock.toml [blast]): each a pair of floats
        uintptr_t blast_crater, blast_launch, blast_spray, blast_soil, blast_rock_soil;
        // inside the avatar config (avatar.toml, the walker's +0x14E0): [chain] max_chains (int, how many tow
        // chains the site holds before the oldest is put away) and snap_kn (float: a tow chain or winch line
        // whose segment pulls more than this many kN snaps). 0: the build's chains have neither
        uintptr_t chain_cap, chain_snap;
        // the walker (the player on foot, a machine): position (dvec4), velocity (vec4), heading (float, radians),
        // the machine number it sits in (-1 on foot) and its AvatarConfig* (avatar.toml)
        uintptr_t w_pos, w_vel, w_yaw, w_seat, w_config;
        // the dirt bike: the bike's tuning pointer, and in the tuning crash_land and hold_dv (the limits a landing or
        // a hit must stay under to keep the rider on), and where its mass, wheelbase, thrust, brake ... power row starts
        uintptr_t bike_tuning, bike_crash, bike_hold, bike_row;
        // the site's trees: the game's own "this felled tree is gone" (session, index), and where the session keeps
        // its std::vector of every tree, standing or felled (0x2E0 bytes a tree in both builds)
        Code remove_tree;
        uintptr_t trees;
        Code discharge{};               // active material from a machine outlet
        uintptr_t emitted_ledger = 0;
        bool full_dirtytools = false;
        Code recipe_block{};            // site recipe -> 32 x 32 primary terrain columns
        Code rock_find{}, rock_pose{}, rock_place{}, rock_held{}, rock_remove{}, rock_crush{}, rock_planes{}, rock_vertices{}, rock_sync{}, rock_contacts{};
        uintptr_t rocks = 0, physics = 0, rock_queue = 0;
        Code creative_init{}, creative_destroy{}, creative_append{}, creative_reader{}, creative_deliver{}, creative_pipe_setter{};
        uintptr_t creative_pipe_configs=0, creative_pipe_config_ready=0, creative_pipe_config_stride=0;
        uintptr_t creative_pipe_dimensions=0, creative_pipe_body=0, creative_pipe_pose=0;
        uintptr_t creative_schedule = 0, creative_tick = 0, creative_rebuild = 0, creative_busy = 0;
        Code rock_chain_release{}; // Identifies the staging chain-end layout used by the rock and pipe editors.
        Code creative_item_interlock{}, creative_remove_slot{};
        uintptr_t creative_species=0;
        uintptr_t tuning_scan_begin=0xC80, tuning_scan_end=0x1000;
        // AvatarConfig walk, run, jump, swim, rock carrying mass and reach.
        uintptr_t foot_controls[6]{0x0C,0x14,0x28,0x4C,0xFC,0x100};
    };

    const Build& B();                   // the game's build (the public one's table until it is known)
    bool CurrentMenuBuild();
    bool Known();                       // the game is one of the builds in the table
    inline bool FullRuntimeSupported() { return Known() && B().full_dirtytools; }
    const char* BuildName();            // "public 32f1c090b71d", "staging 9b728dc85f75", or what was found
    enum class ShopBoardStatus { Ready, Initializing, Unsupported };
    ShopBoardStatus ReadShopMembership(const char* const* names, bool* present, size_t count);
    uintptr_t Fn(const Code& c);        // the routine's address, 0 when its code is not what the table says
}
