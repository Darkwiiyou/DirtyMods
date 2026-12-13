#pragma once

// Use the same placement key the save writer copies at 0x1033e3c.
// Replay only that key through the factory, without the original placement.
static bool checkSpawnIdentity(uintptr_t base, std::ofstream& log) {
    alignas(64) static char site[0x40000]{};
    reinterpret_cast<void(*)(void*)>(base + 0xf20260)(site);
    auto world = site + 0x4a20;
    reinterpret_cast<void(*)(void*)>(base + 0x41cb00)(world);
    for (int i = 0; i < 3; ++i)
        reinterpret_cast<unsigned*>(site + 0x11d00)[i] = reinterpret_cast<unsigned(*)(void*)>(base + 0x403c10)(world);
    auto& roster = *reinterpret_cast<Vec*>(site + 0x15790);
    auto& placements = *reinterpret_cast<Vec*>(site + 0x157a8);
    auto savedKey = [&](size_t slot) -> std::string {
        auto spawned = reinterpret_cast<bool(*)(void*, size_t)>(base + 0xff3270);
        if (!spawned(site, slot) || !placements.begin || slot >= size_t(placements.end-placements.begin)/8)
            return {};
        auto key = reinterpret_cast<String**>(placements.begin)[slot];
        return key && key->data ? std::string(key->data, key->size) : std::string{};
    };
    struct Request {
        void* placement;
        String item;
        float pose[4];
        String name;
        Vec slots;
        uint64_t flags;
        Vec bodies;
    };
    static_assert(offsetof(Request, name) == 0x38 && sizeof(Request) == 0x90);
    auto order = reinterpret_cast<int(*)(void*, String*)>(base + 0xffc8f0);
    auto restore = reinterpret_cast<Vec*(*)(Vec*, void*, Request*)>(base + 0xff8d00);
    auto restoreBucket = [&](size_t head, char* loader, char* spec) {
        // Follow the site's separate attachment pass. Let the game choose
        // the item and instance name from the rebuilt loader's placement.
        auto placement = reinterpret_cast<char**>(placements.begin)[head];
        auto attachment = reinterpret_cast<String*>(placement + 0x130);
        auto name = reinterpret_cast<String*>(loader + 8);
        struct View { size_t size; const char* data; };
        View parent{name->size, name->data}, tool{attachment->size, attachment->data};
        Request child{};
        child.flags = 2;
        reinterpret_cast<String*(*)(String*, void*, String*)>(base + 0x672ce0)(&child.item, placement, attachment);
        reinterpret_cast<String*(*)(String*, View*, bool, View*)>(base + 0x45c4c0)(&child.name, &parent, false, &tool);
        log << "Restoring " << child.item.data << " as " << child.name.data << std::endl;
        if (strcmp(child.item.data, "bucket")) return false;
        Vec slots{};
        restore(&slots, site, &child);
        if (!slots.begin || slots.end - slots.begin != 8) return false;
        auto slot = *reinterpret_cast<size_t*>(slots.begin);
        if (slot >= size_t(roster.end - roster.begin)/8) return false;
        auto bucket = reinterpret_cast<char**>(roster.begin)[slot];
        log << "Bucket slot " << slot << " separate save key '" << savedKey(slot)
            << "', matches loader spec " << (bucket && *reinterpret_cast<char**>(bucket + 0x1038) == spec) << std::endl;
        if (!bucket || *reinterpret_cast<char**>(bucket + 0x1038) != spec ||
            !savedKey(slot).empty() || strcmp(child.item.data, "bucket")) return false;
        reinterpret_cast<void(*)(void*, void*, void*)>(base + 0x338f10)(loader, world, bucket + 0xff0);
        if (*reinterpret_cast<char**>(loader + 0x1028) != bucket + 0xff0 ||
            *reinterpret_cast<char**>(bucket + 0xfe8) != loader) return false;
        log << "Restored matching DL50 bucket, mass " << *reinterpret_cast<float*>(spec + 0x904) << std::endl;
        return true;
    };
    for (auto id : {"large_loader", "mj_dl50", "mj_dl50", "dozer", "k1m_dozer",
                    "hauler", "mj_da45s", "k1m_hauler", "compactor", "compactor_wp12",
                    "compactor_wp20", "compactor_wp25", "compactor_wg20", "hooklift", "hooklift_paving"}) {
        String item{};
        item.data = const_cast<char*>(id);
        item.capacity = item.size = strlen(id);
        log << "Order " << id << std::endl;
        int slot = order(site, &item);
        if (slot < 0) return false;
        auto key = savedKey(slot);
        log << "Save key " << key << std::endl;
        if (key != id) return false;
        if (key == "mj_dl50" && !savedKey(slot + 1).empty()) return false;
        for (int pass = 0; pass < 2; ++pass) {
            Request request{};
            request.item.data = request.item.local;
            strcpy_s(request.item.local, key.c_str());
            request.item.size = key.size();
            request.name.data = request.name.local;
            request.flags = 2;
            Vec result{};
            restore(&result, site, &request);
            if (result.begin == result.end) return false;
            auto head = *reinterpret_cast<size_t*>(result.begin);
            key = savedKey(head);
            log << "Rebuilt " << head << " save key " << key << std::endl;
            if (key != id || head == size_t(slot) || savedKey(slot) != id) return false;
            auto machines = reinterpret_cast<char**>(roster.begin);
            if (*reinterpret_cast<void**>(machines[slot]) != *reinterpret_cast<void**>(machines[head])) return false;
            if (key == "mj_dl50") {
                auto spec = *reinterpret_cast<char**>(machines[head] + 0x10f0);
                if (!spec || *reinterpret_cast<float*>(spec + 0x904) != 3197.f ||
                    *reinterpret_cast<void**>(machines[head] + 0x1028)) return false;
                if (!restoreBucket(head, machines[head], spec)) return false;
            }
        }
    }
    auto stock = *reinterpret_cast<char**>(roster.begin);
    auto spec = *reinterpret_cast<char**>(stock + 0x10f0);
    return savedKey(0) == "large_loader" && spec && *reinterpret_cast<float*>(spec + 0x904) == 1670.f;
}
