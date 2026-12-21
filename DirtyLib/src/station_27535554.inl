bool matchesLayout(uintptr_t base) {
    using namespace game::staging3;
    if (!base || !dirtycore::matchesImage(base)) return false;
    const auto match = [base](uintptr_t at, const auto& bytes) {
        return !memcmp(reinterpret_cast<const void*>(base + at), bytes, sizeof(bytes) - 1);
    };
    for (const auto* entry : {&profile.catalogue, &profile.ship_list, &profile.tree_insert})
        if (memcmp(reinterpret_cast<const void*>(base + entry->rva), entry->head, sizeof(entry->head)))
            return false;
    return match(0x5837e0, "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x68") /* board entry */ &&
           match(0x49a270, "\x53\x48\x83\xec\x40\x0f\xb6\x05\x44\xa7\xbf\x01\x84\xc0\x74\x28") /* item registry and guard */ &&
           match(0x583804, "\x0f\xb6\x05\xb5\x1a\xb1\x01") /* board guard */ &&
           match(0x583823, "\xe8\x48\x6a\xf1\xff") /* board calls registry */ &&
           match(0x583849, "\x48\x8b\x05\x90\x1a\xb1\x01\x48\x89\x07\x48\x8b\x05\x8e\x1a\xb1\x01") /* board pointer and count */ &&
           match(0x583975, "\x41\xb8\x40\x04\x00\x00") /* 34 stock rows */ &&
           match(0x58398d, "\x48\x6b\x46\x38\x70\x48\x8b\x7e\x30") /* 112-byte registry rows, count at +56 */ &&
           match(0x5839c0, "\x48\x8b\x77\x60") /* definition */ &&
           match(0x583d91, "\x48\xc1\xe0\x05") /* 32-byte board rows */ &&
           match(0x583d9e, "\x44\x88\x48\x18\xc6\x40\x19\x01") /* category and enabled */ &&
           match(0xef1f1, "\xe8\xda\xfd\xff\xff\x48\x8b\x30\x48\x8b\x40\x08\x48\x8d\x04\xc0") /* catalogue pointer, count and 72-byte stride */ &&
           match(0x13b8c63, "\xe8\x38\xfb\xff\xff\x48\x8b\x58\x28\x4c\x8d\x60\x20") /* shipment tree */ &&
           match(0x13b60a0, "\xb9\x58\x00\x00\x00") /* 88-byte shipment node */ &&
           match(0x13b5ce4, "\x4c\x8b\x6e\x48\x4d\x85\xed") /* delivery count */ &&
           match(0x13b5d00, "\x48\x89\xd8\x48\xc1\xe0\x05\x48\x01\xd0") /* 32-byte delivery strings */ &&
           match(0x13b63bc, "\xe8\xdf\x70\x93\x00\x48\x83\x47\x40\x01") /* insert and update tree count */;
}
