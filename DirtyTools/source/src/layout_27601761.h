// Check the fields against the same instructions in the running game and
// in the offline verifier. The two terrain operands include the session base.
bool Matches27601761(const game::Build& b, uintptr_t image, uintptr_t pointerBase) {
    const auto* base = reinterpret_cast<const unsigned char*>(image);
    struct Field { const char* name; uintptr_t operand, expected; unsigned width; };
    const Field fields[] = {
        {"material_stride", 0x71cc02, b.material_stride, 4},
        {"drive.definition", 0x1b42ab3, b.formatDrive.definition, 4},
        {"drive.engine", 0x1b42ab9, b.formatDrive.engine, 4},
        {"drive.hydro", 0x2075ec, b.formatDrive.hydro, 4},
        {"drive.wheels", 0x2075f9, b.formatDrive.wheels, 4},
        {"drive.pull", 0x3fe63e, b.formatDrive.pull, 4},
        {"drive.power", 0x3fe62a, b.formatDrive.power, 4},
        {"drive.speed", 0x37d94b, b.formatDrive.speed, 4},
        {"drive.brakeRise", 0x3feea0, b.formatDrive.brakeRise, 4},
        {"hooklift.definition", 0x1b5dd93, b.hooklift.definition, 4},
        {"hooklift.torque", 0x3e9624, b.hooklift.torque, 4},
        {"hooklift.steering", 0x3771b7, b.hooklift.steering, 4},
        {"hooklift.brake", 0x3e992f, b.hooklift.brake, 1},
        {"hooklift.speed", 0x3e953c, b.hooklift.speed, 1},
        {"loop_session", 0x948907, b.loop_session, 4},
        {"loop_view", 0x94a695, b.loop_view, 4},
        {"map_blocks", 0xcaaef7, b.map_blocks, 4},
        {"crew_pay", 0xf5de4b, b.crew_pay, 4},
        {"respawn_fee", 0xcf7026, b.respawn_fee, 4},
        {"materials", 0xf8a522, b.materials, 4},
        {"ground", 0xcaae88, b.ground, 4},
        {"block_m", 0xcaaeff, b.block_m, 4},
        {"weather", 0xcce6ce, b.weather, 4},
        {"blast", 0xf3e0be, b.blast, 4},
        {"site_path", 0x10f8faa, b.site_path, 4},
        {"balance", 0xcf703c, b.balance, 4},
        {"total_sales", 0xf2d40d, b.total_sales, 4},
        {"recovery_paid", 0xcf705b, b.recovery_paid, 4},
        {"recovery_list", 0xcf7073, b.recovery_list, 4},
        {"belt", 0xcb7341, b.belt, 4},
        {"walker_base", 0x1b54cf5, b.walker_base, 4},
        {"machines", 0x1b54d04, b.machines, 4},
        {"classes", 0x1b54bb3, b.classes, 4},
        {"loadout_trucks", 0xf8a5a8, b.loadout_trucks, 4},
        {"loadout", 0xf3e1a0, b.loadout, 4},
        {"controlled", 0xf287b1, b.controlled, 4},
        {"local_player", 0xf28b1a, b.local_player, 4},
        {"owners", 0xf28b14, b.owners, 4},
        {"roster", 0x1042f29, b.roster, 4},
        {"networked", 0xce7880, b.networked, 4},
        {"guest", 0xcf7017, b.guest, 4},
        {"tally", 0x11f7bb1, b.tally, 4},
        {"snow_thaw", 0xf40231, b.snow_thaw, 4},
        {"look", 0x9ba5e8, b.look, 4},
        {"trees", 0x11a537e, b.trees, 4},
        {"emitted_ledger", 0x109b51b, b.emitted_ledger, 4},
        {"rocks", 0xff118a, b.rocks, 4},
        {"physics", 0x11a5449, b.physics, 4},
        {"rock_queue", 0xd3b4e9, b.rock_queue, 4},
        {"body_chains", 0xdcf172, b.body_chains, 4},
        {"body_belt", 0xf94c1c, b.body_belt, 4},
        {"creative_species", 0x11ff3fd, b.creative_species, 4},
        {"creative_schedule", 0xf307b7, b.creative_schedule, 4},
        {"creative_pipe_configs", 0xed1f94, b.creative_pipe_configs, 4},
        {"creative_pipe_config_ready", 0xed1f82, b.creative_pipe_config_ready, 4},
        {"creative_pipe_config_stride", 0xed1f8c, b.creative_pipe_config_stride, 4},
        {"creative_pipe_dimensions", 0x4dfcaa, b.creative_pipe_dimensions, 4},
        {"creative_pipe_body", 0x4dfd74, b.creative_pipe_body, 4},
        {"creative_pipe_pose", 0x4dfe33, b.creative_pipe_pose, 4},
        {"creative_tick", 0xce78f2, b.creative_tick, 4},
        {"creative_rebuild", 0xfb612d, b.creative_rebuild, 4},
        {"creative_busy", 0xfb6136, b.creative_busy, 4},
        {"w_pos", 0x5f365a, b.w_pos, 4},
        {"w_vel", 0x5f3649, b.w_vel, 4},
        {"w_yaw", 0x5f37f5, b.w_yaw, 4},
        {"w_seat", 0x5f0885, b.w_seat, 4},
        {"w_config", 0x5f09d2, b.w_config, 4},
        {"chain_cap", 0x64ec96, b.chain_cap, 4},
        {"chain_snap", 0x64ece4, b.chain_snap, 4},
        {"bike_tuning", 0x2e386c, b.bike_tuning, 4},
        {"bike_crash", 0x2e4642, b.bike_crash, 4},
        {"bike_hold", 0x2e8188, b.bike_hold, 4},
        {"bike_power", 0x2cce19, b.bike_power, 4},
        {"bike_row", 0x2e398a, b.bike_row, 4},
        {"terrain.width", 0x8d5b83, b.terrain.width, 4},
        {"terrain.depth", 0xcaae69, b.ground + b.terrain.depth, 4},
        {"terrain.blocks_per_row", 0x8d5b8d, b.terrain.blocks_per_row, 4},
        {"terrain.origin", 0xcaae51, b.ground + b.terrain.origin, 4},
        {"terrain.base_cells", 0x8d5c1a, b.terrain.base_cells, 4},
        {"terrain.levels", 0x8f05d2, b.terrain.levels, 4},
        {"terrain.voxel_pool", 0x8f05ee, b.terrain.voxel_pool, 4},
        {"grade_sticks", 0xcbde56, b.grade_sticks, 4},
        {"foot_controls[0]", 0x64daf8, b.foot_controls[0], 1},
        {"foot_controls[1]", 0x64db1e, b.foot_controls[1], 1},
        {"foot_controls[2]", 0x64db7d, b.foot_controls[2], 1},
        {"foot_controls[3]", 0x64f9fb, b.foot_controls[3], 4},
        {"foot_controls[4]", 0x64e930, b.foot_controls[4], 4},
        {"foot_controls[5]", 0x64e946, b.foot_controls[5], 4},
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
    // Adjacent avatar fields have identical instruction shapes. Verify the key
    // passed to the config reader as well as its destination displacement.
    auto namedField = [&](uintptr_t instruction, const char* key) {
        if (memcmp(base + instruction, "\x48\x8d\x15", 3)) return false;
        int32_t displacement;
        memcpy(&displacement,base+instruction+3,sizeof displacement);
        const auto text = int64_t(instruction) + 7 + displacement;
        const auto bytes = strlen(key) + 1;
        return text >= 0 && uint64_t(text) + bytes <= 0x2227000 && !memcmp(base+text,key,bytes);
    };
    return namedField(0x2cce2d, "power") &&
           namedField(0x64daf9, "walk.speed") &&
           namedField(0x64db1f, "walk.run") &&
           namedField(0x64db7e, "walk.jump_speed") &&
           namedField(0x64f9ff, "swim.speed") &&
           namedField(0x64e934, "rock_carry.max_kg") &&
           namedField(0x64e94a, "rock_carry.reach_m") &&
           method(0x1e69a80, b.position_slot, 0x1b53830) &&
           method(b.formatDrive.table, b.position_slot, 0x1b42db0) &&
           method(b.formatDrive.table, 5, 0x1b42ab0) &&
           method(b.hooklift.table, 5, 0x1b5dd90) &&
           method(0x1e68420, b.creative_pipe_slot, b.creative_pipe_setter.rva) &&
           !memcmp(base + 0x1005c53, "\xe8\xc8\x70\x4b\xff", 5) && // Rock placement reads a world pose
           !memcmp(base + 0x11fddc0, "\x4f\x8d\x64\x6d\x00\x49\xc1\xe4\x08\x4c\x03\xa3\xa0\xf0\x00\x00\x41\x80\xbc\x24\x00\x01\x00\x00\x00", 25) && // Tree stride, standing flag and physics owner
           !memcmp(base + 0x11a537b, "\x48\x8b\xb1\xa0\xf0\x00\x00\x48\x8d\x3c\x52\x45\x0f\xb6\xc0\x48\x8d\x44\x24\x40\x48\x89\xcb\x48\xc1\xe7\x08", 27) && // Tree removal index
           !memcmp(base + 0xe89326, "\xc4\xc1\x7a\x10\x52\x38\xc4\xc1\x7a\x10\x5a\x3c", 12) && // Edit coordinates
           !memcmp(base + 0xe5ae53, "\x48\x8b\x9e\xb0\x00\x00\x00\x80\x3b\x00\x0f\x84\x35\x01\x00\x00\xc5\xfa\x10\x8e", 20) && // Borrowed species and scale
           !memcmp(base + 0xe8bd20, "\x41\x80\xba\xdc\x03\x00\x00\x00\x0f\x85\xe6\xe5\xff\xff\x41\x83\xba\x80\x02\x00\x00\x00", 22) && // Rock orientation and seed
           !memcmp(base + 0x76f1b2, "\xc5\xfa\x10\x95\xc0\x04\x00\x00\xc5\xf8\x57\xc0\xc5\xfa\x10\x9d\xc4\x04\x00\x00", 20) && // Rock sink range
           !memcmp(base + 0x7738ac, "\xc5\xfa\x10\x95\xc4\x03\x00\x00\x48\x8d\x15\xc2\x8e\x58\x01\x48\x89\xf1\xe8\x0d\x07\xfe\xff\x8b\x85\xe8\x03\x00\x00", 29) && // Height, variant and rotation
           b.class_id_cstr &&
           !memcmp(base + 0xce71a7, "\x49\x8b\x81\xc8\x35\x01\x00\x4a\x8b\x04\xd8\x48\x8b\x00", 14) && // Placement class pointer
           !memcmp(base + 0xce75ea, "\xe8\x21\xfa\xff\xff\x48\x89\xc1\x48\x89\xc5\xe8\xa6\x5a\xc7\x00", 16) && // Class getter result passed to strlen
           !memcmp(base + 0x104adb5, "\x48\x8b\x92\x48\x55\x00\x00\x80\x3a\x00", 10) && // Terminated site path
           !memcmp(base + 0x1b42ab0, "\x48\x8b\x81\x70\x1d\x00\x00\x48\x05\xa0\x00\x00\x00\xc3", 14) && // Format 2 engine
           !memcmp(base + 0x1b5dd90, "\x48\x8b\x81\x68\x10\x00\x00\xc3", 8) && // Hooklift spec
           !memcmp(base + 0x58b7d4, "\x0f\xb6\x05\xa5\xab\xa2\x01", 7) && // Board guard
           !memcmp(base + 0x58b819, "\x48\x8b\x05\x80\xab\xa2\x01\x48\x89\x07\x48\x8b\x05\x7e\xab\xa2\x01", 17) && // Board rows and count
           !memcmp(base + 0x58bd61, "\x48\xc1\xe0\x05", 4) && // Board stride
           !memcmp(base + 0x1b577d4, "\x4c\x8b\x41\x08\x4c\x39\xc2\x73\x11", 9) && // Machine index bounded by count
           !memcmp(base + 0x103a823, "\x4d\x8b\x84\x24\xb8\x35\x01\x00\x4d\x8b\x94\x24\xb0\x35\x01\x00", 16) && // Machine count and pointer
           !memcmp(base + 0xe5ab6, "\x48\x8b\x30\x48\x8b\x40\x08\x48\x8d\x04\xc0\x48\x8d\x3c\xc6", 15) && // Catalogue count and stride
           !memcmp(base + 0xf3191a, "\x48\x81\xc6\x00\x06\x00\x00", 7) && // Edit stride
           !memcmp(base + 0x19e42ee, "\x48\x8d\x0c\x40\x48\xc1\xe1\x09\x48\x03\x0b\xe8\x02\x27\x15\x00\x48\x83\x43\x08", 20) && // Append one counted edit
           !memcmp(base + 0xff11a7, "\x48\x05\x80\x04\x00\x00", 6) && // Rock stride
           !memcmp(base + 0xdcf162, "\x48\x81\xee\x20\x04\x00\x00", 7); // Chain stride
}
