// Check the fields against the same instructions in the running game and
// in the offline verifier. The two terrain operands include the session base.
bool Matches27427751(const game::Build& b, uintptr_t image, uintptr_t pointerBase) {
    const auto* base = reinterpret_cast<const unsigned char*>(image);
    struct Field { const char* name; uintptr_t operand, expected; unsigned width; };
    const Field fields[] = {
        {"material_stride", 0x7096A8, b.material_stride, 4},
        {"drive.definition", 0x1B89B83, b.formatDrive.definition, 4},
        {"drive.engine", 0x1B89B89, b.formatDrive.engine, 4},
        {"drive.hydro", 0x1F2578, b.formatDrive.hydro, 4},
        {"drive.wheels", 0x1F2585, b.formatDrive.wheels, 4},
        {"drive.pull", 0x3BE1EB, b.formatDrive.pull, 1},
        {"drive.power", 0x3BE1DA, b.formatDrive.power, 1},
        {"drive.speed", 0x3469BA, b.formatDrive.speed, 1},
        {"drive.brakeRise", 0x3BEA7D, b.formatDrive.brakeRise, 1},
        {"hooklift.definition", 0x1BA2393, b.hooklift.definition, 4},
        {"hooklift.torque", 0x3ACB2A, b.hooklift.torque, 1},
        {"hooklift.steering", 0x33C097, b.hooklift.steering, 4},
        {"hooklift.brake", 0x3ACBF7, b.hooklift.brake, 1},
        {"hooklift.speed", 0x3AC7F0, b.hooklift.speed, 1},
        {"loop_session", 0x97AAB7, b.loop_session, 4},
        {"loop_view", 0x97B300, b.loop_view, 4},
        {"map_blocks", 0xD36C17, b.map_blocks, 4},
        {"crew_pay", 0x10162F1, b.crew_pay, 4},
        {"respawn_fee", 0x1016560, b.respawn_fee, 4},
        {"materials", 0x103E0F6, b.materials, 4},
        {"ground", 0xD36BA8, b.ground, 4},
        {"block_m", 0xD36C1F, b.block_m, 4},
        {"weather", 0xD52B4C, b.weather, 4},
        {"blast", 0x10177DB, b.blast, 4},
        {"site_path", 0x1125882, b.site_path, 4},
        {"balance", 0xD753ED, b.balance, 4},
        {"total_sales", 0xFD903C, b.total_sales, 4},
        {"recovery_paid", 0xD753F9, b.recovery_paid, 4},
        {"recovery_list", 0xD75483, b.recovery_list, 4},
        {"belt", 0xD44F0E, b.belt, 4},
        {"walker_base", 0xFDE7E3, b.walker_base, 4},
        {"machines", 0xFD33F6, b.machines, 4},
        {"classes", 0xFDD7E9, b.classes, 4},
        {"loadout_trucks", 0x103E1AA, b.loadout_trucks, 4},
        {"loadout", 0x1040D4F, b.loadout, 4},
        {"controlled", 0xFD35A1, b.controlled, 4},
        {"local_player", 0xFD3BDA, b.local_player, 4},
        {"owners", 0xFD3BD4, b.owners, 4},
        {"roster", 0x10F736C, b.roster, 4},
        {"networked", 0xD65130, b.networked, 4},
        {"guest", 0x103E85B, b.guest, 4},
        {"tally", 0x12C2471, b.tally, 4},
        {"snow_thaw", 0xD7BDB1, b.snow_thaw, 4},
        {"look", 0x9FF4A6, b.look, 4},
        {"trees", 0x126BEEA, b.trees, 4},
        {"emitted_ledger", 0x1159FEB, b.emitted_ledger, 4},
        {"rocks", 0x10AE113, b.rocks, 4},
        {"physics", 0xFD35FA, b.physics, 4},
        {"rock_queue", 0xDC2899, b.rock_queue, 4},
        {"body_chains", 0xE54D60, b.body_chains, 4},
        {"body_belt", 0x1048754, b.body_belt, 4},
        {"creative_species", 0x128D9C1, b.creative_species, 4},
        {"creative_schedule", 0xFDD203, b.creative_schedule, 4},
        {"creative_pipe_configs", 0xF7FFA4, b.creative_pipe_configs, 4},
        {"creative_pipe_config_ready", 0xF7FF92, b.creative_pipe_config_ready, 4},
        {"creative_pipe_config_stride", 0xF7FF9C, b.creative_pipe_config_stride, 4},
        {"creative_pipe_dimensions", 0x49E9BA, b.creative_pipe_dimensions, 4},
        {"creative_pipe_body", 0x49EA8D, b.creative_pipe_body, 4},
        {"creative_pipe_pose", 0x49EB30, b.creative_pipe_pose, 4},
        {"creative_tick", 0xD651A2, b.creative_tick, 4},
        {"creative_rebuild", 0xA99886, b.creative_rebuild, 4},
        {"creative_busy", 0xA9989E, b.creative_busy, 4},
        {"w_pos", 0x5CBB29, b.w_pos, 4},
        {"w_vel", 0x5CBB00, b.w_vel, 4},
        {"w_yaw", 0x5CBCCD, b.w_yaw, 4},
        {"w_seat", 0x5C9A16, b.w_seat, 4},
        {"w_config", 0x5C9B82, b.w_config, 4},
        {"chain_cap", 0x62C457, b.chain_cap, 4},
        {"chain_snap", 0x62C4D5, b.chain_snap, 4},
        {"bike_tuning", 0x294195, b.bike_tuning, 4},
        {"bike_crash", 0x294C70, b.bike_crash, 4},
        {"bike_hold", 0x29914C, b.bike_hold, 4},
        {"bike_row", 0x294252, b.bike_row, 4},
        {"terrain.width", 0x8FA443, b.terrain.width, 4},
        {"terrain.depth", 0xD36B89, b.ground + b.terrain.depth, 4},
        {"terrain.blocks_per_row", 0x8FA44D, b.terrain.blocks_per_row, 4},
        {"terrain.origin", 0xD36B71, b.ground + b.terrain.origin, 4},
        {"terrain.base_cells", 0x8FA4DA, b.terrain.base_cells, 4},
        {"terrain.levels", 0x914300, b.terrain.levels, 4},
        {"terrain.voxel_pool", 0x914340, b.terrain.voxel_pool, 4},
        {"grade_sticks", 0xD48EF6, b.grade_sticks, 4},
        {"foot_controls[0]", 0x62B2C5, b.foot_controls[0], 1},
        {"foot_controls[1]", 0x62B2EB, b.foot_controls[1], 1},
        {"foot_controls[2]", 0x62B34A, b.foot_controls[2], 1},
        {"foot_controls[3]", 0x62D25B, b.foot_controls[3], 4},
        {"foot_controls[4]", 0x62C0E9, b.foot_controls[4], 4},
        {"foot_controls[5]", 0x62C0FF, b.foot_controls[5], 4},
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
    return method(0x1F29A10, b.position_slot, 0x1B99D80) &&
           method(b.formatDrive.table, b.position_slot, 0x1B89E80) &&
           method(b.formatDrive.table, 5, 0x1B89B80) &&
           method(b.hooklift.table, 5, 0x1BA2390) &&
           !memcmp(base + 0x1B89B80, "\x48\x8b\x81\x70\x19\x00\x00\x48\x05\xa0\x00\x00\x00\xc3", 14) &&
           !memcmp(base + 0x1BA2390, "\x48\x8b\x81\xf0\x0f\x00\x00\xc3", 8) &&
           method(0x1F28490, b.creative_pipe_slot, b.creative_pipe_setter.rva) &&
           !memcmp(base + 0x550A0B, "\x0f\xb6\x05\xae\x88\xb2\x01", 7) && // Board guard
           !memcmp(base + 0x550A48, "\x48\x8b\x15\x91\x88\xb2\x01", 7) && // Board rows
           !memcmp(base + 0x550A6C, "\x48\xc1\xf8\x05", 4) && // 32-byte board rows
           !memcmp(base + 0xFDD93A, "\x48\x81\xc6\xa0\x08\x00\x00", 7) && // Scheduled edit stride
           !memcmp(base + 0xE54D8B, "\x48\x81\xee\x20\x04\x00\x00", 7); // Chain stride
}
