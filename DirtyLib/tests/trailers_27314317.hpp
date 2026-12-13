#pragma once

// The disposable station fixture already imported all four MJ profile items.
// Exercise the lookup that precedes the game's trailer factory on delivery and reload.
static bool checkTrailers(uintptr_t base, std::ofstream& log) {
    auto allocator = *reinterpret_cast<uintptr_t**>(base + 0x1daf8d0);
    if (!allocator || !*allocator) return false;
    struct Table { char* object; void* owner; };
    alignas(32) static char site[0x12000]{};
    auto read = reinterpret_cast<Table*(*)(void*)>(base + 0xeab150);
    auto table = read(site);
    if (!table || !table->object) return false;
    auto rows = reinterpret_cast<Vec*>(table->object + 0x370);
    if (!rows->begin || rows->end < rows->begin || rows->end > rows->capacity ||
        (rows->end - rows->begin) % 0x290) return false;
    auto registry = reinterpret_cast<void*(*)()>(base + 0x3f5aa0)();
    auto lookup = reinterpret_cast<void*(*)(void*, String*)>(base + 0x3e8f30);
    auto profile = reinterpret_cast<void*(*)(void*, String*, String*, void*)>(base + 0xed4bf0);
    auto shape = reinterpret_cast<void*(*)(void*, void*, float, void*)>(base + 0x4f9b20);
    struct Expected { const char* id; float z; int boxes; };
    constexpr Expected trailers[] = {{"mjlb150",12.6f,4},{"mjsd50",12.f,0},{"mjpt14",11.5f,26}};
    for (auto expected : trailers) {
        String key{}, name{};
        key.data = key.local;
        strcpy_s(key.local, expected.id);
        key.size = strlen(key.local);
        name.data = name.local;
        if (!lookup(registry, &key)) return false;
        char* spec = nullptr;
        for (auto row = rows->begin; row != rows->end; row += 0x290) {
            auto& id = *reinterpret_cast<String*>(row + 0x50);
            if (id.size == key.size && !memcmp(id.data, key.data, key.size)) {
                if (spec) return false;
                spec = row;
            }
        }
        if (!spec) return false;
        auto eye = reinterpret_cast<float*>(spec);
        auto boxes = reinterpret_cast<Vec*>(spec + 0x130);
        auto plate = reinterpret_cast<float*>(spec + 0x180);
        auto half = reinterpret_cast<float*>(spec + 0x170);
        log << expected.id << " native eye " << eye[0] << " " << eye[1] << " " << eye[2]
            << " load boxes " << (boxes->begin ? (boxes->end - boxes->begin) / 64 : 0) << std::endl;
        if (eye[0] != 0 || eye[1] != 2.35f || eye[2] != expected.z ||
            plate[2] != eye[2] || std::abs(plate[1] - half[1] - eye[1]) > 0.001f ||
            (boxes->begin ? boxes->end - boxes->begin : 0) != expected.boxes * 64) return false;
        // Do not construct a profile vehicle on the partial site with an old DLL.
        if (*reinterpret_cast<unsigned char*>(profile) != 0xe9 ||
            profile(site, &key, &name, nullptr)) return false;
        log << expected.id << " skipped seated preview" << std::endl;
        alignas(32) void* compound[4]{};
        shape(compound, spec, 0.f, table->object + 0x20);
        if (!compound[0]) return false;
        log << expected.id << " built native frame collision" << std::endl;
    }
    return true;
}
