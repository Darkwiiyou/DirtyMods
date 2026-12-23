// Access to Dirt Town's session object from inside the game process.
// The session is a local of the play loop: session = align32(rsp + B().loop_session), on the main
// thread's stack. Its depth there depends on how the site was entered, so it is found by a signature
// scan of that stack, not a fixed offset.
//
// Where the session keeps each figure depends on the game's build (public or staging branch): those
// offsets are in build.h, as B().balance and so on. In the public build (32f1c090b71d):
//   crew_pay 0x2BA0       std::vector<float>, world.toml [pay] crew
//   respawn_fee 0x2BB8    float, world.toml [respawn] fee
//   map_blocks 0x2B18     int x0, z0, nx, nz (in blocks)
//   block_m 0x38DC        float, metres per block
//   balance 0x111E8       double, dollars
//   total_sales 0x111F8   double, every load's payout added up
//   recovery_paid 0x11200 double;  recovery_list 0x11208 std::vector<double>
//   walker_base 0x14B90   size_t, machine number of player 0's walker
//   machines 0x14C60      std::vector<Machine*>, by machine number
//   local_player 0x15134  int;  controlled 0x1506C int, the machine the local player drives (their walker on foot)
#pragma once
#include "build.h"
#include <cstdint>
#include <cstddef>

namespace game {
    // offsets inside the game's objects: the same in every build the trainer knows
    namespace off {
        // Machine (vtable at +0): +0x08 std::string name; build-specific position getter (dvec4, hidden return)
        constexpr uintptr_t m_name = 0x08;
        // Walker (the player on foot), a Machine
        // the walker's own fields differ by build: B().w_pos, w_vel, w_yaw, w_seat, w_config
        // AvatarConfig
        constexpr uintptr_t a_walk = 0x0C, a_accel = 0x10, a_run = 0x14, a_sprint = 0x18, a_jump = 0x28;
        constexpr uintptr_t a_swim = 0x4C;
        // camera view (play loop local, pointer at rsp + B().loop_view): dvec3 pos, +0x20 yaw, +0x24 pitch, +0x28 fov
    }

    void Update();                 // once per frame: finds / re-validates the session
    uintptr_t Session();           // 0 when not found (menus, or layout changed)
    const char* Status();
    uintptr_t Exe();                                   // where dirttown.exe is loaded
    bool OnMainThread();           // the thread whose stack holds the session (the game's sim thread)

