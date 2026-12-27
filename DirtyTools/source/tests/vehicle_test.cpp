// Run the real vehicle finder on the layouts seen in the staging3 yard.
#include "../src/feature.h"
#undef REGISTER_FEATURE
#define REGISTER_FEATURE(T)
#include "../src/features/vehicle.cpp"
#include "../src/staging_27427751.h"
#include "../src/staging_27634278.h"
#include "../src/staging_27700264.h"
#include "../src/staging_27678834.h"
#include "../src/staging_27601761.h"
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
    uintptr_t machine[0x1E00 / 8]{};
    alignas(8) float spec[0x1100 / 4]{};
    uintptr_t addr() { return uintptr_t(machine); }
    float& at(size_t off) { return spec[off / 4]; }
    void hauler() {
        machine[0] = game::Exe() + 0x1F273D0;
        machine[0x1970 / 8] = uintptr_t(spec);
        ((unsigned char*)spec)[0xC80] = 1;
        at(0x100) = 2100; at(0x104) = 700;
        at(0x108) = 150000; at(0x10C) = 170000; at(0x110) = 14; at(0x11C) = 0.1f;
    }
    void paving() {
        machine[0] = game::Exe() + 0x1F2AE40;
        machine[0xFF0 / 8] = uintptr_t(spec);
        at(0x5C) = 2000; at(0x60) = 2100; at(0x64) = 600;
        at(0x404) = 35; at(0x408) = 1; at(0x40C) = 9000; at(0x410) = 22;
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

static void checkStaging4(const game::Build& build, uintptr_t hooklift, uintptr_t vehicle) {
    game::profile = build;
    Fixture bike, truck, imported;
    bike.machine[0] = game::Exe();
    bike.machine[build.bike_tuning/8] = uintptr_t(bike.spec);
    bike.at(0x350)=160; bike.at(0x354)=1.5f; bike.at(0x358)=500; bike.at(0x35c)=800;
    bike.at(0x3b4)=1234; bike.at(0x3cc)=8000;
    truck.machine[0] = game::Exe()+hooklift;
    truck.machine[(hooklift == 0x1e78c30 || hooklift == 0x1d207f0 ? 0x1060 : 0x1068)/8] = uintptr_t(truck.spec);
    truck.at(0x180)=2000; truck.at(0x404)=35; truck.at(0x40c)=9000; truck.at(0x410)=22;
    imported.machine[0] = game::Exe()+vehicle;
    imported.machine[0x1d70/8] = uintptr_t(imported.spec);
    reinterpret_cast<unsigned char*>(imported.spec)[build.formatDrive.wheels]=1;
    imported.at(0x144)=150000; imported.at(0x148)=170000; imported.at(0x14c)=14; imported.at(0x158)=0.1f;
    float scale[]={2,2,2};
    std::vector<uintptr_t> taken;
    for (auto fixture : {&bike,&truck,&imported}) {
        Drive drive;
        Find(fixture->addr(),drive,taken);
        assert(drive.fields.size()==(fixture==&imported ? 4 : 3));
        ApplyDrive(drive,scale,1,false);
    }
    assert(bike.at(0x3cc)==16000 && bike.at(0x3b4)==1234 && bike.at(0x35c)==1600);
    assert(truck.at(0x180)==4000 && truck.at(0x410)==44 && truck.at(0x40c)==18000);
    assert(imported.at(0x144)==300000 && imported.at(0x148)==340000 && imported.at(0x158)==0.05f);
    game::profile = kStaging27427751;
    puts("PASS staging bike, geared truck and Format 2 drive");
}

int main() {
    checkStaging4(kStaging27601761,0x1e6af80,0x1e672d0);
    checkStaging4(kStaging27634278,0x1e92400,0x1e8e750);
    checkStaging4(kStaging27700264,0x1d207f0,0x1d1cb60);
    checkStaging4(kStaging27678834,0x1e78c30,0x1e74fd0);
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
    another.machine[0x1970 / 8] = uintptr_t(red.spec);
    Drive shared;
    Find(another.addr(), shared, taken);
    assert(shared.fields.empty() && r.SharesSpec(another.addr()) && !r.SharesSpec(blue.addr()));
    for (int i = 0; i < 2; ++i) {
        ApplyDrive(r, fast, 3, false);
        ApplyDrive(b, fast, 1, false);
        ApplyDrive(t, fast, 3, false);
        assert(red.at(0x108) == 900000 && red.at(0x10C) == 1020000 && red.at(0x110) == 84);
        assert(red.at(0x11C) == 0.05f && blue.at(0x11C) == 0.05f);
        assert(blue.at(0x108) == 300000 && blue.at(0x10C) == 340000 && blue.at(0x110) == 28);
        assert(truck.at(0x5C) == 12000 && truck.at(0x410) == 132 && truck.at(0x40C) == 18000);
        assert(truck.at(0x60) == 2100 && truck.at(0x64) == 600);
    }
    ApplyDrive(r, fast, 1, false);
    ApplyDrive(t, fast, 1, false);
    assert(red.at(0x110) == 28 && truck.at(0x5C) == 4000);
    ApplyDrive(r, fast, 1, true);
    assert(red.at(0x108) == 150000 && red.at(0x10C) == 170000 && red.at(0x110) == 14 && red.at(0x11C) == 0.1f);
    blue.at(0x110) = 12; // User reloaded a spec while the slider was active.
    ApplyDrive(b, fast, 1, false);
    assert(blue.at(0x110) == 24);
    blue.machine[0x1970 / 8] = uintptr_t(red.spec);
    ApplyDrive(b, fast, 3, false);
    assert(blue.at(0x110) == 24 && red.at(0x110) == 14);
    GiveBack(b);
    GiveBack(t);
    assert(blue.at(0x110) == 12 && truck.at(0x5C) == 2000 && truck.at(0x410) == 22 && truck.at(0x40C) == 9000);

    Fixture other;
    other.hauler();
    // A trailer can hold a reference to a plausible drive. Never scan it as a truck.
    other.machine[0xFF0 / 8] = uintptr_t(truck.spec);
    other.at(0xC80) = 0;
    taken.clear();
    Find(other.addr(), shared, taken);
    assert(shared.fields.empty());
    other.hauler();
    other.at(0x110) = NAN;
    Find(other.addr(), shared, taken);
    assert(shared.fields.empty());
    other.hauler();
    other.at(0x11C) = 0;
    Find(other.addr(), shared, taken);
    ApplyDrive(shared, fast, 1, false);
    assert(other.at(0x11C) == 0);
    GiveBack(shared);
    other.at(0xC80) = 0;
    ((unsigned char*)other.spec)[0xC18] = 1;
    other.at(0x108) = 279000; other.at(0x10C) = 370000; other.at(0x110) = 15.2222f;
    taken.clear();
    Find(other.addr(), shared, taken);
    assert(shared.fields.size() == 4);
    ApplyDrive(shared, fast, 1, false);
    assert(other.at(0x108) == 558000 && other.at(0x10C) == 740000);
    GiveBack(shared);
    ((unsigned char*)other.spec)[0xC80] = 1;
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
        assert(loader.at(0x34) == 84 && truck.at(0x410) == 44 && truck.at(0x40C) == 18000);
        ApplyDrive(drives.at(l), fast, 1, false);
        ApplyDrive(drives.at(h), fast, 3, false);
        assert(loader.at(0x34) == 28 && truck.at(0x410) == 132 && truck.at(0x5C) == 12000);
        GiveBack(drives.at(l)); GiveBack(drives.at(h));
        assert(truck.at(0x410) == 22 && loader.at(0x34) == 14 && truck.at(0x5C) == 2000);
    }
    DriveRoster roster;
    game::slots[0] = red.addr();
    game::slots[1] = loader.addr();
    assert(roster.Changed());
    for (int tick = 0; tick < 100; ++tick) assert(!roster.Changed());
    game::slots[1] = truck.addr();
    assert(roster.Changed() && !roster.Changed());
    red.machine[0x1970 / 8] = uintptr_t(blue.spec);
    assert(roster.Changed() && !roster.Changed());
    game::slots[0] = 0;
    assert(roster.Changed() && !roster.Changed());
    puts("PASS 100 unchanged yard checks, replacement, definition change and removal");
    game::profile = {};
    taken.clear();
    Find(red.addr(), shared, taken);
    assert(shared.fields.empty());
    puts("Vehicle tuning, shared drive, boost and restore passed");
}
