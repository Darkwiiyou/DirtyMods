// Check the fields against the same instructions in the running game and
// in the offline verifier. The two terrain operands include the session base.
bool Matches27489676(const game::Build& b, uintptr_t image, uintptr_t pointerBase) {
    const auto* base = reinterpret_cast<const unsigned char*>(image);
    struct Field { const char* name; uintptr_t operand, expected; unsigned width; };
    const Field fields[] = {
        {"material_stride", 0x713828, b.material_stride, 4},
        {"drive.definition", 0x1BA0743, b.formatDrive.definition, 4},
        {"drive.engine", 0x1BA0749, b.formatDrive.engine, 4},
        {"drive.hydro", 0x1F8375, b.formatDrive.hydro, 4},
        {"drive.wheels", 0x1F8382, b.formatDrive.wheels, 4},
        {"drive.pull", 0x3C802B, b.formatDrive.pull, 1},
        {"drive.power", 0x3C801A, b.formatDrive.power, 1},
        {"drive.speed", 0x3505FA, b.formatDrive.speed, 1},
        {"drive.brakeRise", 0x3C88BD, b.formatDrive.brakeRise, 4},
        {"hooklift.definition", 0x1BB8FF3, b.hooklift.definition, 4},
        {"hooklift.torque", 0x3B67EA, b.hooklift.torque, 1},
        {"hooklift.steering", 0x345C57, b.hooklift.steering, 4},
        {"hooklift.brake", 0x3B68B7, b.hooklift.brake, 1},
        {"hooklift.speed", 0x3B64B0, b.hooklift.speed, 1},
        {"loop_session", 0x9852B7, b.loop_session, 4},
        {"loop_view", 0x985AD7, b.loop_view, 4},
        {"map_blocks", 0xD42897, b.map_blocks, 4},
        {"crew_pay", 0x10277C2, b.crew_pay, 4},
        {"respawn_fee", 0x1027A5B, b.respawn_fee, 4},
        {"materials", 0x104F5B6, b.materials, 4},
        {"ground", 0xD42828, b.ground, 4},
        {"block_m", 0xD4289F, b.block_m, 4},
        {"weather", 0xD5DA8C, b.weather, 4},
        {"blast", 0x1028CD4, b.blast, 4},
        {"site_path", 0x1137F02, b.site_path, 4},
        {"balance", 0xD80FED, b.balance, 4},
        {"total_sales", 0xFEA57C, b.total_sales, 4},
        {"recovery_paid", 0xD80FF9, b.recovery_paid, 4},
        {"recovery_list", 0xD81083, b.recovery_list, 4},
        {"belt", 0xD50CCE, b.belt, 4},
        {"walker_base", 0xFEFD23, b.walker_base, 4},
        {"machines", 0xFE4936, b.machines, 4},
        {"classes", 0xFEED29, b.classes, 4},
        {"loadout_trucks", 0x104F66A, b.loadout_trucks, 4},
        {"loadout", 0x105220F, b.loadout, 4},
        {"controlled", 0xFE4AE1, b.controlled, 4},
        {"local_player", 0xFE511A, b.local_player, 4},
        {"owners", 0xFE5114, b.owners, 4},
        {"roster", 0x110984C, b.roster, 4},
        {"networked", 0xD70B30, b.networked, 4},
        {"guest", 0x104FD1B, b.guest, 4},
        {"tally", 0x12D7CF1, b.tally, 4},
        {"snow_thaw", 0xD879B1, b.snow_thaw, 4},
        {"look", 0xA09D26, b.look, 4},
        {"trees", 0x128176A, b.trees, 4},
        {"emitted_ledger", 0x116DDAB, b.emitted_ledger, 4},
        {"rocks", 0x10BFA53, b.rocks, 4},
        {"physics", 0xFE4B3A, b.physics, 4},
        {"rock_queue", 0xDCE419, b.rock_queue, 4},
        {"body_chains", 0xE650C0, b.body_chains, 4},
        {"body_belt", 0x1059C14, b.body_belt, 4},
        {"creative_species", 0x12A3241, b.creative_species, 4},
        {"creative_schedule", 0xFEE743, b.creative_schedule, 4},
        {"creative_pipe_configs", 0xF910A4, b.creative_pipe_configs, 4},
        {"creative_pipe_config_ready", 0xF91092, b.creative_pipe_config_ready, 4},
        {"creative_pipe_config_stride", 0xF9109C, b.creative_pipe_config_stride, 4},
        {"creative_pipe_dimensions", 0x4A8D7A, b.creative_pipe_dimensions, 4},
        {"creative_pipe_body", 0x4A8E4D, b.creative_pipe_body, 4},
        {"creative_pipe_pose", 0x4A8EF0, b.creative_pipe_pose, 4},
        {"creative_tick", 0xD70BA2, b.creative_tick, 4},
        {"creative_rebuild", 0xAA4106, b.creative_rebuild, 4},
        {"creative_busy", 0xAA411E, b.creative_busy, 4},
        {"w_pos", 0x5D5DD9, b.w_pos, 4},
        {"w_vel", 0x5D5DB0, b.w_vel, 4},
        {"w_yaw", 0x5D5F7D, b.w_yaw, 4},
        {"w_seat", 0x5D3C96, b.w_seat, 4},
        {"w_config", 0x5D3E02, b.w_config, 4},
        {"chain_cap", 0x636657, b.chain_cap, 4},
        {"chain_snap", 0x6366D5, b.chain_snap, 4},
        {"bike_tuning", 0x29DE95, b.bike_tuning, 4},
        {"bike_crash", 0x29E970, b.bike_crash, 4},
        {"bike_hold", 0x2A2E4C, b.bike_hold, 4},
        {"bike_row", 0x29DF52, b.bike_row, 4},
        {"terrain.width", 0x9045C3, b.terrain.width, 4},
        {"terrain.depth", 0xD42809, b.ground + b.terrain.depth, 4},
        {"terrain.blocks_per_row", 0x9045CD, b.terrain.blocks_per_row, 4},
        {"terrain.origin", 0xD427F1, b.ground + b.terrain.origin, 4},
        {"terrain.base_cells", 0x90465A, b.terrain.base_cells, 4},
        {"terrain.levels", 0x91E480, b.terrain.levels, 4},
        {"terrain.voxel_pool", 0x91E4C0, b.terrain.voxel_pool, 4},
        {"grade_sticks", 0xD54CB6, b.grade_sticks, 4},
        {"foot_controls[0]", 0x6354C5, b.foot_controls[0], 1},
        {"foot_controls[1]", 0x6354EB, b.foot_controls[1], 1},
        {"foot_controls[2]", 0x63554A, b.foot_controls[2], 1},
        {"foot_controls[3]", 0x637471, b.foot_controls[3], 4},
        {"foot_controls[4]", 0x6362E9, b.foot_controls[4], 4},
        {"foot_controls[5]", 0x6362FF, b.foot_controls[5], 4},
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
    return method(0x1F41D00, b.position_slot, 0x1BB09C0) &&
           method(b.formatDrive.table, b.position_slot, 0x1BA0A40) &&
           method(b.formatDrive.table, 5, 0x1BA0740) &&
           method(b.hooklift.table, 5, 0x1BB8FF0) &&
           !memcmp(base + 0x1BA0740, "\x48\x8b\x81\x30\x1b\x00\x00\x48\x05\xa0\x00\x00\x00\xc3", 14) &&
           !memcmp(base + 0x1BB8FF0, "\x48\x8b\x81\x30\x10\x00\x00\xc3", 8) &&
           method(0x1F40780, b.creative_pipe_slot, b.creative_pipe_setter.rva) &&
           !memcmp(base + 0x55AE8B, "\x0f\xb6\x05\x2e\x64\xb3\x01", 7) && // Board guard
           !memcmp(base + 0x55AEC8, "\x48\x8b\x15\x11\x64\xb3\x01", 7) && // Board rows
           !memcmp(base + 0x55AEEC, "\x48\xc1\xf8\x05", 4) && // 32-byte board rows
           !memcmp(base + 0xFEEE7A, "\x48\x81\xc6\xa0\x08\x00\x00", 7) && // Scheduled edit stride
           !memcmp(base + 0xE650EB, "\x48\x81\xee\x20\x04\x00\x00", 7); // Chain stride
}
