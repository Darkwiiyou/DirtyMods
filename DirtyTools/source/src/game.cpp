#include "game.h"
#include "features/multiplayer.h"
#include "features/restore_snapshot.h"
#include "log.h"
#include <windows.h>
#include <tlhelp32.h>
#include <winternl.h>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
    uintptr_t g_session = 0;
    char g_status[160] = "not attached";
    ULONGLONG g_lastSearch = 0;
    DWORD g_mainTid = 0;
    uintptr_t g_stackLo = 0, g_stackHi = 0;            // main thread stack, committed part
    uintptr_t g_exe = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));

    // The game's routines used here (build.h has each build's address and first 16 bytes; game::Fn
    // checks them, so after a game update the call is switched off instead of crashing the game):
    //   B().can_spawn  const char*(session, int player, const string& cls): why not, or null
    //   B().spawn      int(session, const string& cls): out of the depot
    //   B().classes    session: placement pointers indexed by machine slot

    // libstdc++ std::string and std::vector<std::string>, as the game's code expects them
    struct GStr { const char* p; size_t len; union { char buf[16]; size_t cap; }; };
    using CanSpawnFn = const char*(*)(void* session, int player, const GStr* cls);
    using SpawnFn = int(*)(void* session, const GStr* cls);

    // a string the game can read (short names only: they fit the in-place buffer)
    bool MakeStr(GStr& s, const char* text) {
        size_t len = strlen(text);
        if (len >= 16) return false;
        s = {}; s.len = len; memcpy(s.buf, text, len + 1); s.p = s.buf;
        return true;
    }

    bool SpawnReady() { return game::Fn(game::B().can_spawn) && game::Fn(game::B().spawn); }

    using PlaceFn = void(*)(void* session, size_t machine, const double* pos, float yaw, void* opt);
    using GroundFn = float(*)(void* session, float x, float z);
    using PosFn = void*(*)(double* out, void* machine);

    using NtQIT = LONG(NTAPI*)(HANDLE, int, PVOID, ULONG, PULONG);
    struct TBI { LONG ExitStatus; PVOID Teb; CLIENT_ID Cid; ULONG_PTR Affinity; LONG Prio, BasePrio; };

    // the earliest-created thread is the game's main thread
    bool FindMainThread() {
        static auto q = reinterpret_cast<NtQIT>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread"));
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        if (snap == INVALID_HANDLE_VALUE) return false;
        THREADENTRY32 te{ sizeof(te) };
        ULONGLONG best = ~0ull;
        const DWORD pid = GetCurrentProcessId();
        for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
            if (te.th32OwnerProcessID != pid) continue;
            HANDLE th = OpenThread(THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
            if (!th) continue;
            FILETIME c, e, k, u;
            TBI tbi{};
            if (GetThreadTimes(th, &c, &e, &k, &u) && q && q(th, 0, &tbi, sizeof(tbi), nullptr) == 0 && tbi.Teb) {
                ULONGLONG created = (ULONGLONG(c.dwHighDateTime) << 32) | c.dwLowDateTime;
                if (created < best) {
                    auto tib = reinterpret_cast<NT_TIB*>(tbi.Teb);
                    best = created; g_mainTid = te.th32ThreadID;
                    g_stackHi = reinterpret_cast<uintptr_t>(tib->StackBase);
                    g_stackLo = reinterpret_cast<uintptr_t>(tib->StackLimit);
                }
            }
            CloseHandle(th);
        }
        CloseHandle(snap);
        return g_mainTid != 0;
    }

    bool Vec(uintptr_t at, uintptr_t& b, uintptr_t& e, size_t stride, bool counted) {
        b = *reinterpret_cast<uintptr_t*>(at); e = *reinterpret_cast<uintptr_t*>(at + 8);
        if (counted && (e > *reinterpret_cast<const uintptr_t*>(at + 16) ||
                        !game::ArrayEnd(true,b,e,stride))) return false;
        return b <= e && (b != 0 || e == 0);
    }

    // Menu previews can leave plausible vector lengths next to invalid pointers.
    // Read candidate fields from our own process without faulting on unmapped pages.
    template<class T>
    bool Probe(uintptr_t at, T& value) {
        return at && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at),
                                       &value, sizeof(value), nullptr) != FALSE;
    }

    bool Sane(uintptr_t s) {
        __try {
            uintptr_t b, e;
            const game::Build& L = game::B();
            if (!Vec(s + L.machines, b, e, 8, L.counted_arrays) || !b || (e - b) % 8 || e - b > 8 * 1024) return false;
            const uintptr_t machines = b;
            if (machines % alignof(uintptr_t) || (!L.counted_arrays && e > *reinterpret_cast<const uintptr_t*>(s + L.machines + 16))) return false;
            size_t n = (e - b) / 8;
            size_t wb = *reinterpret_cast<size_t*>(s + L.walker_base);
            int lp = *reinterpret_cast<int*>(s + L.local_player);
            if (lp < 0 || lp > 15 || wb >= n || size_t(lp) >= n - wb) return false;
            if (!Vec(s + L.crew_pay, b, e, 4, L.counted_arrays) || !b || e == b || (e - b) % 4 || e - b > 64) return false;
            const auto recovery = game::FieldAddress(s, L.recovery_list);
            const auto balance = game::FieldAddress(s, L.balance);
            if (!recovery || !balance || !Vec(recovery, b, e, 8, L.counted_arrays) || (e - b) % 8) return false;
            double bal = *reinterpret_cast<double*>(balance);
            if (!std::isfinite(bal) || std::fabs(bal) > 1e12) return false;
            uintptr_t walker;
            if (!Probe(machines + (wb + lp) * sizeof(uintptr_t), walker) ||
                !walker || walker > UINTPTR_MAX - game::off::m_name) return false;
            struct { uintptr_t text; size_t length; } name;
            char prefix[6];
            return Probe(walker + game::off::m_name, name) && name.length >= sizeof(prefix) && name.length < 16 &&
                   Probe(name.text, prefix) && !memcmp(prefix, "walker", sizeof(prefix));
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    uintptr_t Scan() {
        if (!g_stackHi || !g_stackLo) return 0;
        const uintptr_t need = 0x16A00;                // past the session's figures the scan checks
        for (uintptr_t s = (g_stackHi - need) & ~uintptr_t(31); s >= g_stackLo; s -= 32)
            if (Sane(s)) return s;
        return 0;
    }

    // The existing Present callback runs here on the loading screen. Check the
    // profile's stage-6 call and its exact return PC. A later frame would include
    // saved edits. Never take a snapshot on a timer or at first brush use.
    bool BeforeSaveOverlay() {
        const auto stage=game::Fn(game::B().terrain_loading);
        if (!stage) return false;
        void* frames[32];
        const auto n=CaptureStackBackTrace(0,32,frames,nullptr);
        for (unsigned i=0;i<n;++i)
            if (reinterpret_cast<uintptr_t>(frames[i])==stage+13) return true;
        return false;
    }

    bool InStack(uintptr_t p) { return p >= g_stackLo && p < g_stackHi; }
}

namespace game {
    void Update() {
        if (g_session && Sane(g_session)) return;
        ULONGLONG now = GetTickCount64();
        if (g_session) {                               // the site is gone: every feature sees "no site" for a while
            earth::originalTerrain.clear();
            g_session = 0;                             // before the next one is looked for, so nothing of the old one
            g_lastSearch = now;                        // is carried into it
            snprintf(g_status, sizeof g_status, "no site loaded");
            return;
        }
        const bool capture=OnMainThread() && Ready() && BeforeSaveOverlay();
        if (!capture && now - g_lastSearch < 1000) return;         // stack scan is not free; retry once a second
        g_lastSearch = now;
        // a game build the trainer does not know keeps its figures in other places: writing to the known
        // ones could break the site, so the trainer leaves the game alone until it is updated
        if (!Ready()) {
            snprintf(g_status, sizeof g_status, "this game build is not one the trainer knows: the trainer stays off");
            static bool told = false;
            if (!told) { told = true; Log("%s (%s)", g_status, BuildName()); }
            return;
        }
        if (!FindMainThread()) { snprintf(g_status, sizeof g_status, "main thread not found"); return; }
        uintptr_t s = Scan();
        if (!s) { snprintf(g_status, sizeof g_status, "no site loaded"); return; }
        g_session = s;
        if (capture) {
            MEMORYSTATUSEX mem{sizeof mem};
            // Limit the copy to 512 MiB and a quarter of available physical memory.
            const size_t budget=GlobalMemoryStatusEx(&mem)
                ? (std::min<size_t>)(512ull<<20,mem.ullAvailPhys/4) : 0;
            const auto start=GetTickCount64();
            if (earth::originalTerrain.capture(s,budget))
                Log("Restore: cached %zu original cells before the save overlay in %llu ms.",
                    earth::originalTerrain.bytes()/sizeof(earth::Cell),GetTickCount64()-start);
            else Log("Restore: original grid unavailable at site load.");
        }
        snprintf(g_status, sizeof g_status, "session at stack top - 0x%llX", static_cast<unsigned long long>(g_stackHi - s));
    }

    uintptr_t Session() { return g_session; }
#ifdef DT_PREVIEW
    void PreviewSession(uintptr_t s) { g_session = s; }   // tools\preview.cpp: a stand-in session
    bool PreviewMode() { return true; }
#else
    bool PreviewMode() { return false; }
#endif
    const char* Status() { return g_status; }
    uintptr_t Exe() { return g_exe; }
    bool OnMainThread() { return g_mainTid && GetCurrentThreadId() == g_mainTid; }

    bool CopyIn(uintptr_t addr, void* dst, size_t n) {
        __try { memcpy(dst, reinterpret_cast<const void*>(addr), n); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    bool CopyOut(uintptr_t addr, const void* src, size_t n) {
        __try { memcpy(reinterpret_cast<void*>(addr), src, n); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    bool Ready() { return Known(); }

    size_t MachineCount() {
        uintptr_t slots[3];
        if (!ReadArray(B().machines, slots, 8) || !slots[0] || slots[0] > slots[1] || slots[1] > slots[2]) return 0;
        const uintptr_t bytes = slots[1] - slots[0];
        if (bytes % sizeof(uintptr_t) || bytes / sizeof(uintptr_t) > 1024) return 0;
        return bytes / sizeof(uintptr_t);
    }

    uintptr_t Machine(size_t i) {
        uintptr_t b, m = 0;
        if (i >= MachineCount() || !Read(B().machines, b)) return 0;
        ReadAt(b + i * 8, m);
        return m;
    }

    bool MachineName(size_t i, char* out, size_t n) {
        uintptr_t m = Machine(i), p; size_t len;
        if (!m || !ReadAt(m + off::m_name, p) || !ReadAt(m + off::m_name + 8, len) || len >= n) return false;
        if (!CopyIn(p, out, len)) return false;
        out[len] = 0;
        return true;
    }

    bool MachinePos(size_t i, Vec3& p) {
        uintptr_t m = Machine(i);
        if (!m) return false;
        __try {
            auto vt = *reinterpret_cast<PosFn**>(m);
            alignas(32) double v[4];
            vt[B().position_slot](v, reinterpret_cast<void*>(m));
            if (!std::isfinite(v[0]) || !std::isfinite(v[1]) || !std::isfinite(v[2])) return false;
            p = { v[0], v[1], v[2] };
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    size_t PlayerMachine() {
        size_t wb = 0; int lp = 0;
        const size_t count = MachineCount();
        if (!B().walker_base || !B().local_player || !Read(B().walker_base, wb) ||
            !Read(B().local_player, lp) || lp < 0 || lp > 15 || wb >= count ||
            size_t(lp) >= count - wb || !Machine(wb + size_t(lp))) return SIZE_MAX;
        return wb + lp;
    }

    uintptr_t Walker() { return Session() ? Machine(PlayerMachine()) : 0; }

    bool ControlSlots(size_t& walker, size_t& active) {
        walker = PlayerMachine();
        if (walker == SIZE_MAX) return false;
        // B().controlled: the machine the local player controls (their walker on foot); the game's
        // own code reads it. The walker's seat field is the fallback.
        int s = -1;
        if (B().controlled && Read(B().controlled, s) && s >= 0) {
            if (!Machine(size_t(s))) return false;
            active = size_t(s);
            return true;
        }
        uintptr_t w = Machine(walker);
        if (!B().w_seat || !w || !ReadAt(w + B().w_seat, s) || s < 0) return false;
        active = size_t(s);
        return Machine(active) != 0;
    }

    int Seat() {
        size_t walker,active;
        return ControlSlots(walker,active) && active!=walker ? int(active) : -1;
    }

    bool GroundHeight(double x, double z, float& y) {
#ifdef DT_PREVIEW
        if (Session()) {                               // tools\preview.cpp: rolling made-up hills for the Map page
            double u = x / 640.0, v = z / 640.0;
            y = float(30 + 9 * std::sin(u * 6.1) + 6 * std::cos(v * 5.3 + 1) + 4 * std::sin((u + v) * 11) + 2 * std::cos(u * 23 - v * 17));
            return true;
        }
#endif
        uintptr_t fn = Fn(B().ground_height);
        if (!Session() || !fn) return false;
        __try {
            y = reinterpret_cast<GroundFn>(fn)(reinterpret_cast<void*>(Session()), float(x), float(z));
            return std::isfinite(y);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    bool MapRect(double& x0, double& z0, double& x1, double& z1) {
        int b[4]; float m;
        if (!Read(B().map_blocks, b) || !Read(B().block_m, m) || !std::isfinite(m) || m <= 0 ||
            b[2] <= 0 || b[3] <= 0) return false;
        x0 = b[0] * double(m); z0 = b[1] * double(m);
        x1 = (double(b[0]) + b[2]) * m; z1 = (double(b[1]) + b[3]) * m;
        return x1 > x0 && z1 > z0;
    }

    // The roster is a std::map<size_t, Head>: node +0x10 left, +0x18 right, +0x20 the machine number,
    // +0x28 the site's row. The row holds x at +0x24, z at +0x28 and the heading in degrees at +0x30
    // (what the game's own "built again as the site placed it" reads).
    bool SiteSpot(size_t machine, Vec3& p, float& yawRad) {
        uintptr_t node = 0, row = 0;
        if (!Read(B().roster, node)) return false;
        for (int depth = 0; node && depth < 64; ++depth) {
            size_t key;
            if (!ReadAt(node + 0x20, key)) return false;
            if (key == machine) break;
            if (!ReadAt(node + (machine < key ? 0x10 : 0x18), node)) return false;
        }
        float xz[2], deg;
        if (!node || !ReadAt(node + 0x28, row) || !row || !ReadAt(row + 0x24, xz) || !ReadAt(row + 0x30, deg)) return false;
        double x0, z0, x1, z1;
        if (!std::isfinite(xz[0]) || !std::isfinite(xz[1]) || !std::isfinite(deg) || std::fabs(deg) > 720.0f) return false;
        if (!MapRect(x0, z0, x1, z1) || xz[0] < x0 || xz[0] > x1 || xz[1] < z0 || xz[1] > z1) return false;
        p.x = xz[0]; p.z = xz[1]; yawRad = deg * 0.01745329252f;
        return true;
    }

    namespace {
        // the records, checked: a whole number of them, at most 8, each naming two live machines
        int TruckRecords(uintptr_t recs[], int max) {
            uintptr_t be[2];
            if (!ReadArray(B().loadout_trucks, be, 0xF0) || be[1] < be[0] || (be[1] - be[0]) % 0xF0 || (be[1] - be[0]) / 0xF0 > 8) return 0;
            int n = 0;
            for (uintptr_t r = be[0]; r < be[1] && n < max; r += 0xF0) {
                int pair[2];
                if (!ReadAt(r + 0x40, pair) || pair[0] < 0 || pair[1] < 0 || pair[0] == pair[1]) continue;
                if (size_t(pair[0]) >= MachineCount() || size_t(pair[1]) >= MachineCount() || !Machine(pair[0]) || !Machine(pair[1])) continue;
                recs[n++] = r;
            }
            return n;
        }
    }

    int LoadoutTrucks(int trucks[], int tippers[], int max) {
        uintptr_t recs[8]; int n = TruckRecords(recs, max < 8 ? max : 8);
        for (int i = 0; i < n; ++i) { int pair[2] = { -1, -1 }; ReadAt(recs[i] + 0x40, pair); trucks[i] = pair[0]; tippers[i] = pair[1]; }
        return n;
    }

    bool LoadoutSendOut(size_t truck) {
        uintptr_t fn = Fn(B().truck_leaves);                      // void(session, truck record*)
        if (!Session() || !fn || !OnMainThread()) return false;
        uintptr_t recs[8]; int n = TruckRecords(recs, 8);
        for (int i = 0; i < n; ++i) {
            int t = -1; unsigned char state = 0;
            if (!ReadAt(recs[i] + 0x40, t) || size_t(t) != truck || !ReadAt(recs[i], state) || state == 0) continue;   // 0: already away
            __try {
                reinterpret_cast<void(*)(void*, void*)>(fn)(reinterpret_cast<void*>(Session()), reinterpret_cast<void*>(recs[i]));
                return true;
            } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
        }
        return false;
    }

    int Owner(size_t machine) {
        uintptr_t be[2]; int who = -1;
        if (!ReadArray(B().owners, be, 4) || be[1] < be[0] || machine >= (be[1] - be[0]) / 4) return -1;
        return ReadAt(be[0] + machine * 4, who) ? who : -1;
    }

    bool Camera(Vec3& pos, float& yaw, float& pitch, float* fovDeg) {
        if (!Session()) return false;
        // session = align32(rsp + loop_session) and rsp is 16-aligned: rsp is session - back for one of these
        const uintptr_t L = B().loop_session;
        const uintptr_t backs[] = { (L & ~uintptr_t(31)), ((16 + L) & ~uintptr_t(31)) - 16 };
        for (uintptr_t back : backs) {
            uintptr_t view;
            if (!ReadAt(Session() - back + B().loop_view, view) || view % 8 || !InStack(view)) continue;
            double p[3]; float a[3];
            if (!CopyIn(view, p, sizeof p) || !CopyIn(view + 0x20, a, sizeof a)) continue;
            if (!(a[2] > 1 && a[2] < 179) || !std::isfinite(a[0]) || !std::isfinite(a[1])) continue;
            pos = { p[0], p[1], p[2] }; yaw = a[0]; pitch = a[1];
            if (fovDeg) *fovDeg = a[2];
            return true;
        }
        return false;
    }

    bool Place(size_t machine, const Vec3& p, float yaw) {
        uintptr_t fn = Fn(B().place_at);
        if (!Session() || !fn || !OnMainThread() || !Machine(machine) || !mp::simulatedHere(machine)) return false;
        __try {
            alignas(32) double pos[4] = { p.x, p.y, p.z, p.z };
            reinterpret_cast<PlaceFn>(fn)(reinterpret_cast<void*>(Session()), machine, pos, yaw, nullptr);
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    bool MachineClass(size_t i, char* out, size_t n) {
        return ReadMachineClass(i, out, n);
    }

    const char* CanBringOut(const char* cls) {
        if (!Session()) return "not in a site";
        if (!mp::authority(mp::role())) return "only the host can bring out a machine";
        if (!SpawnReady()) return "this game build is not the one the trainer knows";
        if (!OnMainThread()) return "not on the game thread";
        GStr s; if (!MakeStr(s, cls)) return "name too long";
        int player = 0; Read(B().local_player, player);
        __try { return reinterpret_cast<CanSpawnFn>(Fn(B().can_spawn))(reinterpret_cast<void*>(Session()), player, &s); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return "the game raised an error"; }
    }

    int BringOut(const char* cls) {
        if (CanBringOut(cls)) return -1;
        GStr s; if (!MakeStr(s, cls)) return -1;
        __try { return reinterpret_cast<SpawnFn>(Fn(B().spawn))(reinterpret_cast<void*>(Session()), &s); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
    }
}
