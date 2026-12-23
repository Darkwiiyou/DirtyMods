// Rebase the documented Valley snapshot fields into test-owned storage, then
// run the normal scene accessors against the installed build's selected layout.
#include "../src/game.h"
#include <windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <array>
#include <algorithm>
#include <limits>

namespace game {
    void SetOfflineGameImage(uintptr_t image);
    void PreviewSession(uintptr_t session);
}
void Log(const char*, ...) {}

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 2;
    HANDLE file = CreateFileW(argv[1], GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return 2;
    HANDLE mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY | SEC_IMAGE_NO_EXECUTE, 0, 0, nullptr);
    void* image = mapping ? MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0) : nullptr;
    if (!image) return 2;
    game::SetOfflineGameImage(reinterpret_cast<uintptr_t>(image));
    if (!std::strcmp(game::B().id, "9b728dc85f75") || !std::strcmp(game::B().id, "2d4db417ddf2") ||
        !std::strcmp(game::B().id, "a6b08be93651") || !std::strcmp(game::B().id, "6b14b4017d86")) {
        // Exercise the observed 21 -> 41 transition using the known layout.
        const auto& b=game::B();
        std::array<unsigned char,0x22000> session{};
        std::array<unsigned char,0x2000> walkerRecord{};
        std::array<uintptr_t,42> slots{};
        slots[21]=reinterpret_cast<uintptr_t>(walkerRecord.data());
        slots[41]=reinterpret_cast<uintptr_t>(image);
        uintptr_t begin=reinterpret_cast<uintptr_t>(slots.data());
        uintptr_t span[]={begin,begin+sizeof slots,begin+sizeof slots};
        auto store=[&](size_t offset,const auto& field){
            assert(offset && offset+sizeof field<=session.size());
            std::memcpy(session.data()+offset,&field,sizeof field);
        };
        store(b.machines,span);store(b.walker_base,size_t(20));store(b.local_player,1);
        game::PreviewSession(reinterpret_cast<uintptr_t>(session.data()));
        int noSeat=-1;
        assert(b.w_seat+sizeof noSeat<=walkerRecord.size());
        std::memcpy(walkerRecord.data()+b.w_seat,&noSeat,sizeof noSeat);
        size_t walker,active;
        store(b.controlled,21);assert(game::ControlSlots(walker,active) && walker==21 && active==21);
        store(b.controlled,41);assert(game::ControlSlots(walker,active) && walker==21 && active==41);
        assert(game::Seat()==41);
        store(b.controlled,-1);
        int seated=41;
        std::memcpy(walkerRecord.data()+b.w_seat,&seated,sizeof seated);
        assert(game::Seat()==41);
        std::memcpy(walkerRecord.data()+b.w_seat,&noSeat,sizeof noSeat);
        assert(game::Seat()==-1);
        for(int bad:{3,72,-1}) {store(b.controlled,bad);assert(!game::ControlSlots(walker,active));}
        store(b.walker_base,SIZE_MAX);assert(game::PlayerMachine()==SIZE_MAX);
        store(b.walker_base,size_t(20));store(b.local_player,-1);assert(game::PlayerMachine()==SIZE_MAX);
        std::puts("Known layout: walker 21 to dozer 41; missing, empty and invalid targets rejected.");
        return 0;
    }
    if (std::strcmp(game::B().id, "d688fe6ae923")) {
        std::puts("This scene fixture is for Steam staging 27212622.");
        return 2;
    }
    const auto& build = game::B();
    assert(game::Fn(build.cell_at) != 0);
    assert(game::FullRuntimeSupported() && !game::CurrentMenuBuild());
    assert(game::Fn(build.put_cell) && game::Fn(build.place_at) && game::Fn(build.discharge));

    // Offsets here describe the saved sample, independently of the profile.
    // Model the play-loop frame and its aligned session using the Valley snapshot.
    alignas(32) std::array<unsigned char, 0x55000> frame{};
    auto* session = frame.data() + 0x1aea0;
    auto store = [&](size_t at, const auto& field) {
        std::memcpy(session + at, &field, sizeof field);
    };
    const char* names[] = {"dozer","hauler","truck","excavator","dirtbike","feeder","hooklift",nullptr,
        "large_loader_2","large_loader_2_bucket","wheeled_crusher","pipe","pipe_2","pipe_3","breaker",
        "rock_claw","truck_forward_station","hooklift_tipper",nullptr,"excavator_own_bucket","walker",
        "walker_2","walker_3","walker_4","walker_5","walker_6","walker_7","walker_8","excavator_2"};
    struct MachineNameRecord { uintptr_t unused; const char* name; size_t length; };
    std::array<MachineNameRecord, std::size(names)> machines{};
    std::array<MachineNameRecord*, std::size(names)> slots{};
    for (size_t i = 0; i < slots.size(); ++i) {
        if (!names[i]) continue;
        machines[i] = {0, names[i], std::strlen(names[i])};
        slots[i] = &machines[i];
    }
    auto begin = reinterpret_cast<uintptr_t>(slots.data());
    auto end = begin + sizeof slots;
    uintptr_t roster[] = {begin, end, end};
    store(0x15290, roster);
    int valley[] = {-896, -2592, 2720, 3712};
    store(0x2b98, valley);
    store(0x397c, 0.25f);
    float rates[] = {1.0f, 1.5f, 1.75f, 2.0f};
    const auto firstRate = reinterpret_cast<uintptr_t>(rates);
    uintptr_t crew[] = {firstRate, firstRate + sizeof rates, firstRate + sizeof rates};
    store(0x2c20, crew);
    store(0x117e8, 3847.57);
    const double eye[] = {357.78118019131796,34.65150663120313,204.31329662762764};
    const float angles[] = {0.36728239f,-0.45693064f,55.f};
    store(0x35880, eye);
    store(0x358a0, angles);
    const auto view = reinterpret_cast<uintptr_t>(session + 0x35880);
    std::memcpy(frame.data() + 0x760, &view, sizeof view);
    size_t walker,active;
    store(0x151c0, size_t(20));
    store(0x15734, 0);
    store(0x1567c, 20);
    game::Update();
    assert(game::Session() == reinterpret_cast<uintptr_t>(session));
    assert(game::OnMainThread());
    game::Vec3 camera;
    float yaw, pitch, fov;
    assert(game::Camera(camera, yaw, pitch, &fov));
    assert(camera.x == eye[0] && camera.y == eye[1] && camera.z == eye[2]);
    assert(yaw == angles[0] && pitch == angles[1] && fov == 55.f);
    assert(game::ControlSlots(walker, active) && walker == 20 && active == 20);
    store(0x15734, 1);
    store(0x1567c, 21);
    assert(game::ControlSlots(walker, active) && walker == 21 && active == 21);
    std::array<MachineNameRecord*,42> seated{};
    std::copy(slots.begin(), slots.end(), seated.begin());
    seated[41] = &machines[0];
    const auto seatedBegin = reinterpret_cast<uintptr_t>(seated.data());
    uintptr_t seatedRoster[] = {seatedBegin, seatedBegin + sizeof seated, seatedBegin + sizeof seated};
    store(0x15290, seatedRoster);
    store(0x1567c, 41);
    assert(game::ControlSlots(walker, active) && walker == 21 && active == 41);
    store(0x1567c, 7);
    assert(!game::ControlSlots(walker, active));
    store(0x15734, -1);
    assert(game::PlayerMachine() == SIZE_MAX);
    store(0x15290, roster);
    double x0, z0, x1, z1;
    assert(game::MapRect(x0,z0,x1,z1) && x0 == -224 && z0 == -648 && x1 == 456 && z1 == 280);
    assert(game::MachineCount() == slots.size());
    for (size_t i = 0; i < slots.size(); ++i) {
        char name[64];
        const bool found = game::MachineName(i, name, sizeof name);
        assert(found == (names[i] != nullptr));
        if (found) assert(!std::strcmp(name, names[i]));
    }
    // A site change may reuse the same session address.
    int hill[] = {0, -384, 512, 1056};
    store(0x2b98, hill);
    assert(game::MapRect(x0,z0,x1,z1) && x0 == 0 && z0 == -96 && x1 == 128 && z1 == 168);
    roster[1] -= 1;
    store(0x15290, roster);
    assert(game::MachineCount() == 0);
    store(0x397c, std::numeric_limits<float>::infinity());
    assert(!game::MapRect(x0,z0,x1,z1));
    game::Update();
    assert(!game::Session());
    UnmapViewOfFile(image);
    CloseHandle(mapping);
    CloseHandle(file);
    std::puts("Current build: session acquire/release, Valley camera and FOV, player/vehicle transition, both map bounds and 29 Valley slots passed.");
}
