// Check the fields against the same instructions in the running game and
// in the offline verifier. The two terrain operands include the session base.
bool Matches27634278(const game::Build& b, uintptr_t image, uintptr_t pointerBase) {
    const auto* base = reinterpret_cast<const unsigned char*>(image);
    struct Field { const char* name; uintptr_t operand, expected; unsigned width; };
    const Field fields[] = {
        {"balance owner", 0xd675fb, b.balance >> 32, 4},
        {"loadout_trucks owner", 0xf69d07, b.loadout_trucks >> 32, 4},
        {"grade_sticks owner", 0xcb37c0, b.grade_sticks >> 32, 4},
        {"rain owner", 0x12115e0, b.rain >> 32, 4},
        {"material_stride", 0x7246c2, b.material_stride, 4},
        {"drive.definition", 0x1b66373, b.formatDrive.definition, 4},
        {"drive.engine", 0x1b66379, b.formatDrive.engine, 4},
        {"drive.hydro", 0x2090ec, b.formatDrive.hydro, 4},
        {"drive.wheels", 0x2090f9, b.formatDrive.wheels, 4},
        {"drive.pull", 0x404abe, b.formatDrive.pull, 4},
        {"drive.power", 0x404aaa, b.formatDrive.power, 4},
        {"drive.speed", 0x38390b, b.formatDrive.speed, 4},
        {"drive.brakeRise", 0x405320, b.formatDrive.brakeRise, 4},
        {"hooklift.definition", 0x1b81493, b.hooklift.definition, 4},
        {"hooklift.torque", 0x3ef924, b.hooklift.torque, 4},
        {"hooklift.steering", 0x37d177, b.hooklift.steering, 4},
        {"hooklift.brake", 0x3efc2f, b.hooklift.brake, 1},
        {"hooklift.speed", 0x3ef83c, b.hooklift.speed, 1},
        {"loop_session", 0x950477, b.loop_session, 4},
        {"loop_view", 0x95233f, b.loop_view, 4},
        {"map_blocks", 0xca5d37, b.map_blocks, 4},
        {"crew_pay", 0xeed1f4, b.crew_pay, 4},
        {"respawn_fee", 0xd675e6, b.respawn_fee, 4},
        {"materials", 0xf69d51, b.materials, 4},
        {"ground", 0xca5cc8, b.ground, 4},
        {"block_m", 0xca5d3f, b.block_m, 4},
        {"weather", 0xcbb9be, b.weather, 4},
        {"blast", 0xf07c66, b.blast, 4},
        {"site_path", 0x111f52b, b.site_path, 4},
        {"balance", 0xd67608, uint32_t(b.balance), 1},
        {"total_sales", 0xf65e8b, uint32_t(b.total_sales), 4},
        {"recovery_paid", 0xd6761f, uint32_t(b.recovery_paid), 4},
        {"recovery_list", 0xd67638, uint32_t(b.recovery_list), 4},
        {"belt", 0xcaf427, b.belt, 4},
        {"walker_base", 0x1b130d5, b.walker_base, 4},
        {"machines", 0x1b130e4, b.machines, 4},
        {"classes", 0xcce78a, b.classes, 4},
        {"loadout_trucks", 0xf69de3, uint32_t(b.loadout_trucks), 1},
        {"loadout owner", 0xf07d46, b.loadout >> 32, 4},
        {"loadout", 0xf07d57, uint32_t(b.loadout), 4},
        {"controlled", 0xef4201, b.controlled, 4},
        {"local_player", 0xef455a, b.local_player, 4},
        {"owners", 0xef4554, b.owners, 4},
        {"roster", 0x1047ca9, b.roster, 4},
        {"networked", 0xdded8e, b.networked, 4},
        {"guest", 0xd675d7, b.guest, 4},
        {"tally", 0x1219df1, b.tally, 4},
        {"snow_thaw", 0xf09dff, b.snow_thaw, 4},
        {"look", 0x9c203a, b.look, 4},
        {"trees", 0x11d557e, b.trees, 4},
        {"emitted_ledger", 0x10afe1b, b.emitted_ledger, 4},
        {"rocks", 0xff812a, b.rocks, 4},
        {"physics", 0x11d5649, b.physics, 4},
        {"rock_queue", 0xd0b7a6, b.rock_queue + 8, 4},
        {"body_chains", 0xd97ced, b.body_chains >> 32, 4},
        {"body_belt", 0xd6fbf3, b.body_belt >> 32, 4},
        {"creative_species", 0x122177d, b.creative_species, 4},
        {"creative_schedule", 0xefa297, b.creative_schedule, 4},
        {"creative_pipe_configs", 0xeb3104, b.creative_pipe_configs, 4},
        {"creative_pipe_config_ready", 0xeb30f2, b.creative_pipe_config_ready, 4},
        {"creative_pipe_config_stride", 0xeb30fc, b.creative_pipe_config_stride, 4},
        {"creative_pipe_dimensions", 0x4e61ea, b.creative_pipe_dimensions, 4},
        {"creative_pipe_body", 0x4e62b4, b.creative_pipe_body, 4},
        {"creative_pipe_pose", 0x4e6373, b.creative_pipe_pose, 4},
        {"creative_tick", 0xddee8f, b.creative_tick, 4},
        {"creative_rebuild", 0xfb041d, b.creative_rebuild, 4},
        {"creative_busy", 0xfb0426, b.creative_busy, 4},
        {"w_pos", 0x5fb0da, b.w_pos, 4},
        {"w_vel", 0x5fb0c9, b.w_vel, 4},
        {"w_yaw", 0x5fb275, b.w_yaw, 4},
        {"w_seat", 0x5f82f5, b.w_seat, 4},
        {"w_config", 0x5f8442, b.w_config, 4},
        {"chain_cap", 0x65672c, b.chain_cap, 4},
        {"chain_snap", 0x65677a, b.chain_snap, 4},
        {"bike_tuning", 0x2e502c, b.bike_tuning, 4},
        {"bike_crash", 0x2e5e78, b.bike_crash, 4},
        {"bike_hold", 0x2e99d0, b.bike_hold, 4},
        {"bike_power", 0x2ce8c2, b.bike_power, 4},
        {"bike_row", 0x2e514a, b.bike_row, 4},
        {"terrain.width", 0x8dd643, b.terrain.width, 4},
        {"terrain.depth", 0xca5ca9, b.ground + b.terrain.depth, 4},
        {"terrain.blocks_per_row", 0x8dd64d, b.terrain.blocks_per_row, 4},
        {"terrain.origin", 0xca5c91, b.ground + b.terrain.origin, 4},
        {"terrain.base_cells", 0x8dd6da, b.terrain.base_cells, 4},
        {"terrain.levels", 0x8f8092, b.terrain.levels, 4},
        {"terrain.voxel_pool", 0x8f80ae, b.terrain.voxel_pool, 4},
        {"grade_sticks", 0xcb37ed, uint32_t(b.grade_sticks), 1},
        {"foot_controls[0]", 0x655578, b.foot_controls[0], 1},
        {"foot_controls[1]", 0x65559e, b.foot_controls[1], 1},
        {"foot_controls[2]", 0x6555fd, b.foot_controls[2], 1},
        {"foot_controls[3]", 0x657491, b.foot_controls[3], 4},
        {"foot_controls[4]", 0x6563c6, b.foot_controls[4], 4},
        {"foot_controls[5]", 0x6563dc, b.foot_controls[5], 4},
    };
    for (const auto& f : fields) {
        uint32_t actual = 0;
        memcpy(&actual, base + f.operand, f.width);
        if (actual != f.expected) {
            Log("staging4 field mismatch: %s", f.name);
            return false;
        }
    }
    auto method = [&](uintptr_t table, unsigned slot, uintptr_t rva) {
        uintptr_t target;
        memcpy(&target, base + table + sizeof(target) * slot, sizeof(target));
        return target == pointerBase + rva;
    };
    // Adjacent configuration fields have identical instruction shapes. Verify the key
    // passed to the config reader as well as its destination displacement.
    auto namedField = [&](uintptr_t instruction, const char* key) {
        if (memcmp(base + instruction, "\x48\x8d\x15", 3)) return false;
        int32_t displacement;
        memcpy(&displacement,base+instruction+3,sizeof displacement);
        const auto text = int64_t(instruction) + 7 + displacement;
        const auto bytes = strlen(key) + 1;
        return text >= 0 && uint64_t(text) + bytes <= 0x224f000 && !memcmp(base+text,key,bytes);
    };
    // Follow loadout.toml into its reader. The next config block is roads.toml.
    // The simulation step loads the state pointer before testing its mode byte.
    return b.indirect_simulation_mode &&
           !memcmp(base + 0xef90b7, "\x48\x8b\x01\x80\x38\x00\x0f\x85", 8) &&
           !memcmp(base + 0xf07d43, "\x49\x8b\x86", 3) &&
           namedField(0xf07d4a, "loadout.toml") &&
           !memcmp(base + 0xf07d54, "\x48\x8d\x98", 3) &&
           !memcmp(base + 0xf07d60, "\x48\x89\xda\x48\x89\xf1\xe8\x75\xa4\x7b\xff", 11) &&
           namedField(0x6c2239, "cruise_mps") &&
           namedField(0x6c2283, "lat_accel") &&
           namedField(0x6c229c, "brake_decel") &&
           namedField(0x6c22ce, "idle_s") &&
           namedField(0x6c2300, "settle_s") &&
           namedField(0x2ce8d6, "power") &&
           namedField(0x655579, "walk.speed") &&
           namedField(0x65559f, "walk.run") &&
           namedField(0x6555fe, "walk.jump_speed") &&
           namedField(0x657495, "swim.speed") &&
           namedField(0x6563ca, "rock_carry.max_kg") &&
           namedField(0x6563e0, "rock_carry.reach_m") &&
           method(0x1e90f00, b.position_slot, 0x1b770f0) &&
           method(b.formatDrive.table, b.position_slot, 0x1b66670) &&
           method(b.formatDrive.table, 5, 0x1b66370) &&
           method(b.hooklift.table, 5, 0x1b81490) &&
           method(0x1e8f8a0, b.creative_pipe_slot, b.creative_pipe_setter.rva) &&
           !memcmp(base + 0x100cac3, "\xe8\x78\x67\x4b\xff", 5) && // Rock placement reads a world pose
           !memcmp(base + 0x1220140, "\x4f\x8d\x64\x6d\x00\x49\xc1\xe4\x08\x4c\x03\xa3\x70\xda\x00\x00\x41\x80\xbc\x24\x00\x01\x00\x00\x00", 25) && // Tree stride, standing flag and physics owner
           !memcmp(base + 0x11d557b, "\x48\x8b\xb1\x70\xda\x00\x00\x48\x8d\x3c\x52\x45\x0f\xb6\xc0\x48\x8d\x44\x24\x40\x48\x89\xcb\x48\xc1\xe7\x08", 27) && // Tree removal index
           !memcmp(base + 0xe708a6, "\xc4\xc1\x7a\x10\x52\x38\xc4\xc1\x7a\x10\x5a\x3c", 12) && // Edit coordinates
           !memcmp(base + 0xe42103, "\x48\x8b\x9e\xb0\x00\x00\x00\x80\x3b\x00\x0f\x84\x35\x01\x00\x00\xc5\xfa\x10\x8e", 20) && // Borrowed species and scale
           !memcmp(base + 0xe743f7, "\x41\x80\xba\xdc\x03\x00\x00\x00\x0f\x85\xa5\xe2\xff\xff\x41\x83\xba\x80\x02\x00\x00\x00", 22) && // Rock orientation and seed
           !memcmp(base + 0x776c72, "\xc5\xfa\x10\x95\xc0\x04\x00\x00\xc5\xf8\x57\xc0\xc5\xfa\x10\x9d\xc4\x04\x00\x00", 20) && // Rock sink range
           !memcmp(base + 0x77b36c, "\xc5\xfa\x10\x95\xc4\x03\x00\x00\x48\x8d\x15\x22\x65\x5a\x01\x48\x89\xf1\xe8\x0d\x07\xfe\xff\x8b\x85\xe8\x03\x00\x00", 29) && // Height, variant and rotation
           b.class_id_cstr &&
           !memcmp(base + 0xcce787, "\x49\x8b\x81\x88\x18\x01\x00\x4a\x8b\x04\xd8\x48\x8b\x00", 14) && // Placement class pointer
           !memcmp(base + 0xccfae5, "\xe8\x06\xeb\xff\xff\x48\x89\xc1\x48\x89\xc5\xe8\xeb\xf5\xca\x00", 16) && // Class getter result passed to strlen
           !memcmp(base + 0x104e7a5, "\x48\x8b\x92\xf8\x3f\x00\x00\x80\x3a\x00", 10) && // Terminated site path
           !memcmp(base + 0x1b66370, "\x48\x8b\x81\x70\x1d\x00\x00\x48\x05\xa0\x00\x00\x00\xc3", 14) && // Format 2 engine
           !memcmp(base + 0x1b81490, "\x48\x8b\x81\x68\x10\x00\x00\xc3", 8) && // Hooklift spec
           !memcmp(base + 0x591d14, "\x0f\xb6\x05\x65\xc6\xa4\x01", 7) && // Board guard
           !memcmp(base + 0x591d59, "\x48\x8b\x05\x40\xc6\xa4\x01\x48\x89\x07\x48\x8b\x05\x3e\xc6\xa4\x01", 17) && // Board rows and count
           !memcmp(base + 0x5922a1, "\x48\xc1\xe0\x05", 4) && // Board stride
           !memcmp(base + 0x1b7aed4, "\x4c\x8b\x41\x08\x4c\x39\xc2\x73\x11", 9) && // Machine index bounded by count
           !memcmp(base + 0x103ffe3, "\x4d\x8b\x84\x24\x78\x18\x01\x00\x4d\x8b\x94\x24\x70\x18\x01\x00", 16) && // Machine count and pointer
           !memcmp(base + 0xe5ab6, "\x48\x8b\x30\x48\x8b\x40\x08\x48\x8d\x04\xc0\x48\x8d\x3c\xc6", 15) && // Catalogue count and stride
           !memcmp(base + 0xefb402, "\x48\x81\xc6\x00\x06\x00\x00", 7) && // Edit stride
           !memcmp(base + 0x1a0a25e, "\x48\x8d\x0c\x40\x48\xc1\xe1\x09\x48\x03\x0b\xe8\x32\xfc\x14\x00\x48\x83\x43\x08", 20) && // Append one counted edit
           !memcmp(base + 0xff8147, "\x48\x05\x80\x04\x00\x00", 6) && // Rock stride
           !memcmp(base + 0xd97d32, "\x48\x81\xee\x20\x04\x00\x00", 7); // Chain stride
}
