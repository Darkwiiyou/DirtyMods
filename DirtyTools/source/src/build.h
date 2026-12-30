// Native profiles selected in build.cpp. Staging selection checks the revision, PE
// metadata and anchor signatures. Each routine lookup also checks its signature.
#pragma once
#include <cstdint>
#include <cstddef>

namespace game {
    // a routine of dirttown.exe and its first 16 bytes. Bit i of `loose` lets byte i differ: an address in the
    // code that another mod may point somewhere else (the Spawn Menu kit gives the shop's kind list more rows).
    struct Code { uintptr_t rva; unsigned char head[16]; unsigned short loose = 0; };

    struct GroundLayout {
        uintptr_t width, depth, blocks_per_row, origin, base_cells, levels, voxel_pool;
    };

    struct FormatDriveLayout {
        uintptr_t table, definition, hydro, wheels, engine, pull, power, speed, brakeRise;
    };
    struct HookliftLayout {
        uintptr_t table, definition, torque, steering, brake, speed;
    };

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
        // its std::vector of every tree, standing or felled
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
        Code rock_chain_release{}; // Signature for the chain-end layout used by the rock and pipe editors.
        uintptr_t body_chains = 0, body_belt = 0;
        Code creative_item_interlock{}, creative_remove_slot{};
        uintptr_t creative_species=0;
        uintptr_t tuning_scan_begin=0xC80, tuning_scan_end=0x1000;
        // AvatarConfig walk, run, jump, swim, rock carrying mass and reach.
        uintptr_t foot_controls[6]{0x0C,0x14,0x28,0x4C,0xFC,0x100};
        uintptr_t push_force=0;       // avatar.toml [push] force_n, in newtons
        Code grade_surface{};            // live road/pad surface from a stick color
        uintptr_t grade_sticks=0;         // eight point vectors, 32-byte group, 24-byte point
        unsigned creative_pipe_slot = 57;
        unsigned position_slot = 22; // Machine::position returns four doubles.
        GroundLayout terrain{0x9C, 0xA0, 0xA4, 0xBC, 0xE8, 0x1F8, 0x230};
        FormatDriveLayout formatDrive{};
        HookliftLayout hooklift{};
        uintptr_t material_stride = 0x170;
        bool counted_arrays = false; // data, element count, capacity (27535554+)
        bool site_path_cstr = false;
        bool class_id_cstr = false;
        uintptr_t bike_power = 0; // Absolute offset within the tuning record when power moved.
        bool compact_edits = false;
        uintptr_t tree_stride = 0x2e0, tree_root = 0xc0, tree_standing = 0xe0, tree_body = 0x2c4;
        bool player_interlock = false;
        bool indirect_rebuild = false;
        bool indirect_simulation_mode = false; // Site starts with a pointer to the mode byte.
        Code terrain_loading{}; // loading stage 6, after generation and before applying the save
        uintptr_t save_path = 0; // Active slot filename, including any numbered suffix.
        uintptr_t rain = 0; // Separate weather object on 27634278.
    };

    // A direct site offset has a zero high word. For a separately owned
    // object the high word locates its pointer and the low word its field.
    constexpr uintptr_t Indirect(uintptr_t owner, uint32_t field) {
        return (owner << 32) | field;
    }

    // Normalize native array lengths at the boundary. Never infer the layout from pointer values.
    inline bool ArrayEnd(bool counted, uintptr_t begin, uintptr_t& end, size_t stride) {
        if (!counted) return true;
        if (!stride || (!begin && end) || end > (UINTPTR_MAX - begin) / stride) return false;
        end = begin + end * stride;
        return true;
    }
    inline bool ArrayBounds(bool counted, uintptr_t begin, uintptr_t& end, uintptr_t& cap, size_t stride) {
        return end <= cap && ArrayEnd(counted, begin, end, stride) && ArrayEnd(counted, begin, cap, stride);
    }

    // For hot loops already inside a guarded game-memory read.
    inline bool ArraySize(bool counted, const uintptr_t* raw, size_t stride, size_t limit, size_t& size) {
        auto end = raw[1], cap = raw[2];
        if (!stride || !ArrayBounds(counted,raw[0],end,cap,stride) || (!raw[0] && cap) ||
            end < raw[0] || (end - raw[0]) % stride) return false;
        size = (end - raw[0]) / stride;
        return size <= limit;
    }

    const Build& B();                   // the game's build (the public one's table until it is known)
    bool CurrentMenuBuild();
    bool Known();                       // the game is one of the builds in the table
    bool SupportsShopProfiles();
    inline bool FullRuntimeSupported() { return Known() && B().full_dirtytools; }
    const char* BuildName();            // "public 32f1c090b71d", "staging 9b728dc85f75", or what was found
    enum class ShopBoardStatus { Ready, Initializing, Unsupported };
    ShopBoardStatus ReadShopMembership(const char* const* names, bool* present, size_t count);
    uintptr_t Fn(const Code& c);        // the routine's address, 0 when its code is not what the table says
}
