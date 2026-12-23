bool matchesLayout(uintptr_t base) {
    using namespace game::staging3;
    if (!base || !dirtycore::matchesImage(base)) return false;
    const auto match = [base](uintptr_t at, const auto& bytes) {
        return !memcmp(reinterpret_cast<const void*>(base + at), bytes, sizeof(bytes) - 1);
    };
    for (const auto* entry : {&profile.catalogue, &profile.ship_list, &profile.tree_insert})
        if (memcmp(reinterpret_cast<const void*>(base + entry->rva), entry->head, sizeof(entry->head)))
            return false;
    return match(0x591cf0, "\x41\x57\x41\x56\x41\x55\x41\x54\x55\x57\x56\x53\x48\x81\xec\x68") /* board entry */ &&
           match(0x4a8a50, "\x53\x48\x83\xec\x40\xe8\xf6\x81\xfe\xff\x48\x83\x38\x00\x74\x10") /* item registry and guard */ &&
           match(0x591d14, "\x0f\xb6\x05\x65\xc6\xa4\x01") /* board guard */ &&
           match(0x591d33, "\xe8\x18\x6d\xf1\xff") /* board calls registry */ &&
           match(0x591d59, "\x48\x8b\x05\x40\xc6\xa4\x01\x48\x89\x07\x48\x8b\x05\x3e\xc6\xa4\x01") /* board pointer and count */ &&
           match(0x591e85, "\x41\xb8\x40\x04\x00\x00") /* 34 stock rows */ &&
           match(0x591e9d, "\x48\x6b\x46\x38\x70\x48\x8b\x7e\x30") /* 112-byte registry rows, count at +56 */ &&
           match(0x591ed0, "\x48\x8b\x77\x60") /* definition */ &&
           match(0x5922a1, "\x48\xc1\xe0\x05") /* 32-byte board rows */ &&
           match(0x5922ae, "\x44\x88\x48\x18\xc6\x40\x19\x01") /* category and enabled */ &&
           match(0xe5ab1, "\xe8\x6a\xfc\xff\xff\x48\x8b\x30\x48\x8b\x40\x08\x48\x8d\x04\xc0") /* catalogue pointer, count and 72-byte stride */ &&
           match(0x1361cc3, "\xe8\xf8\xfb\xff\xff\x48\x8b\x58\x28\x4c\x8d\x60\x20") /* shipment tree */ &&
           match(0x13609a0, "\xb9\x58\x00\x00\x00") /* 88-byte shipment node */ &&
           match(0x13608b7, "\x4c\x8b\x66\x48\x4d\x85\xe4") /* delivery count */ &&
           match(0x13608d0, "\x48\x89\xd8\x48\xc1\xe0\x05\x48\x01\xd0") /* 32-byte delivery strings */ &&
           match(0x1360dc5, "\xe8\x96\x66\x92\x00\x48\x83\x45\x40\x01") /* insert and update tree count */;
}
