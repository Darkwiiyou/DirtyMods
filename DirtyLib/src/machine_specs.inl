// Included by native_families.inl inside nativefamilies.
// Shared machine readers use the existing K1M dozer/hauler and Walce
// compactor layouts. Select a row only after the exact build match in ready().
enum MachineKind { Dozer, Hauler, Compactor };
struct SpecLayout {
    uintptr_t finder, readerSlot, reader, owner;
    size_t allocation;
    unsigned char stackLow, stackHigh;
    uintptr_t factorySlot = 0, factory = 0;
};
struct MachineBuild {
    const StationLayout* build;
    uintptr_t allocator;
    SpecLayout specs[3];
};
constexpr MachineBuild machineBuilds[] = {
#ifdef DIRTYLIB_27700264
    {&stationStaging3, 0x1b24ce0, {
        {0x19ea840, 0x1cf95d0, 0x2ec280, 0x1d2c9e0, 0x970, 0x48, 0x0a},
        {0x19e1b40, 0x1cf9640, 0x37eea0, 0x1d2c360, 0x980, 0x58, 0x0a},
        {0x19e7090, 0x1cf96c0, 0x378870, 0x1d2c5a0, 0x840, 0xf8, 0x08, 0x1c155f8, 0xe6a940}}},
#elif defined(DIRTYLIB_27678834)
    {&stationStaging3, 0x1c80370, {
        {0x1b04950, 0x1e518d0, 0x2f82f0, 0x1e84e80, 0x970, 0x18, 0x0a},
        {0x1afd360, 0x1e51940, 0x376b10, 0x1e84800, 0x980, 0x38, 0x0a},
        {0x1b019d0, 0x1e519c0, 0xc76bd0, 0x1e84a40, 0x840, 0xe8, 0x08, 0x1d6baf8, 0xed7720}}},
#elif defined(DIRTYLIB_27634278)
    {&stationStaging3, 0x1c974d0, {
        {0x1b19b80, 0x1e6afb0, 0x2f0750, 0x1e9e600, 0x970, 0x18, 0x0a},
        {0x1b14dc0, 0x1e6b020, 0x3705f0, 0x1e9df80, 0x980, 0x28, 0x0a},
        {0x1b17f80, 0x1e6b0a0, 0xc6e290, 0x1e9e1c0, 0x840, 0xe8, 0x08, 0x1d84e98, 0xee7f00}}},
#elif defined(DIRTYLIB_27601761)
    {&stationStaging3, 0x1c73e10, {
        {0x1af7530, 0x1e43ab0, 0x2eed90, 0x1e77140, 0x970, 0x18, 0x0a},
        {0x1af2790, 0x1e43b20, 0x36a630, 0x1e76ac0, 0x980, 0x28, 0x0a},
        {0x1af5930, 0x1e43ba0, 0xc68f90, 0x1e76d00, 0x840, 0xe8, 0x08, 0x1d60098, 0xf1aee0}}},
#elif defined(DIRTYLIB_27535554)
    {&stationStaging3, 0x1cfa9f0, {
        {0x1b7f410, 0x1f1c170, 0x2d84f0, 0x1f4f4f0, 0x980, 0x18, 0x0a},
        {0x1b7a3e0, 0x1f1c1e0, 0x35f6b0, 0x1f4ee70, 0x990, 0x28, 0x0a},
        {0x1b7d660, 0x1f1c260, 0xcd2a00, 0x1f4f0b0, 0x850, 0xe8, 0x08, 0x1e33578, 0xf98ef0}}},
#elif defined(DIRTYLIB_27397682)
    {&stationStaging3, 0x1cc2b00, {
        {0x1b156e0, 0x1edef50, 0x2a3490, 0x1f12030, 0x970, 0x18, 0x0a},
        {0x1b10900, 0x1edefc0, 0x3293d0, 0x1f11a70, 0x980, 0x18, 0x0a},
        {0x1b13ae0, 0x1edf040, 0xce2f80, 0x1f11cb0, 0x840, 0xd8, 0x08, 0x1df5eb8, 0xf92190}}},
#else
    {&stationStaging3, 0x1ce5a00, {
        {0x1b37dd0, 0x1f03c90, 0x2aab30, 0x1f36ec0, 0x970, 0x18, 0x0a},
        {0x1b32ea0, 0x1f03d00, 0x332c10, 0x1f36900, 0x980, 0x18, 0x0a},
        {0x1b360e0, 0x1f03d80, 0xcf28c0, 0x1f36b40, 0x840, 0xd8, 0x08, 0x1e1a658, 0xfa4710}}},
#endif
    {&station67753, 0x1b55180, {
        {0x19b3e30, 0x1d59d50, 0x215fb0, 0x1d8b900, 0x940, 0xe8, 0x09},
        {0x19af030, 0x1d59dc0, 0x299540, 0x1d8b340, 0x960, 0xf8, 0x09},
        {0x19b21e0, 0x1d59e40, 0xbcd0c0, 0x1d8b580, 0x840, 0xd8, 0x08, 0x1c72900, 0xe7df90}}},
    {&station90801, 0x1b95d40, {
        {0x19f3410, 0x1d9e310, 0x247c10, 0x1dd06b0, 0x940, 0xe8, 0x09},
        {0x19ee620, 0x1d9e380, 0x2c8850, 0x1dd00f0, 0x980, 0x18, 0x0a},
        {0x19f17e0, 0x1d9e400, 0xc07180, 0x1dd0330, 0x840, 0xd8, 0x08, 0x1cb6c20, 0xeb7890}}},
    {&station14317, 0x1ba5b40, {
        {0x1a03ca0, 0x1daf570, 0x253b30, 0x1de1a50, 0x940, 0xe8, 0x09},
        {0x19feeb0, 0x1daf5e0, 0x2d4850, 0x1de1490, 0x980, 0x18, 0x0a},
        {0x1a02070, 0x1daf660, 0xc1f000, 0x1de16d0, 0x840, 0xd8, 0x08, 0x1cc7e40, 0xec4b10}}},
    {&station45207, 0x1c0dc40, {
        {0x1a6b5f0, 0x1e1ead0, 0x27aeb0, 0x1e514c0, 0x940, 0xe8, 0x09},
        {0x1a66880, 0x1e1eb40, 0x2fbf10, 0x1e50f00, 0x980, 0x18, 0x0a},
        {0x1a69a40, 0x1e1ebc0, 0xc7ab00, 0x1e51140, 0x840, 0xd8, 0x08, 0x1d36b38, 0xf1d1f0}}},
};
const MachineBuild* machineLayout() {
    for (const auto& row : machineBuilds) if (familyBuild == row.build) return &row;
    return nullptr;
}
FindSpec originalSpecs[3]{};
constexpr const char* families[] = {"dozer", "hauler", "compactor"};

