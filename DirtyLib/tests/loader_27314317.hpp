#pragma once

// Exercise the station delivery call and the game's own physics world in
// the disposable process. No live map, player inventory or save is needed.
static bool checkLoader(uintptr_t base, std::ofstream& log) {
    alignas(64) static char site[0x40000]{};
    reinterpret_cast<void(*)(void*)>(base + 0xf20260)(site);
    auto world = site + 0x4a20;
    reinterpret_cast<void(*)(void*)>(base + 0x41cb00)(world);
    for (int i = 0; i < 3; ++i)
        reinterpret_cast<unsigned*>(site + 0x11d00)[i] = reinterpret_cast<unsigned(*)(void*)>(base + 0x403c10)(world);
    auto& roster = *reinterpret_cast<Vec*>(site + 0x15790);
    auto order = [&](const char* name, int expected) -> char* {
        String id{};
        id.data = const_cast<char*>(name);
        id.size = id.capacity = strlen(name);
        int slot = reinterpret_cast<int(*)(void*, String*)>(base + 0xffc8f0)(site, &id);
        if (slot != expected || !roster.begin || roster.end-roster.begin < (slot+1)*8) return nullptr;
        log << "Delivery " << name << " slot " << slot << " roster " << (roster.end-roster.begin)/8 << std::endl;
        return reinterpret_cast<char**>(roster.begin)[slot];
    };
    auto tool = [](char* machine) { return *reinterpret_cast<char**>(machine + 0x1028); };
    auto model = [](char* machine) { return *reinterpret_cast<char**>(machine + 0x10f0); };
    auto stock = order("large_loader", 0);
    if (!stock || tool(stock)) return false;
    auto stockSpec = model(stock);
    auto field = [](char* spec, size_t offset) { return *reinterpret_cast<float*>(spec + offset); };
    if (!stockSpec || field(stockSpec, 0x904) != 1670.f) return false;
    char* pair[2]{};
    for (int i = 0; i < 2; ++i) {
        int slot = 1 + 2*i;
        auto loader = order("mj_dl50", slot);
        if (!loader || !tool(loader) || roster.end-roster.begin != 8*(slot+2)) return false;
        auto spec = model(loader);
        auto bucket = reinterpret_cast<char**>(roster.begin)[slot+1];
        if (!spec || spec == stockSpec || !bucket || tool(loader) != bucket + 0xff0 ||
            *reinterpret_cast<char**>(bucket + 0xfe8) != loader ||
            *reinterpret_cast<char**>(bucket + 0x1038) != spec) return false;
        const auto& path = *reinterpret_cast<String*>(spec + 0x3a0);
        if (!path.data || std::filesystem::path(std::string(path.data,path.size)).filename() != "mj_dl50.mesh") return false;
        if (field(spec, 0x8c0) != 1.7084f || field(spec, 0x8c4) != 1.7484f ||
            field(spec, 0x8d0) != 1.8983f || field(spec, 0x904) != 3197.f) return false;
        log << "Pinned " << *reinterpret_cast<char**>(bucket+8) << " on " << *reinterpret_cast<char**>(loader+8)
            << ", DL50 bucket mass " << field(spec, 0x904) << " kg" << std::endl;
        pair[i] = loader;
    }
    auto pin = reinterpret_cast<void(*)(void*,void*,void*)>(base + 0x338f10);
    auto first = tool(pair[0]);
    auto second = tool(pair[1]);
    if (first == second || !first || !second) return false;
    pin(pair[0], world, nullptr);
    if (tool(pair[0]) || tool(pair[1]) != second) return false;
    for (auto name : {"loader_planing_bucket","loader_rock_bucket"}) {
        auto other = order(name, int((roster.end-roster.begin)/8));
        if (!other) return false;
        pin(pair[0], world, other+0xff0);
        if (tool(pair[0]) != other+0xff0) return false;
        pin(pair[0], world, nullptr);
    }
    pin(pair[0], world, first);
    if (tool(pair[0]) != first || tool(pair[1]) != second || tool(stock) ||
        model(stock) != stockSpec || field(stockSpec, 0x904) != 1670.f) return false;
    log << "DL50 bucket restored after both stock swaps. Second DL50 and stock loader unchanged." << std::endl;
    return true;
}
