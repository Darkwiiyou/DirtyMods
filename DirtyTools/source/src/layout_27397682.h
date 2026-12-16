// Check the fields against the same instructions in the running game and
// in the offline verifier. The two terrain operands include the session base.
bool Matches27397682(const game::Build& b, uintptr_t image, uintptr_t pointerBase) {
    const auto* base = reinterpret_cast<const unsigned char*>(image);
    struct Field { const char* name; uintptr_t operand, expected; unsigned width; };
    const Field fields[] = {
        {"drive.definition", 0x1B66C63, b.formatDrive.definition, 4},
        {"drive.engine", 0x1B66C69, b.formatDrive.engine, 4},
        {"drive.hydro", 0x1EFE88, b.formatDrive.hydro, 4},
        {"drive.wheels", 0x1EFE95, b.formatDrive.wheels, 4},
        {"drive.pull", 0x3B472B, b.formatDrive.pull, 1},
        {"drive.power", 0x3B471A, b.formatDrive.power, 1},
        {"drive.speed", 0x33D1FA, b.formatDrive.speed, 1},
        {"drive.brakeRise", 0x3B4FBD, b.formatDrive.brakeRise, 1},
        {"hooklift.definition", 0x1B7F2B3, b.hooklift.definition, 4},
        {"hooklift.torque", 0x3A306A, b.hooklift.torque, 1},
        {"hooklift.steering", 0x3328D7, b.hooklift.steering, 4},
        {"hooklift.brake", 0x3A3137, b.hooklift.brake, 1},
        {"hooklift.speed", 0x3A2D30, b.hooklift.speed, 1},
        {"loop_session", 0x96C807, b.loop_session, 4},
        {"loop_view", 0x96CFCF, b.loop_view, 4},
        {"map_blocks", 0xD27057, b.map_blocks, 4},
        {"crew_pay", 0x1001E09, b.crew_pay, 4},
        {"respawn_fee", 0x1002097, b.respawn_fee, 4},
        {"materials", 0x1029AB6, b.materials, 4},
        {"ground", 0xD26FE8, b.ground, 4},
        {"block_m", 0xD2705F, b.block_m, 4},
        {"weather", 0xD42F8C, b.weather, 4},
        {"blast", 0x1003310, b.blast, 4},
        {"site_path", 0x1110C42, b.site_path, 4},
        {"balance", 0xD65D5D, b.balance, 4},
        {"total_sales", 0xFC52FC, b.total_sales, 4},
        {"recovery_paid", 0xD65D69, b.recovery_paid, 4},
        {"recovery_list", 0xD65DF3, b.recovery_list, 4},
        {"belt", 0xD3534E, b.belt, 4},
        {"walker_base", 0xFCAA93, b.walker_base, 4},
        {"machines", 0xFBF676, b.machines, 4},
        {"classes", 0xFC9AA9, b.classes, 4},
        {"loadout_trucks", 0x1029B6A, b.loadout_trucks, 4},
        {"loadout", 0x102C70F, b.loadout, 4},
        {"controlled", 0xFBF821, b.controlled, 4},
        {"local_player", 0xFBFE7A, b.local_player, 4},
        {"owners", 0xFBFE74, b.owners, 4},
        {"roster", 0x10E292C, b.roster, 4},
        {"networked", 0xD558AF, b.networked, 4},
        {"guest", 0x102A21B, b.guest, 4},
        {"tally", 0x12A76F1, b.tally, 4},
        {"snow_thaw", 0xD6C731, b.snow_thaw, 4},
        {"look", 0x9D9AC7, b.look, 4},
        {"trees", 0x125116A, b.trees, 4},
        {"emitted_ledger", 0x114C96B, b.emitted_ledger, 4},
        {"rocks", 0x1099AD3, b.rocks, 4},
        {"physics", 0xFBF87A, b.physics, 4},
        {"rock_queue", 0xDB30D9, b.rock_queue, 4},
        {"body_chains", 0xE43EA0, b.body_chains, 4},
        {"body_belt", 0x1034114, b.body_belt, 4},
        {"creative_species", 0x1272C41, b.creative_species, 4},
        {"creative_schedule", 0xFC94C3, b.creative_schedule, 4},
        {"creative_pipe_configs", 0xF6E424, b.creative_pipe_configs, 4},
        {"creative_pipe_config_ready", 0xF6E412, b.creative_pipe_config_ready, 4},
        {"creative_pipe_config_stride", 0xF6E41C, b.creative_pipe_config_stride, 4},
        {"creative_pipe_dimensions", 0x492E7A, b.creative_pipe_dimensions, 4},
        {"creative_pipe_body", 0x492F4D, b.creative_pipe_body, 4},
        {"creative_pipe_pose", 0x492FF0, b.creative_pipe_pose, 4},
        {"creative_tick", 0xD55922, b.creative_tick, 4},
        {"creative_rebuild", 0xA8AE06, b.creative_rebuild, 4},
        {"creative_busy", 0xA8AE1E, b.creative_busy, 4},
        {"w_pos", 0x5BEA69, b.w_pos, 4},
        {"w_vel", 0x5BEA40, b.w_vel, 4},
        {"w_yaw", 0x5BEC0D, b.w_yaw, 4},
        {"w_seat", 0x5BC956, b.w_seat, 4},
        {"w_config", 0x5BCAC2, b.w_config, 4},
        {"chain_cap", 0x61F397, b.chain_cap, 4},
        {"chain_snap", 0x61F415, b.chain_snap, 4},
        {"bike_tuning", 0x28CC75, b.bike_tuning, 4},
        {"bike_crash", 0x28D750, b.bike_crash, 4},
        {"bike_hold", 0x291C2C, b.bike_hold, 4},
        {"bike_row", 0x28CD32, b.bike_row, 4},
        {"terrain.width", 0x8ECC03, b.terrain.width, 4},
        {"terrain.depth", 0xD26FC9, b.ground + b.terrain.depth, 4},
        {"terrain.blocks_per_row", 0x8ECC0D, b.terrain.blocks_per_row, 4},
        {"terrain.origin", 0xD26FB1, b.ground + b.terrain.origin, 4},
        {"terrain.base_cells", 0x8ECC9A, b.terrain.base_cells, 4},
        {"terrain.levels", 0x906AC0, b.terrain.levels, 4},
        {"terrain.voxel_pool", 0x906B00, b.terrain.voxel_pool, 4},
        {"grade_sticks", 0xD39336, b.grade_sticks, 4},
        {"foot_controls[0]", 0x61E205, b.foot_controls[0], 1},
        {"foot_controls[1]", 0x61E22B, b.foot_controls[1], 1},
        {"foot_controls[2]", 0x61E28A, b.foot_controls[2], 1},
        {"foot_controls[3]", 0x620183, b.foot_controls[3], 4},
        {"foot_controls[4]", 0x61F029, b.foot_controls[4], 4},
        {"foot_controls[5]", 0x61F03F, b.foot_controls[5], 4},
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
    return method(0x1F04C70, b.position_slot, 0x1B76D40) &&
           method(b.formatDrive.table, b.position_slot, 0x1B66E60) &&
           method(b.formatDrive.table, 5, 0x1B66C60) &&
           method(b.hooklift.table, 5, 0x1B7F2B0) &&
           !memcmp(base + 0x1B66C60, "\x48\x8B\x81\x30\x19\x00\x00\x48\x05\xA0\x00\x00\x00\xC3", 14) &&
           !memcmp(base + 0x1B7F2B0, "\x48\x8B\x81\xF0\x0F\x00\x00\xC3", 8) &&
           method(0x1F036F0, b.creative_pipe_slot, b.creative_pipe_setter.rva) &&
           !memcmp(base + 0x543ACB, "\x0F\xB6\x05\xAE\xE7\xB0\x01", 7) && // Board guard
           !memcmp(base + 0x543B08, "\x48\x8B\x15\x91\xE7\xB0\x01", 7) && // Board rows
           !memcmp(base + 0x543B2C, "\x48\xC1\xF8\x05", 4) && // 32-byte board rows
           !memcmp(base + 0xFC9BFA, "\x48\x81\xC6\xA0\x08\x00\x00", 7) && // Scheduled edit stride
           !memcmp(base + 0xE43ECB, "\x48\x81\xEE\x20\x04\x00\x00", 7); // Chain stride
}
