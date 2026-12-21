namespace trailerTest {
using namespace nativefamilies;

SharedSpec* readTable(void* site) { return static_cast<SharedSpec*>(site); }

bool verify() {
    // The game's five stock trailers precede the three custom trailers.
    constexpr size_t stride = 0x2a0, keyOffset = 0x98;
    alignas(8) unsigned char rows[8 * stride]{};
    struct Table { unsigned char header[stationStaging3.counted?0x380:0x370]; Vector<unsigned char> rows; };
    Table table{{}, {rows, rows + sizeof rows, rows + sizeof rows}};
    if(stationStaging3.counted){
        Counted<unsigned char> span{rows,8,8};
        memcpy(&table.rows,&span,sizeof span);
    }
    SharedSpec site{&table, nullptr};
    const auto prevBase = moduleBase;
    const auto prevBuild = familyBuild;
    const auto prevProfile = originalProfileWithContext;
    originalProfileWithContext = +[](void*, const NativeString*, void*, void*, void* context) { return context; };
    moduleBase = reinterpret_cast<uintptr_t>(&readTable) - site3::trailerSpecs;
    familyBuild = &stationStaging3;
    const char* ids[] = {"mjlb150", "mjsd50", "mjpt14"};
    bool valid = true;
    for (size_t i = 0; i < 3; ++i) {
        NativeString key{};
        key.data = const_cast<char*>(ids[i]);
        key.size = strlen(ids[i]);
        memcpy(rows + (5 + i) * stride + keyOffset, &key, sizeof key);
        auto select = [&] { return spawnProfileWithContext(&site, &key, nullptr, nullptr, &site); };
        valid &= select() == &site;
        auto entry = listings.emplace(ids[i], Listing{"MJDA45S", ids[i], "test", 1.f, true});
        assert(entry.second);
        valid &= select() == &site;
        entry.first->second.trailer = true;
        const bool found = select() == nullptr;
        --table.rows.capacity;
        valid &= select() == &site;
        ++table.rows.capacity;
        listings.erase(entry.first);
        printf("%s trailer lookup %s\n", ids[i], found ? "PASS" : "FAIL");
        valid &= found;
    }
    moduleBase = prevBase;
    originalProfileWithContext = prevProfile;
    familyBuild = prevBuild;
    return valid;
}
}
