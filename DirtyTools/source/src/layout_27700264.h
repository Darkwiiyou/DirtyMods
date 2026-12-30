// Check the fields against the same instructions in the running game and
// in the offline verifier. The two terrain operands include the session base.
bool Matches27700264(const game::Build& b, uintptr_t image, uintptr_t pointerBase) {
    const auto* base = reinterpret_cast<const unsigned char*>(image);
    struct Field { const char* name; uintptr_t operand, expected; unsigned width; };
    const Field fields[] = {
        {"balance owner", 0xcf8acb, b.balance >> 32, 4},
        {"loadout_trucks owner", 0xec43de, b.loadout_trucks >> 32, 4},
        {"grade_sticks owner", 0xc48aa0, b.grade_sticks >> 32, 4},
        {"rain owner", 0x113dae4, b.rain >> 32, 4},
        {"material_stride", 0x748892, b.material_stride, 4},
        {"drive.definition", 0x1a1cd73, b.formatDrive.definition, 4},
        {"drive.engine", 0x1a1cd79, b.formatDrive.engine, 4},
        {"drive.hydro", 0x1ec1d8, b.formatDrive.hydro, 4},
        {"drive.wheels", 0x1ec1e5, b.formatDrive.wheels, 4},
        {"drive.pull", 0x42b1be, b.formatDrive.pull, 4},
        {"drive.power", 0x42b1aa, b.formatDrive.power, 4},
        {"drive.speed", 0x39eccb, b.formatDrive.speed, 4},
        {"drive.brakeRise", 0x42ba20, b.formatDrive.brakeRise, 4},
        {"hooklift.definition", 0x1a3c023, b.hooklift.definition, 4},
        {"hooklift.torque", 0x417324, b.hooklift.torque, 4},
        {"hooklift.steering", 0x39493c, b.hooklift.steering, 4},
        {"hooklift.brake", 0x41762f, b.hooklift.brake, 1},
        {"hooklift.speed", 0x41723c, b.hooklift.speed, 1},
        {"loop_session", 0x9192cf, b.loop_session, 4},
        {"loop_view", 0x919efd, b.loop_view, 4},
        {"map_blocks", 0xc39927, b.map_blocks, 4},
        {"crew_pay", 0xe2f300, b.crew_pay, 4},
        {"respawn_fee", 0xcf8ab6, b.respawn_fee, 4},
        {"materials", 0xec4429, b.materials, 4},
        {"ground", 0xc398b8, b.ground, 4},
        {"block_m", 0xc3992f, b.block_m, 4},
        {"weather", 0xc53843, b.weather >> 32, 4},
        {"blast", 0xe74a82, b.blast, 4},
        {"site_path", 0x1060699, b.site_path, 4},
        {"balance", 0xcf8ad8, uint32_t(b.balance), 1},
        {"total_sales", 0xec0a5d, uint32_t(b.total_sales), 4},
        {"recovery_paid", 0xcf8aef, uint32_t(b.recovery_paid), 4},
        {"recovery_list", 0xcf8b08, uint32_t(b.recovery_list), 4},
        {"belt", 0xc44707, b.belt, 4},
        {"walker_base", 0x19e0055, b.walker_base, 4},
        {"machines", 0x19e0064, b.machines, 4},
        {"classes", 0xc689ea, b.classes, 4},
        {"loadout_trucks", 0xec47c2, uint32_t(b.loadout_trucks), 1},
        {"loadout owner", 0xe74b5f, b.loadout >> 32, 4},
        {"loadout", 0xe74b70, uint32_t(b.loadout), 4},
        {"controlled", 0xe4bab1, b.controlled, 4},
        {"local_player", 0xe4be1a, b.local_player, 4},
        {"owners", 0xe4be14, b.owners, 4},
        {"roster", 0xf90157, b.roster, 4},
        {"networked", 0xd6980e, b.networked, 4},
        {"guest", 0xcf8aa7, b.guest, 4},
        {"tally", 0x11469f1, b.tally, 4},
        {"snow_thaw owner", 0xe75760, b.snow_thaw >> 32, 4},
        {"snow_thaw", 0xe765f1, uint32_t(b.snow_thaw), 1},
        {"look", 0x9875ff, b.look, 4},
        {"trees", 0x110819f, b.trees, 4},
        {"emitted_ledger", 0xff88e8, b.emitted_ledger, 4},
        {"rocks", 0xf4b525, b.rocks, 4},
        {"physics", 0x11082d3, b.physics, 4},
        {"rock_queue", 0xc9c5f6, b.rock_queue + 8, 4},
        {"body_chains", 0xd27a1d, b.body_chains >> 32, 4},
        {"body_belt", 0xd010f3, b.body_belt >> 32, 4},
        {"creative_species", 0x114d4eb, b.creative_species, 4},
        {"creative_schedule", 0xe52698, b.creative_schedule, 4},
        {"creative_pipe_configs", 0xe27dae, b.creative_pipe_configs, 4},
        {"creative_pipe_config_ready", 0xe27cd9, b.creative_pipe_config_ready, 4},
        {"creative_pipe_config_stride", 0xe27da6, b.creative_pipe_config_stride, 4},
        {"creative_pipe_dimensions", 0x501bda, b.creative_pipe_dimensions, 4},
        {"creative_pipe_body", 0x501ca4, b.creative_pipe_body, 4},
        {"creative_pipe_pose", 0x501d63, b.creative_pipe_pose, 4},
        {"creative_tick", 0xd6990f, b.creative_tick, 4},
        {"creative_rebuild", 0xf00199, b.creative_rebuild, 4},
        {"creative_busy", 0xf001ae, b.creative_busy, 4},
        {"w_pos", 0x61c8d7, b.w_pos, 4},
        {"w_vel", 0x61ca38, b.w_vel, 4},
        {"w_yaw", 0x61ca44, b.w_yaw, 4},
        {"w_seat", 0x619a9c, b.w_seat, 4},
        {"w_config", 0x619be5, b.w_config, 4},
        {"chain_cap", 0x68012f, b.chain_cap, 4},
        {"chain_snap", 0x680181, b.chain_snap, 4},
        {"bike_tuning", 0x2df094, b.bike_tuning, 4},
        {"bike_crash", 0x2dff68, b.bike_crash, 4},
        {"bike_hold", 0x2e33fd, b.bike_hold, 4},
        {"bike_power", 0x2c37d7, b.bike_power, 4},
        {"bike_row", 0x2df1ba, b.bike_row, 4},
        {"terrain.width", 0x8b6420, b.terrain.width, 4},
        {"terrain.depth", 0xc39899, b.ground + b.terrain.depth, 4},
        {"terrain.blocks_per_row", 0x8b642a, b.terrain.blocks_per_row, 4},
        {"terrain.origin", 0xc39881, b.ground + b.terrain.origin, 4},
        {"terrain.base_cells", 0x8b6463, b.terrain.base_cells, 4},
        {"terrain.levels", 0x8cabb2, b.terrain.levels, 4},
        {"terrain.voxel_pool", 0x8cabce, b.terrain.voxel_pool, 4},
        {"grade_sticks", 0xc48acd, uint32_t(b.grade_sticks), 1},
        {"push.force_n", 0x67ee85, b.push_force, 1},
        {"foot_controls[0]", 0x67eddd, b.foot_controls[0], 1},
        {"foot_controls[1]", 0x67ee07, b.foot_controls[1], 1},
        {"foot_controls[2]", 0x67ee70, b.foot_controls[2], 1},
        {"foot_controls[3]", 0x680f9f, b.foot_controls[3], 4},
        {"foot_controls[4]", 0x67fd7b, b.foot_controls[4], 4},
        {"foot_controls[5]", 0x67fd93, b.foot_controls[5], 4},
    };
    for (const auto& f : fields) {
        uint32_t actual = 0;
        memcpy(&actual, base + f.operand, f.width);
        if (actual != f.expected) {
            Log("staging5 field mismatch: %s", f.name);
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
        return text >= 0 && uint64_t(text) + bytes <= 0x20b0000 && !memcmp(base+text,key,bytes);
    };
    // Follow loadout.toml into its reader. The next config block is roads.toml.
    // The simulation step loads the state pointer before testing its mode byte.
    return b.indirect_simulation_mode &&
           !memcmp(base + 0xe513d7, "\x48\x8b\x01\x80\x38\x00\x0f\x85", 8) &&
           !memcmp(base + 0xe74b5c, "\x48\x8b\x85", 3) &&
           namedField(0xe74b63, "loadout.toml") &&
           !memcmp(base + 0xe74b6d, "\x48\x8d\x98", 3) &&
           !memcmp(base + 0xe74b79, "\x48\x89\xda\x4c\x89\xe9\xe8\x8c\x14\x88\xff", 11) &&
           namedField(0x6f606c, "cruise_mps") &&
           namedField(0x6f60ae, "lat_accel") &&
           namedField(0x6f60c7, "brake_decel") &&
           namedField(0x6f60f9, "idle_s") &&
           namedField(0x6f612b, "settle_s") &&
           namedField(0x2c37cc, "power") &&
           namedField(0x67ede3, "walk.speed") &&
           namedField(0x67ee0d, "walk.run") &&
           namedField(0x67ee76, "walk.jump_speed") &&
           namedField(0x680fa8, "swim.speed") &&
           namedField(0x67fd84, "rock_carry.max_kg") &&
           namedField(0x67fd9c, "rock_carry.reach_m") &&
           method(0x1d1f2d0, b.position_slot, 0x1a317f0) &&
           method(b.formatDrive.table, b.position_slot, 0x1a1d070) &&
           method(b.formatDrive.table, 5, 0x1a1cd70) &&
           method(b.hooklift.table, 5, 0x1a3c020) &&
           method(0x1d1dc60, b.creative_pipe_slot, b.creative_pipe_setter.rva) &&
           !memcmp(base + 0xf4bfe1, "\xe8\x4a\xfa\x59\xff", 5) && // Rock placement reads a world pose
           !memcmp(base + 0x114bdc0, "\x4f\x8d\x0c\x52\x49\xc1\xe1\x08\x4c\x03\x8b\x38\xda\x00\x00\x41\x80\xb9\x00\x01\x00\x00\x00\x75\x57", 25) && // Tree stride, standing flag and physics owner
           !memcmp(base + 0x110819c, "\x48\x8b\xb1\x38\xda\x00\x00\x48\x8d\x3c\x52\x45\x0f\xb6\xc0\x48\x8d\x44\x24\x40\x48\x89\xcb\x48\xc1\xe7\x08", 27) && // Tree removal index
           !memcmp(base + 0xdebd67, "\xc5\xfa\x10\x53\x38\xc5\xfa\x10\x5b\x3c\xeb\x15", 12) && // Edit coordinates
           !memcmp(base + 0xdc5c53, "\x48\x8b\x9e\xb0\x00\x00\x00\x80\x3b\x00\x0f\x84\x35\x01\x00\x00\xc5\xfa\x10\x8e", 20) && // Borrowed species and scale
           !memcmp(base + 0xded5c1, "\x80\xbb\xdc\x03\x00\x00\x00\x0f\x85\x84\xfa\xff\xff\x83\xbb\x80\x02\x00\x00\x00\x0f\x84", 22) && // Rock orientation and seed
           !memcmp(base + 0x78f561, "\xc5\xfa\x10\x93\xc0\x04\x00\x00\xc5\xf8\x57\xc0\xc5\xfa\x10\x9b\xc4\x04\x00\x00", 20) && // Rock sink range
           !memcmp(base + 0x79011d, "\xc5\xfa\x10\x93\xc4\x03\x00\x00\x48\x8d\x15\x39\x61\x42\x01\x48\x89\xf9\xe8\xac\x51\xfe\xff\xba\x70\x00\x00\x00\x48", 29) && // Height, variant and rotation
           b.class_id_cstr &&
           !memcmp(base + 0xc689e7, "\x49\x8b\x81\x38\x18\x01\x00\x4a\x8b\x04\xd8\x48\x8b\x00", 14) && // Placement class pointer
           !memcmp(base + 0xc69dc5, "\xe8\x86\xea\xff\xff\x48\x89\xc1\x48\x89\xc5\xe8\x4b\xab\xc3\x00", 16) && // Class getter result passed to strlen
           !memcmp(base + 0xf95925, "\x48\x8b\x92\x90\x3f\x00\x00\x80\x3a\x00", 10) && // Terminated site path
           !memcmp(base + 0x1a1cd70, "\x48\x8b\x81\x70\x1d\x00\x00\x48\x05\xa0\x00\x00\x00\xc3", 14) && // Format 2 engine
           !memcmp(base + 0x1a3c020, "\x48\x8b\x81\x60\x10\x00\x00\xc3", 8) && // Hooklift spec
           !memcmp(base + 0x5b0b54, "\x0f\xb6\x05\x65\xe8\x88\x01", 7) && // Board guard
           !memcmp(base + 0x5b0b89, "\x48\x8b\x05\x50\xe8\x88\x01\x48\x89\x07\x48\x8b\x05\x4e\xe8\x88\x01", 17) && // Board rows and count
           !memcmp(base + 0x5b1040, "\x48\xc1\xe0\x05", 4) && // Board stride
           !memcmp(base + 0x1a354a4, "\x4c\x8b\x41\x08\x4c\x39\xc2\x73\x11", 9) && // Machine index bounded by count
           !memcmp(base + 0xf88d80, "\x4c\x8b\x87\x28\x18\x01\x00\x4c\x8b\x97\x20\x18\x01\x00\x4c\x89", 16) && // Machine count and pointer
           !memcmp(base + 0xe2226, "\x48\x8b\x30\x48\x8b\x40\x08\x48\x8d\x04\xc0\x48\x8d\x3c\xc6", 15) && // Catalogue count and stride
           !memcmp(base + 0xe53633, "\x48\x81\xc3\x00\x06\x00\x00", 7) && // Edit stride
           !memcmp(base + 0x18f32fe, "\x48\x8d\x0c\x40\x48\xc1\xe1\x09\x48\x03\x0b\xe8\xe2\xc8\xdf\xfe\x48\x83\x43\x08", 20) && // Append one counted edit
           !memcmp(base + 0xf4b543, "\x48\x05\x80\x04\x00\x00", 6) && // Rock stride
           !memcmp(base + 0xd27a62, "\x48\x81\xee\x20\x04\x00\x00", 7); // Chain stride
}
