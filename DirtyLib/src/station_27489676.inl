bool matchesLayout(uintptr_t base) {
    using namespace game::staging3;
    if (!base || !dirtycore::matchesImage(base)) return false;
    const auto match = [base](uintptr_t at, const auto& bytes) {
        return !memcmp(reinterpret_cast<const void*>(base + at), bytes, sizeof(bytes) - 1);
    };
    for (const auto* entry : {&profile.catalogue, &profile.ship_list, &profile.tree_insert})
        if (memcmp(reinterpret_cast<const void*>(base + entry->rva), entry->head, sizeof(entry->head)))
            return false;
    return match(stationStaging3.board, "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x58") &&
           match(stationStaging3.items, "\x53\x48\x83\xec\x40\x0f\xb6\x05\x94\xcf\xc1\x01\x84\xc0\x74\x28") &&
           match(0x55aeaa, "\xe8\x71\x8b\xf1\xff") &&          // Board calls the item registry.
           match(0x55aeec, "\x48\xc1\xf8\x05") &&              // 32-byte rows.
           match(0x55b021, "\x48\x8d\x98\x40\x04\x00\x00") && // Append after the stock rows.
           match(0x55b02b, "\x49\x8b\x44\x24\x38\x49\x8b\x6c\x24\x30") &&
           match(0x55b050, "\x48\x8b\x7d\x60") &&              // Item definition.
           match(0x55b422, "\x88\x53\xf8\xc6\x43\xf9\x01") &&  // Category and enabled bytes.
           match(0x55b467, "\x48\x83\xc5\x70") &&              // 112-byte items.
           match(0xeb340, "\x48\x83\xc3\x48") &&               // 72-byte offers.
           match(0x13cfaaa, "\xc5\xb2\x5a\x4f\x40") &&         // Float price.
           match(0x14147aa, "\x48\x8b\x58\x28\x4c\x8d\x60\x20") &&
           match(0x1411c48, "\xb9\x58\x00\x00\x00") &&         // 88-byte shipment nodes.
           match(0x1411ca2, "\x41\x0f\x11\x47\x40") &&
           match(0x1411f4c, "\xe8\xaf\xbc\x8d\x00") &&
           match(0x1411f5c, "\x48\x83\x40\x40\x01");
}
