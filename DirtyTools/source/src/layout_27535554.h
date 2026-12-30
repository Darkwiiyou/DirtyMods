// Check the fields against the same instructions in the running game and
// in the offline verifier. The two terrain operands include the session base.
bool Matches27535554(const game::Build& b, uintptr_t image, uintptr_t pointerBase) {
    const auto* base = reinterpret_cast<const unsigned char*>(image);
    struct Field { const char* name; uintptr_t operand, expected; unsigned width; };
    const Field fields[] = {
        {"material_stride", 0x72CF82, b.material_stride, 4},
        {"drive.definition", 0x1BD0103, b.formatDrive.definition, 4},
        {"drive.engine", 0x1BD0109, b.formatDrive.engine, 4},
        {"drive.hydro", 0x212140, b.formatDrive.hydro, 4},
        {"drive.wheels", 0x21214F, b.formatDrive.wheels, 4},
        {"drive.pull", 0x3EACDB, b.formatDrive.pull, 1},
        {"drive.power", 0x3EACCA, b.formatDrive.power, 1},
        {"drive.speed", 0x373808, b.formatDrive.speed, 1},
        {"drive.brakeRise", 0x3EB57D, b.formatDrive.brakeRise, 4},
        {"hooklift.definition", 0x1BE9E03, b.hooklift.definition, 4},
        {"hooklift.torque", 0x3D8579, b.hooklift.torque, 1},
        {"hooklift.steering", 0x36BD37, b.hooklift.steering, 4},
        {"hooklift.brake", 0x3D8636, b.hooklift.brake, 1},
        {"hooklift.speed", 0x3D8276, b.hooklift.speed, 1},
        {"loop_session", 0x969DB7, b.loop_session, 4},
        {"loop_view", 0x96BB47, b.loop_view, 4},
        {"map_blocks", 0xD19D07, b.map_blocks, 4},
        {"crew_pay", 0xFDA15D, b.crew_pay, 4},
        {"respawn_fee", 0xD5AA26, b.respawn_fee, 4},
        {"materials", 0x1007AF2, b.materials, 4},
        {"ground", 0xD19C98, b.ground, 4},
        {"block_m", 0xD19D0F, b.block_m, 4},
        {"weather", 0xD3B05C, b.weather, 4},
        {"blast", 0xFBADB8, b.blast, 4},
        {"site_path", 0x1168D64, b.site_path, 4},
        {"balance", 0xD5AA3C, b.balance, 4},
        {"total_sales", 0xFAA35D, b.total_sales, 4},
        {"recovery_paid", 0xD5AA5B, b.recovery_paid, 4},
        {"recovery_list", 0xD5AA73, b.recovery_list, 4},
        {"belt", 0xD25C01, b.belt, 4},
        {"walker_base", 0x1BE1195, b.walker_base, 4},
        {"machines", 0x1BE11A4, b.machines, 4},
        {"classes", 0x1BE1053, b.classes, 4},
        {"loadout_trucks", 0x1007B78, b.loadout_trucks, 4},
        {"loadout", 0xFBAE8D, b.loadout, 4},
        {"controlled", 0xFA57F4, b.controlled, 4},
        {"local_player", 0xFA5DFA, b.local_player, 4},
        {"owners", 0xFA5DF4, b.owners, 4},
        {"roster", 0x10BBFE9, b.roster, 4},
        {"networked", 0xD52C70, b.networked, 4},
        {"guest", 0xD5AA17, b.guest, 4},
        {"tally", 0x126E531, b.tally, 4},
        {"snow_thaw", 0xFBCF9B, b.snow_thaw, 4},
        {"look", 0x9F6628, b.look, 4},
        {"trees", 0x1218FEA, b.trees, 4},
        {"emitted_ledger", 0x1112C9B, b.emitted_ledger, 4},
        {"rocks", 0x106FB0A, b.rocks, 4},
        {"physics", 0x1219049, b.physics, 4},
        {"rock_queue", 0xDA0829, b.rock_queue, 4},
        {"body_chains", 0xE40682, b.body_chains, 4},
        {"body_belt", 0x10122F4, b.body_belt, 4},
        {"creative_species", 0x1276769, b.creative_species, 4},
        {"creative_schedule", 0xFAD21B, b.creative_schedule, 4},
        {"creative_pipe_configs", 0xF51114, b.creative_pipe_configs, 4},
        {"creative_pipe_config_ready", 0xF51102, b.creative_pipe_config_ready, 4},
        {"creative_pipe_config_stride", 0xF5110C, b.creative_pipe_config_stride, 4},
        {"creative_pipe_dimensions", 0x4D493A, b.creative_pipe_dimensions, 4},
        {"creative_pipe_body", 0x4D4A0D, b.creative_pipe_body, 4},
        {"creative_pipe_pose", 0x4D4AB0, b.creative_pipe_pose, 4},
        {"creative_tick", 0xD52CE2, b.creative_tick, 4},
        {"creative_rebuild", 0x103382D, b.creative_rebuild, 4},
        {"creative_busy", 0x1033836, b.creative_busy, 4},
        {"w_pos", 0x60082D, b.w_pos, 4},
        {"w_vel", 0x600805, b.w_vel, 4},
        {"w_yaw", 0x6009E3, b.w_yaw, 4},
        {"w_seat", 0x5FD7F8, b.w_seat, 4},
        {"w_config", 0x5FD926, b.w_config, 4},
        {"chain_cap", 0x65FDBA, b.chain_cap, 4},
        {"chain_snap", 0x65FE35, b.chain_snap, 4},
        {"bike_tuning", 0x2C1E25, b.bike_tuning, 4},
        {"bike_crash", 0x2C28F4, b.bike_crash, 4},
        {"bike_hold", 0x2C6DBC, b.bike_hold, 4},
        {"bike_row", 0x2C1EE2, b.bike_row, 4},
        {"terrain.width", 0x8F9FC3, b.terrain.width, 4},
        {"terrain.depth", 0xD19C79, b.ground + b.terrain.depth, 4},
        {"terrain.blocks_per_row", 0x8F9FCD, b.terrain.blocks_per_row, 4},
        {"terrain.origin", 0xD19C61, b.ground + b.terrain.origin, 4},
        {"terrain.base_cells", 0x8FA05A, b.terrain.base_cells, 4},
        {"terrain.levels", 0x914A12, b.terrain.levels, 4},
        {"terrain.voxel_pool", 0x914A2E, b.terrain.voxel_pool, 4},
        {"grade_sticks", 0xD2B4F6, b.grade_sticks, 4},
        {"push.force_n", 0x65ece4, b.push_force, 1},
        {"foot_controls[0]", 0x65EC4C, b.foot_controls[0], 1},
        {"foot_controls[1]", 0x65EC72, b.foot_controls[1], 1},
        {"foot_controls[2]", 0x65ECD1, b.foot_controls[2], 1},
        {"foot_controls[3]", 0x660BA9, b.foot_controls[3], 4},
        {"foot_controls[4]", 0x65FA55, b.foot_controls[4], 4},
        {"foot_controls[5]", 0x65FA6B, b.foot_controls[5], 4},
    };
    for (const auto& f : fields) {
        uint32_t actual = 0;
        memcpy(&actual, base + f.operand, f.width);
        if (actual != f.expected) {
            Log("staging3 field mismatch: %s", f.name);
            return false;
        }
    }
    auto method = [&](uintptr_t table, unsigned slot, uintptr_t rva) {
        uintptr_t target;
        memcpy(&target, base + table + sizeof(target) * slot, sizeof(target));
        return target == pointerBase + rva;
    };
    return method(0x1F41F30, b.position_slot, 0x1BE01D0) &&
           method(b.formatDrive.table, b.position_slot, 0x1BD0400) &&
           method(b.formatDrive.table, 5, 0x1BD0100) &&
           method(b.hooklift.table, 5, 0x1BE9E00) &&
           method(0x1F40990, b.creative_pipe_slot, b.creative_pipe_setter.rva) &&
           !memcmp(base + 0x1BD0100, "\x48\x8b\x81\x70\x1d\x00\x00\x48\x05\xa0\x00\x00\x00\xc3", 14) && // Format 2 engine
           !memcmp(base + 0x1BE9E00, "\x48\x8b\x81\x50\x10\x00\x00\xc3", 8) && // Hooklift spec
           !memcmp(base + 0x583804, "\x0f\xb6\x05\xb5\x1a\xb1\x01", 7) && // Board guard
           !memcmp(base + 0x583849, "\x48\x8b\x05\x90\x1a\xb1\x01\x48\x89\x07\x48\x8b\x05\x8e\x1a\xb1\x01", 17) && // Board rows and count
           !memcmp(base + 0x583D91, "\x48\xc1\xe0\x05", 4) && // Board stride
           !memcmp(base + 0x1BE3D04, "\x4c\x8b\x41\x08\x4c\x39\xc2\x73\x11", 9) && // Machine index bounded by count
           !memcmp(base + 0x10B3813, "\x4d\x8b\x84\x24\x68\x57\x01\x00\x4d\x8b\x94\x24\x60\x57\x01\x00", 16) && // Machine count and pointer
           !memcmp(base + 0xEF1F6, "\x48\x8b\x30\x48\x8b\x40\x08\x48\x8d\x04\xc0\x48\x8d\x3c\xc6", 15) && // Catalogue count and stride
           !memcmp(base + 0xFADB3A, "\x48\x81\xc6\xa0\x08\x00\x00", 7) && // Edit stride
           !memcmp(base + 0x1A690FE, "\x48\x69\xc9\xa0\x08\x00\x00\x48\x03\x0b\xe8\xb3\xb0\x15\x00\x48\x83\x43\x08\x01", 20) && // Append one counted edit
           !memcmp(base + 0x106FB27, "\x48\x05\x80\x04\x00\x00", 6) && // Rock stride
           !memcmp(base + 0xE40672, "\x48\x81\xee\x20\x04\x00\x00", 7); // Chain stride
}