    // SEH-guarded raw access; Read/Write take a session offset, ReadAt/WriteAt an absolute address
    bool CopyIn(uintptr_t addr, void* dst, size_t n);
    bool CopyOut(uintptr_t addr, const void* src, size_t n);
    template <class T> bool ReadAt(uintptr_t addr, T& v) { return addr && CopyIn(addr, &v, sizeof v); }
    template <class T> bool WriteAt(uintptr_t addr, const T& v) { return addr && CopyOut(addr, &v, sizeof v); }
    inline uintptr_t FieldAddress(uintptr_t site, uintptr_t offset) {
        if (!site) return 0;
        const uintptr_t owner = offset >> 32;
        if (owner && (!ReadAt(site + owner, site) || site < 0x10000 ||
                      site > 0x7fffffff0000ull || site % alignof(uintptr_t))) return 0;
        return site + uint32_t(offset);
    }
    template <class T> bool Read(uintptr_t offset, T& v) { return ReadAt(FieldAddress(Session(), offset), v); }
    template <class T> bool Write(uintptr_t offset, const T& v) { return WriteAt(FieldAddress(Session(), offset), v); }
    // Staging4 stores a terminated path pointer. The next word belongs to a separate field.
    inline bool SitePath(uintptr_t (&path)[2]) {
        if (!B().site_path_cstr) return Read(B().site_path, path);
        if (!Read(B().site_path, path[0]) || !path[0] || path[0] > UINTPTR_MAX - 1024) return false;
        for (path[1] = 0; path[1] < 1024; ++path[1]) {
            char ch;
            if (!ReadAt(path[0] + path[1], ch)) return false;
            if (!ch) return path[1] != 0;
        }
        return false;
    }
    template<size_t N> bool ReadArrayAt(uintptr_t at, uintptr_t (&bounds)[N], size_t stride) {
        static_assert(N == 2 || N == 3);
        if (!ReadAt(at, bounds)) return false;
        if constexpr (N == 3) return ArrayBounds(B().counted_arrays,bounds[0],bounds[1],bounds[2],stride);
        return ArrayEnd(B().counted_arrays,bounds[0],bounds[1],stride);
    }
    template<size_t N> bool ReadArray(uintptr_t offset, uintptr_t (&bounds)[N], size_t stride) {
        return ReadArrayAt(FieldAddress(Session(), offset), bounds, stride);
    }
    // Each slot points at a placement record. On staging4 its first word is
    // a terminated ID and the next word contains unrelated placement fields.
    inline bool ReadMachineClass(size_t slot, char* out, size_t n) {
        uintptr_t rows[3]{}, record{}, text{};
        if (!out || !n || !ReadArray(B().classes, rows, sizeof(uintptr_t)) ||
            !rows[0] || rows[1] < rows[0] || rows[2] < rows[1] ||
            slot >= (rows[1]-rows[0])/sizeof(uintptr_t) ||
            !ReadAt(rows[0]+slot*sizeof(uintptr_t), record) || !record ||
            !ReadAt(record, text) || !text) return false;
        if (B().class_id_cstr) {
            if (text > UINTPTR_MAX - (n-1)) return false;
            for (size_t i=0; i<n; ++i) {
                if (!ReadAt(text+i, out[i])) break;
                if (!out[i]) return true;
            }
            out[0] = 0;
            return false;
        }
        size_t len{};
        if (record > UINTPTR_MAX-sizeof(uintptr_t) || !ReadAt(record+sizeof(uintptr_t), len) ||
            len >= n || !CopyIn(text, out, len)) return false;
        out[len] = 0;
        return true;
    }
    inline bool ReadDouble(uintptr_t offset, double& v) { return Read(offset, v); }
    inline bool WriteDouble(uintptr_t offset, double v) { return Write(offset, v); }

    struct Vec3 { double x = 0, y = 0, z = 0; };

    // machines
    size_t MachineCount();
    uintptr_t Machine(size_t i);                       // 0 for an empty slot
    bool MachineName(size_t i, char* out, size_t n);
    bool MachinePos(size_t i, Vec3& p);                // via the class's own position getter
    size_t PlayerMachine();                            // this player's walker's machine number
    bool ControlSlots(size_t& walker, size_t& active); // the walker is active on foot
    uintptr_t Walker();
    int Seat();                                        // machine number the player sits in, -1 on foot

    // world
    bool GroundHeight(double x, double z, float& y);   // terrain surface (the game's own, B().ground_height)
    bool MapRect(double& x0, double& z0, double& x1, double& z1);
    bool Camera(Vec3& pos, float& yaw, float& pitch, float* fovDeg = nullptr);  // forward = (sin y cos p, sin p, -cos y cos p)

    // the site's own machines (its roster, B().roster: the root of a map from machine number to the site's row)
    bool SiteSpot(size_t machine, Vec3& p, float& yawRad);   // where the site put it: x, z and heading (y is left alone)
    int Owner(size_t machine);                         // the player it belongs to (B().owners), -1 when unknown

    // the load-out's trucks (B().loadout_trucks: one record of 0xF0 bytes each, truck number at +0x40, its tipper at +0x44)
    int LoadoutTrucks(int trucks[], int tippers[], int max);
    // the game's own "truck leaves": sells what its tipper holds, takes truck and tipper off the site;
    // the load-out then puts the pair down again at the road's start, tipper on the hook
    bool LoadoutSendOut(size_t truck);

    // actions (main thread only: they run game code that touches physics)
    // PlaceMachineAt (B().place_at): what spawning, deliveries and summons use
    bool Place(size_t machine, const Vec3& p, float yaw);

    // the game's class of each machine
    bool MachineClass(size_t i, char* out, size_t n);  // "excavator", "rock_bucket"... (B().classes)

    // the depot: machines you own that are not on the map (what the station's "bring out" does)
    const char* CanBringOut(const char* cls);         // null when one of yours of that class is stowed
    int BringOut(const char* cls);                     // spawns it at the station, returns its number, -1 on failure
    bool Ready();                                      // the game is a build the trainer knows (build.h)
    bool PreviewMode();                                // tools\preview.exe draws the menu without the game
}
