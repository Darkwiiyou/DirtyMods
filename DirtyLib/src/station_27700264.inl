bool matchesLayout(uintptr_t base) {
    using namespace game::staging3;
    if (!base || !dirtycore::matchesImage(base)) return false;
    const auto match = [base](uintptr_t at, const auto& bytes) {
        return !memcmp(reinterpret_cast<const void*>(base + at), bytes, sizeof(bytes) - 1);
    };
    for (const auto* entry : {&profile.catalogue, &profile.ship_list, &profile.tree_insert})
        if (memcmp(reinterpret_cast<const void*>(base + entry->rva), entry->head, sizeof(entry->head)))
            return false;
    return match(0x5b0b30, "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x68") /* board entry */ &&
           match(0x4cc690, "\x48\x83\xec\x48\xe8\xd7\xb6\xfe\xff\x48\x83\x38\x00\x75\x24\xc5") /* item registry and guard */ &&
           match(0x5b0b54, "\x0f\xb6\x05\x65\xe8\x88\x01") /* board guard */ &&
           match(0x5b0b63, "\xe8\x28\xbb\xf1\xff") /* board calls registry */ &&
           match(0x5b0b89, "\x48\x8b\x05\x50\xe8\x88\x01\x48\x89\x07\x48\x8b\x05\x4e\xe8\x88\x01") /* board pointer and count */ &&
           match(0x5b0c16, "\x41\xb8\x40\x04\x00\x00") /* 34 stock rows */ &&
           match(0x5b0c28, "\x48\x6b\x43\x38\x70\x48\x8b\x7b\x30") /* 112-byte registry rows, count at +56 */ &&
           match(0x5b0c80, "\x48\x8b\x5f\x60") /* definition */ &&
           match(0x5b1040, "\x48\xc1\xe0\x05") /* 32-byte board rows */ &&
           match(0x5b104d, "\x44\x88\x48\x18\xc6\x40\x19\x01") /* category and enabled */ &&
           match(0xe2221, "\xe8\x0a\xfc\xff\xff\x48\x8b\x30\x48\x8b\x40\x08\x48\x8d\x04\xc0") /* catalogue pointer, count and 72-byte stride */ &&
           match(0x1282a32, "\x48\x8b\x1d\xef\x1c\xdd\x00\x4c\x8d\x25\xe0\x1c\xdd") /* shipment tree */ &&
           match(0x12819a8, "\xb9\x58\x00\x00\x00") /* 88-byte shipment node */ &&
           match(0x1281710, "\x48\x8b\x6e\x48\x48\x85\xed") /* delivery count */ &&
           match(0x1281730, "\x48\x89\xd8\x48\xc1\xe0\x05\x48\x01\xd0") /* 32-byte delivery strings */ &&
           match(0x1281cbf, "\xe8\x6c\x9d\x89\x00\x48\x8b\x84\x24\xa0") /* insert and update tree count */;
}
