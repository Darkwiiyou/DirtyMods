// Run the real vehicle finder on the layouts seen in the staging3 yard.
#include "../src/feature.h"
#undef REGISTER_FEATURE
#define REGISTER_FEATURE(T)
#include "../src/features/vehicle.cpp"
#include "../src/staging_27427751.h"
#include "../src/staging_27489676.h"
#include <cassert>

namespace game {
    uintptr_t slots[2];
    size_t MachineCount() { return 2; }
    uintptr_t Machine(size_t i) { return slots[i]; }
    bool MachineName(size_t, char* out, size_t n) { strcpy_s(out, n, "fixture"); return true; }
    bool MachineClass(size_t i, char* out, size_t n) { return MachineName(i, out, n); }
    Build profile = kStaging27427751;
    const Build& B() { return profile; }
    uintptr_t Exe() { return 0x140000000ull; }
    bool CopyIn(uintptr_t a, void* dst, size_t n) { memcpy(dst, (void*)a, n); return true; }
    bool CopyOut(uintptr_t a, const void* src, size_t n) { memcpy((void*)a, src, n); return true; }
}

struct Fixture {
    uintptr_t machine[0x1C00 / 8]{};
    alignas(8) float spec[0xE00 / 4]{};
    uintptr_t addr() { return uintptr_t(machine); }
    float& at(size_t off) { return spec[off / 4]; }
    void hauler() {
        const auto& d = game::B().formatDrive;
        machine[0] = game::Exe() + d.table;
        machine[d.definition / 8] = uintptr_t(spec);
        ((unsigned char*)spec)[d.wheels] = 1;
        at(d.engine+d.pull) = 150000; at(d.engine+d.power) = 170000;
        at(d.engine+d.speed) = 14; at(d.engine+d.brakeRise) = 0.1f;
    }
    void paving() {
        const auto& hook = game::B().hooklift;
        machine[0] = game::Exe() + hook.table;
        machine[hook.definition / 8] = uintptr_t(spec);
        at(hook.torque) = 2000; at(hook.torque+4) = 2100; at(hook.torque+8) = 600;
        at(hook.steering) = 35; at(hook.steering+4) = 1;
        at(hook.steering+hook.brake) = 9000; at(hook.steering+hook.speed) = 22;
    }
};

