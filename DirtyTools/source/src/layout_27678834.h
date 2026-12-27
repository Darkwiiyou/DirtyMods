// Check the fields against the same instructions in the running game and
// in the offline verifier. The two terrain operands include the session base.
bool Matches27678834(const game::Build& b, uintptr_t image, uintptr_t pointerBase) {
    const auto* base = reinterpret_cast<const unsigned char*>(image);
    struct Field { const char* name; uintptr_t operand, expected; unsigned width; };
    const Field fields[] = {
        {"balance owner", 0xd6d37b, b.balance >> 32, 4},
        {"loadout_trucks owner", 0xf66dbe, b.loadout_trucks >> 32, 4},
        {"grade_sticks owner", 0xcbbf10, b.grade_sticks >> 32, 4},
        {"rain owner", 0x120d764, b.rain >> 32, 4},
        {"material_stride", 0x73b882, b.material_stride, 4},
        {"drive.definition", 0x1b4fcb3, b.formatDrive.definition, 4},
        {"drive.engine", 0x1b4fcb9, b.formatDrive.engine, 4},
        {"drive.hydro", 0x20e6fc, b.formatDrive.hydro, 4},
        {"drive.wheels", 0x20e709, b.formatDrive.wheels, 4},
        {"drive.pull", 0x40e6be, b.formatDrive.pull, 4},
        {"drive.power", 0x40e6aa, b.formatDrive.power, 4},
        {"drive.speed", 0x38bfcb, b.formatDrive.speed, 4},
        {"drive.brakeRise", 0x40ef20, b.formatDrive.brakeRise, 4},
        {"hooklift.definition", 0x1b6abc3, b.hooklift.definition, 4},
        {"hooklift.torque", 0x3f8d24, b.hooklift.torque, 4},
        {"hooklift.steering", 0x381b1c, b.hooklift.steering, 4},
        {"hooklift.brake", 0x3f902f, b.hooklift.brake, 1},
        {"hooklift.speed", 0x3f8c3c, b.hooklift.speed, 1},
        {"loop_session", 0x954f17, b.loop_session, 4},
        {"loop_view", 0x95587f, b.loop_view, 4},
        {"map_blocks", 0xcae547, b.map_blocks, 4},
        {"crew_pay", 0xf05f24, b.crew_pay, 4},
        {"respawn_fee", 0xd6d366, b.respawn_fee, 4},
        {"materials", 0xf66e08, b.materials, 4},
        {"ground", 0xcae4d8, b.ground, 4},
        {"block_m", 0xcae54f, b.block_m, 4},
        {"weather", 0xcc40f3, b.weather >> 32, 4},
        {"blast", 0xf13d46, b.blast, 4},
        {"site_path", 0x111ca1b, b.site_path, 4},
        {"balance", 0xd6d388, uint32_t(b.balance), 1},
        {"total_sales", 0xf62f5b, uint32_t(b.total_sales), 4},
        {"recovery_paid", 0xd6d39f, uint32_t(b.recovery_paid), 4},
        {"recovery_list", 0xd6d3b8, uint32_t(b.recovery_list), 4},
        {"belt", 0xcb7ba7, b.belt, 4},
        {"walker_base", 0x1afc0d5, b.walker_base, 4},
        {"machines", 0x1afc0e4, b.machines, 4},
        {"classes", 0xcd6d2a, b.classes, 4},
        {"loadout_trucks", 0xf66e9a, uint32_t(b.loadout_trucks), 1},
        {"loadout owner", 0xf13e26, b.loadout >> 32, 4},
        {"loadout", 0xf13e37, uint32_t(b.loadout), 4},
        {"controlled", 0xee87e1, b.controlled, 4},
        {"local_player", 0xee8b3a, b.local_player, 4},
        {"owners", 0xee8b34, b.owners, 4},
        {"roster", 0x1044be9, b.roster, 4},
        {"networked", 0xde474e, b.networked, 4},
        {"guest", 0xd6d357, b.guest, 4},
        {"tally", 0x1216a71, b.tally, 4},
        {"snow_thaw owner", 0xf1505a, b.snow_thaw >> 32, 4},
        {"snow_thaw", 0xf15ee5, uint32_t(b.snow_thaw), 1},
        {"look", 0x9c296b, b.look, 4},
        {"trees", 0x11d195e, b.trees, 4},
        {"emitted_ledger", 0x10afaf8, b.emitted_ledger, 4},
        {"rocks", 0xff4aea, b.rocks, 4},
        {"physics", 0x11d1a29, b.physics, 4},
        {"rock_queue", 0xd13626, b.rock_queue + 8, 4},
        {"body_chains", 0xd9f9ad, b.body_chains >> 32, 4},
        {"body_belt", 0xd75973, b.body_belt >> 32, 4},
        {"creative_species", 0x121dfbd, b.creative_species, 4},
        {"creative_schedule", 0xeef817, b.creative_schedule, 4},
        {"creative_pipe_configs", 0xebb4c4, b.creative_pipe_configs, 4},
        {"creative_pipe_config_ready", 0xebb4b2, b.creative_pipe_config_ready, 4},
        {"creative_pipe_config_stride", 0xebb4bc, b.creative_pipe_config_stride, 4},
        {"creative_pipe_dimensions", 0x4f0b6a, b.creative_pipe_dimensions, 4},
        {"creative_pipe_body", 0x4f0c34, b.creative_pipe_body, 4},
        {"creative_pipe_pose", 0x4f0cf3, b.creative_pipe_pose, 4},
        {"creative_tick", 0xde484f, b.creative_tick, 4},
        {"creative_rebuild", 0xfaca89, b.creative_rebuild, 4},
        {"creative_busy", 0xfaca9e, b.creative_busy, 4},
        {"w_pos", 0x607f9a, b.w_pos, 4},
        {"w_vel", 0x607f89, b.w_vel, 4},
        {"w_yaw", 0x608135, b.w_yaw, 4},
        {"w_seat", 0x6054c5, b.w_seat, 4},
        {"w_config", 0x605612, b.w_config, 4},
        {"chain_cap", 0x66316c, b.chain_cap, 4},
        {"chain_snap", 0x6631ba, b.chain_snap, 4},
        {"bike_tuning", 0x2ecc2c, b.bike_tuning, 4},
        {"bike_crash", 0x2eda78, b.bike_crash, 4},
        {"bike_hold", 0x2f15d0, b.bike_hold, 4},
        {"bike_power", 0x2d5bc2, b.bike_power, 4},
        {"bike_row", 0x2ecd4a, b.bike_row, 4},
        {"terrain.width", 0x8f4783, b.terrain.width, 4},
        {"terrain.depth", 0xcae4b9, b.ground + b.terrain.depth, 4},
        {"terrain.blocks_per_row", 0x8f478d, b.terrain.blocks_per_row, 4},
        {"terrain.origin", 0xcae4a1, b.ground + b.terrain.origin, 4},
        {"terrain.base_cells", 0x8f481a, b.terrain.base_cells, 4},
        {"terrain.levels", 0x90e6d2, b.terrain.levels, 4},
        {"terrain.voxel_pool", 0x90e6ee, b.terrain.voxel_pool, 4},
        {"grade_sticks", 0xcbbf3d, uint32_t(b.grade_sticks), 1},
        {"foot_controls[0]", 0x661fb8, b.foot_controls[0], 1},
        {"foot_controls[1]", 0x661fde, b.foot_controls[1], 1},
        {"foot_controls[2]", 0x66203d, b.foot_controls[2], 1},
        {"foot_controls[3]", 0x663ed1, b.foot_controls[3], 4},
        {"foot_controls[4]", 0x662e06, b.foot_controls[4], 4},
        {"foot_controls[5]", 0x662e1c, b.foot_controls[5], 4},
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
        return text >= 0 && uint64_t(text) + bytes <= 0x2235000 && !memcmp(base+text,key,bytes);
    };
    // Follow loadout.toml into its reader. The next config block is roads.toml.
    // The simulation step loads the state pointer before testing its mode byte.
    return b.indirect_simulation_mode &&
           !memcmp(base + 0xeee637, "\x48\x8b\x01\x80\x38\x00\x0f\x85", 8) &&
           !memcmp(base + 0xf13e23, "\x49\x8b\x86", 3) &&
           namedField(0xf13e2a, "loadout.toml") &&
           !memcmp(base + 0xf13e34, "\x48\x8d\x98", 3) &&
           !memcmp(base + 0xf13e40, "\x48\x89\xda\x48\x89\xf1\xe8\xd5\x8e\x7b\xff", 11) &&
           namedField(0x6ccd79, "cruise_mps") &&
           namedField(0x6ccdc3, "lat_accel") &&
           namedField(0x6ccddc, "brake_decel") &&
           namedField(0x6cce0e, "idle_s") &&
           namedField(0x6cce40, "settle_s") &&
           namedField(0x2d5bd6, "power") &&
           namedField(0x661fb9, "walk.speed") &&
           namedField(0x661fdf, "walk.run") &&
           namedField(0x66203e, "walk.jump_speed") &&
           namedField(0x663ed5, "swim.speed") &&
           namedField(0x662e0a, "rock_carry.max_kg") &&
           namedField(0x662e20, "rock_carry.reach_m") &&
           method(0x1e77730, b.position_slot, 0x1b60930) &&
           method(b.formatDrive.table, b.position_slot, 0x1b4ffb0) &&
           method(b.formatDrive.table, 5, 0x1b4fcb0) &&
           method(b.hooklift.table, 5, 0x1b6abc0) &&
           method(0x1e760d0, b.creative_pipe_slot, b.creative_pipe_setter.rva) &&
           !memcmp(base + 0x1009275, "\xe8\xe6\x48\x4c\xff", 5) && // Rock placement reads a world pose
           !memcmp(base + 0x121c980, "\x4f\x8d\x64\x6d\x00\x49\xc1\xe4\x08\x4c\x03\xa3\xf8\xd9\x00\x00\x41\x80\xbc\x24\x00\x01\x00\x00\x00", 25) && // Tree stride, standing flag and physics owner
           !memcmp(base + 0x11d195b, "\x48\x8b\xb1\xf8\xd9\x00\x00\x48\x8d\x3c\x52\x45\x0f\xb6\xc0\x48\x8d\x44\x24\x40\x48\x89\xcb\x48\xc1\xe7\x08", 27) && // Tree removal index
           !memcmp(base + 0xe749fb, "\xc5\xfa\x10\x53\x38\xc5\xfa\x10\x5b\x3c\xeb\x19", 12) && // Edit coordinates
           !memcmp(base + 0xe47093, "\x48\x8b\x9e\xb0\x00\x00\x00\x80\x3b\x00\x0f\x84\x35\x01\x00\x00\xc5\xfa\x10\x8e", 20) && // Borrowed species and scale
           !memcmp(base + 0xe778c7, "\x80\xbb\xdc\x03\x00\x00\x00\x0f\x85\x6a\xe6\xff\xff\x83\xbb\x80\x02\x00\x00\x00\x75\x1f", 22) && // Rock orientation and seed
           !memcmp(base + 0x78de32, "\xc5\xfa\x10\x95\xc0\x04\x00\x00\xc5\xf8\x57\xc0\xc5\xfa\x10\x9d\xc4\x04\x00\x00", 20) && // Rock sink range
           !memcmp(base + 0x79252c, "\xc5\xfa\x10\x95\xc4\x03\x00\x00\x48\x8d\x15\xe2\x7b\x57\x01\x48\x89\xf1\xe8\x0d\x07\xfe\xff\x8b\x85\xe8\x03\x00\x00", 29) && // Height, variant and rotation
           b.class_id_cstr &&
           !memcmp(base + 0xcd6d27, "\x49\x8b\x81\x08\x18\x01\x00\x4a\x8b\x04\xd8\x48\x8b\x00", 14) && // Placement class pointer
           !memcmp(base + 0xcd8085, "\xe8\x06\xeb\xff\xff\x48\x89\xc1\x48\x89\xc5\xe8\x0b\x41\xca\x00", 16) && // Class getter result passed to strlen
           !memcmp(base + 0x104b545, "\x48\x8b\x92\x50\x3f\x00\x00\x80\x3a\x00", 10) && // Terminated site path
           !memcmp(base + 0x1b4fcb0, "\x48\x8b\x81\x70\x1d\x00\x00\x48\x05\xa0\x00\x00\x00\xc3", 14) && // Format 2 engine
           !memcmp(base + 0x1b6abc0, "\x48\x8b\x81\x60\x10\x00\x00\xc3", 8) && // Hooklift spec
           !memcmp(base + 0x59d8d4, "\x0f\xb6\x05\xe5\x6a\xa2\x01", 7) && // Board guard
           !memcmp(base + 0x59d919, "\x48\x8b\x05\xc0\x6a\xa2\x01\x48\x89\x07\x48\x8b\x05\xbe\x6a\xa2\x01", 17) && // Board rows and count
           !memcmp(base + 0x59de61, "\x48\xc1\xe0\x05", 4) && // Board stride
           !memcmp(base + 0x1b645f4, "\x4c\x8b\x41\x08\x4c\x39\xc2\x73\x11", 9) && // Machine index bounded by count
           !memcmp(base + 0x103d4a3, "\x4d\x8b\x84\x24\xf8\x17\x01\x00\x4d\x8b\x94\x24\xf0\x17\x01\x00", 16) && // Machine count and pointer
           !memcmp(base + 0xe9ff6, "\x48\x8b\x30\x48\x8b\x40\x08\x48\x8d\x04\xc0\x48\x8d\x3c\xc6", 15) && // Catalogue count and stride
           !memcmp(base + 0xef07d2, "\x48\x81\xc6\x00\x06\x00\x00", 7) && // Edit stride
           !memcmp(base + 0x1a038ce, "\x48\x8d\x0c\x40\x48\xc1\xe1\x09\x48\x03\x0b\xe8\xa2\xfa\x13\x00\x48\x83\x43\x08", 20) && // Append one counted edit
           !memcmp(base + 0xff4b07, "\x48\x05\x80\x04\x00\x00", 6) && // Rock stride
           !memcmp(base + 0xd9f9f2, "\x48\x81\xee\x20\x04\x00\x00", 7); // Chain stride
}