template<MachineKind kind>
SharedSpec* findMachineSpec(SharedSpec* out, void* site, SharedSpec* cache, const char* family,
                            void* placement, ReadSpec read) {
    const auto id = aliases.variant(families[kind], placement, assignKey);
    const Alias* machine = id ? aliases.machine(id) : nullptr;
    if (!machine || !read) return originalSpecs[kind](out, site, cache, family, placement, read);

    // Each custom read transfers a private strong reference to the stock
    // caller. It must never overwrite or share the site's stock spec cache.
    NativeString file{};
    file.data = const_cast<char*>(machine->path.c_str());
    file.size = file.capacity = machine->path.size();
    const auto& build = *machineLayout();
    const auto& spec = build.specs[kind];
    auto allocateSpec = reinterpret_cast<void* (*)(size_t)>(moduleBase + build.allocator);
    auto block = static_cast<unsigned char*>(allocateSpec(spec.allocation));
    *reinterpret_cast<uintptr_t*>(block) = moduleBase + spec.owner;
    *reinterpret_cast<uint64_t*>(block + 8) = 0x100000001ULL;
    read(block + 16, &file);
    *out = {block + 16, block};
    Log("Native %s specification selected for %s", families[kind], id);
    return out;
}

template<MachineKind kind>
bool machineReady() {
    if (!ready()) return false;
    // Each family has an independent once-only result. An unavailable dozer
    // reader must never prevent registration of an unrelated hauler.
    static const bool installed = [] {
        const auto build = machineLayout();
        if (!build) return false;
        const auto& spec = build->specs[kind];
        if (*reinterpret_cast<const uintptr_t*>(moduleBase + spec.readerSlot) != moduleBase + spec.reader ||
            (spec.factorySlot &&
             *reinterpret_cast<const uintptr_t*>(moduleBase + spec.factorySlot) != moduleBase + spec.factory)) return false;
        const unsigned char signature[] = {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,
            0x55,0x57,0x56,0x53,0x48,0x81,0xec,spec.stackLow,spec.stackHigh,0x00,0x00};
        return relay(spec.finder, signature, 8, findMachineSpec<kind>, originalSpecs[kind]);
    }();
    return installed;
}

bool validMachine(const char* id, const char* family) {
    if (!identifier(id) || !identifier(family)) return false;
    for (auto stock : families) if (!strcmp(id, stock)) return false;
    const auto length = strlen(id);
    if (!strcmp(family, "hauler")) return length <= 12;
    return length <= 14 && (!strcmp(family, "dozer") || !strcmp(family, "compactor"));
}

std::string machinePath(const char* id, const char* owner = nullptr) {
    wchar_t exe[32768]{};
    const auto length = GetModuleFileNameW(nullptr, exe, 32768);
    if (!length || length >= 32768) return {};
    const auto game = std::filesystem::path(exe).parent_path();
    const auto file = std::string(id) + ".toml";
    if (owner && !std::filesystem::is_regular_file(game / "mods" / owner / "override/machines" / file)) return {};
    return (game / "data/machines" / file).generic_u8string();
}

bool queueMachine(const char* owner, const char* id, const char* family, const char* text, float price,
                  const std::string& path) {
    // Reserve an unpublished listing before adding an immutable alias. The
    // station thread cannot observe the row until both registrations succeed.
    if (path.empty()) return false;
    std::lock_guard guard(registryLock);
    const auto [it, added] = listings.try_emplace(id, Listing{owner, id, text, price, true});
    if (!added) {
        const auto& row = it->second;
        const auto alias = aliases.machine(id);
        return alias && alias->owner == owner && alias->family == family && alias->path == path &&
            row.owner == owner && row.delivery && !row.trailer && row.text == text && row.registeredPrice == price;
    }
    try {
        if (aliases.add(id, family, owner, path)) return true;
    } catch (...) {
        listings.erase(it);
        throw;
    }
    listings.erase(it);
    return false;
}