// Preview and yard data can put a float where the fallback scan expects an address.
static bool checkProbe() {
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    auto page = static_cast<unsigned char*>(VirtualAlloc(nullptr, info.dwPageSize * 2,
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    if (!page) return false;
    DWORD previous;
    auto boundary = page + info.dwPageSize;
    bool ok = VirtualProtect(boundary, info.dwPageSize, PAGE_NOACCESS, &previous) != FALSE;
    unsigned char buf[512];
    __try {
        boundary[-1] = 73;
        ok = ok && ReadSome(uintptr_t(boundary), buf, sizeof buf) == 0 &&
             ReadSome(uintptr_t(boundary - 256), buf, sizeof buf) == 256 && buf[255] == 73;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = false;
    }
    VirtualFree(page, 0, MEM_RELEASE);
    return ok;
}

// The last slots in the scan can fall past the end of a short attachment.
static bool scanShortRecord(uintptr_t machine, Drive& drive, std::vector<uintptr_t>& taken) {
    __try {
        Find(machine, drive, taken, taken);
        return drive.fields.empty();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static bool checkShortRecord() {
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    const size_t size = info.dwPageSize;
    auto page = static_cast<unsigned char*>(VirtualAlloc(nullptr, size * 2, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    if (!page) return false;
    DWORD previous;
    *reinterpret_cast<uintptr_t*>(page) = game::Exe() + 0x1F26A10;
    Drive drive;
    std::vector<uintptr_t> taken;
    bool ok = VirtualProtect(page + size, size, PAGE_NOACCESS, &previous) &&
              scanShortRecord(uintptr_t(page), drive, taken);
    VirtualFree(page, 0, MEM_RELEASE);
    return ok;
}

int checkDrive(const game::Build& profile) {
    game::profile = profile;
    const auto& d = profile.formatDrive;
    const auto& hook = profile.hooklift;
    if (!checkShortRecord()) { puts("FAIL scan ran past short attachment"); return 1; }
    puts("PASS short attachment scan");
    if (!checkProbe()) { puts("FAIL vehicle scan read an inaccessible page"); return 1; }
    puts("PASS vehicle scan stops at unreadable pages");
    Fixture red, blue, truck;
    red.hauler(); blue.hauler(); truck.paving();
    Drive r, b, t;
    std::vector<uintptr_t> taken;
    Find(red.addr(), r, taken);
    Find(blue.addr(), b, taken);
    Find(truck.addr(), t, taken);
    printf("Vehicle fields: red %zu/4, blue %zu/4, paving %zu/3\n", r.fields.size(), b.fields.size(), t.fields.size());
    if (r.fields.size() != 4 || b.fields.size() != 4 || t.fields.size() != 3) return 1;
    float fast[] = {2, 2, 2};
    Fixture another;
    another.hauler();
    another.machine[d.definition / 8] = uintptr_t(red.spec);
    Drive shared;
    Find(another.addr(), shared, taken);
    assert(shared.fields.empty() && r.SharesSpec(another.addr()) && !r.SharesSpec(blue.addr()));
    for (int i = 0; i < 2; ++i) {
        ApplyDrive(r, fast, 3, false);
        ApplyDrive(b, fast, 1, false);
        ApplyDrive(t, fast, 3, false);
        assert(red.at(d.engine+d.pull) == 900000 && red.at(d.engine+d.power) == 1020000 && red.at(d.engine+d.speed) == 84);
        assert(red.at(d.engine+d.brakeRise) == 0.05f && blue.at(d.engine+d.brakeRise) == 0.05f);
        assert(blue.at(d.engine+d.pull) == 300000 && blue.at(d.engine+d.power) == 340000 && blue.at(d.engine+d.speed) == 28);
        assert(truck.at(hook.torque) == 12000 && truck.at(hook.steering+hook.speed) == 132 && truck.at(hook.steering+hook.brake) == 18000);
        assert(truck.at(hook.torque+4) == 2100 && truck.at(hook.torque+8) == 600);
    }
    ApplyDrive(r, fast, 1, false);
    ApplyDrive(t, fast, 1, false);
    assert(red.at(d.engine+d.speed) == 28 && truck.at(hook.torque) == 4000);
    ApplyDrive(r, fast, 1, true);
    assert(red.at(d.engine+d.pull) == 150000 && red.at(d.engine+d.power) == 170000 && red.at(d.engine+d.speed) == 14 && red.at(d.engine+d.brakeRise) == 0.1f);
    blue.at(d.engine+d.speed) = 12; // User reloaded a spec while the slider was active.
    ApplyDrive(b, fast, 1, false);
    assert(blue.at(d.engine+d.speed) == 24);
    blue.machine[d.definition / 8] = uintptr_t(red.spec);
    ApplyDrive(b, fast, 3, false);
    assert(blue.at(d.engine+d.speed) == 24 && red.at(d.engine+d.speed) == 14);
    GiveBack(b);
    GiveBack(t);
    assert(blue.at(d.engine+d.speed) == 12 && truck.at(hook.torque) == 2000 && truck.at(hook.steering+hook.speed) == 22 && truck.at(hook.steering+hook.brake) == 9000);

    Fixture other;
    other.hauler();
    // A trailer can hold a reference to a plausible drive. Never scan it as a truck.
    other.machine[hook.definition / 8] = uintptr_t(truck.spec);
    other.at(d.wheels) = 0;
    taken.clear();
    Find(other.addr(), shared, taken);
    assert(shared.fields.empty());
    other.hauler();
    other.at(d.engine+d.speed) = NAN;
    Find(other.addr(), shared, taken);
    assert(shared.fields.empty());
    other.hauler();
    other.at(d.engine+d.brakeRise) = 0;
    Find(other.addr(), shared, taken);
    ApplyDrive(shared, fast, 1, false);
    assert(other.at(d.engine+d.brakeRise) == 0);
    GiveBack(shared);
    other.at(d.wheels) = 0;
    ((unsigned char*)other.spec)[d.hydro] = 1;
    other.at(d.engine+d.pull) = 279000; other.at(d.engine+d.power) = 370000; other.at(d.engine+d.speed) = 15.2222f;
    taken.clear();
    Find(other.addr(), shared, taken);
    assert(shared.fields.size() == 4);
    ApplyDrive(shared, fast, 1, false);
    assert(other.at(d.engine+d.pull) == 558000 && other.at(d.engine+d.power) == 740000);
    GiveBack(shared);
    ((unsigned char*)other.spec)[d.wheels] = 1;
    taken.clear();
    Find(other.addr(), shared, taken);
    assert(shared.fields.empty());
    // An unrelated loader can see the hooklift spec in its scan window.
    Fixture loader;
    loader.machine[0] = game::Exe() + 0x1F29A10;
    loader.machine[0xF00 / 8] = uintptr_t(truck.spec);
    loader.machine[0xF08 / 8] = uintptr_t(loader.spec);
    loader.at(0x20) = 2000; loader.at(0x24) = 1800; loader.at(0x28) = 700;
    loader.at(0x2C) = 243000; loader.at(0x30) = 194000; loader.at(0x34) = 14;
    for (int order = 0; order < 3; ++order) {
        std::map<size_t, Drive> drives;
        size_t l = order == 1 ? 1 : 0, h = 1 - l;
        game::slots[l] = loader.addr();
        game::slots[h] = order == 2 ? 0 : truck.addr();
        ScanDrives(drives);
        if (order == 2) {
            ApplyDrive(drives.at(l), fast, 3, false);
            game::slots[h] = truck.addr();
            ScanDrives(drives);
        }
        printf("Scan %d: loader %zu/3, hooklift %zu/3\n", order, drives.at(l).fields.size(), drives.at(h).fields.size());
        if (drives.at(l).fields.size() != 3 || drives.at(h).fields.size() != 3) return 1;
        ApplyDrive(drives.at(l), fast, 3, false);
        ApplyDrive(drives.at(h), fast, 1, false);
        assert(loader.at(0x34) == 84 && truck.at(hook.steering+hook.speed) == 44 && truck.at(hook.steering+hook.brake) == 18000);
        ApplyDrive(drives.at(l), fast, 1, false);
        ApplyDrive(drives.at(h), fast, 3, false);
        assert(loader.at(0x34) == 28 && truck.at(hook.steering+hook.speed) == 132 && truck.at(hook.torque) == 12000);
        GiveBack(drives.at(l)); GiveBack(drives.at(h));
        assert(truck.at(hook.steering+hook.speed) == 22 && loader.at(0x34) == 14 && truck.at(hook.torque) == 2000);
    }
    DriveRoster roster;
    game::slots[0] = red.addr();
    game::slots[1] = loader.addr();
    assert(roster.Changed());
    for (int tick = 0; tick < 100; ++tick) assert(!roster.Changed());
    game::slots[1] = truck.addr();
    assert(roster.Changed() && !roster.Changed());
    red.machine[d.definition / 8] = uintptr_t(blue.spec);
    assert(roster.Changed() && !roster.Changed());
    game::slots[0] = 0;
    assert(roster.Changed() && !roster.Changed());
    puts("PASS 100 unchanged yard checks, replacement, definition change and removal");
    game::profile = {};
    taken.clear();
    Find(red.addr(), shared, taken);
    assert(shared.fields.empty());
    puts("Vehicle tuning, shared drive, boost and restore passed");
    return 0;
}

int main() {
    return checkDrive(kStaging27427751) || checkDrive(kStaging27489676);
}
