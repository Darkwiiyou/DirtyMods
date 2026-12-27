// Use the game's drive layouts where the build profile has verified them.
// Other machines use the older settings scan.
#include "teleport.h"
#include "../feature.h"
#include "multiplayer.h"
#include "../paths.h"
#include "../input.h"
#include "../keys.h"
#include "../settings.h"
#include "../ui.h"
#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <utility>
#include <vector>

namespace {
    enum Kind { Power, Speed, Brake, KindCount };

    struct Field { uintptr_t addr; float orig; float written; Kind kind; };
    struct Drive {
        uintptr_t machine = 0;
        std::vector<Field> fields;
        bool geared = false;
        char cls[32] = "";
        uintptr_t table = 0, slot = 0, spec = 0;

        bool SharesSpec(uintptr_t m) const {
            uintptr_t type, ptr;
            return spec && m && game::ReadAt(m, type) && type == table &&
                   game::ReadAt(m + slot, ptr) && ptr == spec;
        }
        bool Format2() const { return spec && !geared; }
    };

    float Scaled(const Drive& d, const Field& f, float factor) {
        if (d.Format2() && f.kind == Brake) return std::min(5.0f, f.orig / factor);
        return f.orig * factor;
    }

    void ApplyDrive(Drive& d, const float* mult, float boost, bool restore) {
        if (d.spec && !d.SharesSpec(d.machine)) return;
        for (auto& f : d.fields) {
            float cur;
            if (!game::ReadAt(f.addr, cur) || !std::isfinite(cur)) continue;
            if (cur != f.written) f.orig = cur;
            float factor = mult[f.kind] * (f.kind == Brake ? 1.0f : boost);
            float want = restore ? f.orig : Scaled(d, f, factor);
            if (std::isfinite(want) && (cur == want || game::WriteAt(f.addr, want))) f.written = want;
        }
    }

    // Restore only a setting that still holds our own write.
    void GiveBack(const Field& f) {
        float v;
        if (f.written != f.orig && game::ReadAt(f.addr, v) && v == f.written) game::WriteAt(f.addr, f.orig);
    }
    void GiveBack(const Drive& d) { for (const auto& f : d.fields) GiveBack(f); }

    bool Plaus(uintptr_t p) { return p > 0x10000 && p < 0x7FFFFFFFFFFF && p % 8 == 0; }
    bool Whole(float v) { return v == std::floor(v); }

    // reads up to n bytes, stopping at the first unreadable page
    size_t ReadSome(uintptr_t a, void* out, size_t n) {
        size_t got = 0;
        while (got < n) {
            // Keep a readable tail when the next page belongs to another allocation.
            const size_t k = std::min<size_t>(n - got, 4096 - ((a + got) & 4095));
            // A candidate may be an aligned number in a machine record, not a pointer.
            if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(a + got),
                                   static_cast<char*>(out) + got, k, nullptr)) break;
            got += k;
        }
        return got;
    }

    struct DriveAddresses {
        uintptr_t pull = 0, power = 0, speed = 0, brake = 0;
    };

    // Resolve addresses before inspecting values. A prior scan may have boosted them.
    DriveAddresses Locate(uintptr_t m, Drive& d) {
        const auto& drive = game::B().formatDrive;
        const auto& hook = game::B().hooklift;
        if (!drive.table && !hook.table) return {};
        if (!game::ReadAt(m, d.table)) return {};
        if (drive.table && d.table == game::Exe() + drive.table) d.slot = drive.definition;
        else if (hook.table && d.table == game::Exe() + hook.table) {
            d.slot = hook.definition;
            d.geared = true;
        } else return {};
        if (!game::ReadAt(m + d.slot, d.spec) || !Plaus(d.spec)) return {};
        if (d.geared) {
            uintptr_t steering = d.spec + hook.steering;
            return {0, d.spec + hook.torque, steering + hook.speed, steering + hook.brake};
        }
        uintptr_t engine = d.spec + drive.engine;
        return {engine + drive.pull, engine + drive.power, engine + drive.speed, engine + drive.brakeRise};
    }

    bool ValidDrive(const Drive& d, const DriveAddresses& a) {
        auto valid = [](uintptr_t addr, float lo, float hi) {
            float v;
            return game::ReadAt(addr, v) && v >= lo && v <= hi;
        };
        if (d.geared)
            return valid(a.power, 50, 30000) && valid(d.spec + game::B().hooklift.steering, 10, 90) &&
                   valid(a.brake, 1000, 1e5f) && valid(a.speed, 3, 100);
        // The same Format 2 table serves trailers and machines with different drives.
        const auto& drive = game::B().formatDrive;
        unsigned char hydro, wheels;
        return game::ReadAt(d.spec + drive.hydro, hydro) && game::ReadAt(d.spec + drive.wheels, wheels) &&
               hydro + wheels == 1 && valid(a.pull, 1000, 2e6f) && valid(a.power, 1, 1e8f) &&
               valid(a.speed, 0.1f, hydro ? 20.0f : 60.0f) && valid(a.brake, 0, 5);
    }

    // Each address can belong to only one drive, even with multiple instances.
    void Find(uintptr_t m, Drive& d, std::vector<uintptr_t>& taken,
              const std::vector<uintptr_t>& reserved = {}) {
        d = Drive{}; d.machine = m;
        const auto& build = game::B();
        auto a = Locate(m, d);
        if ((build.formatDrive.table || build.hooklift.table) && !d.table) return;
        auto add = [&](uintptr_t addr, Kind k) {
            if (!d.slot && std::find(reserved.begin(), reserved.end(), addr) != reserved.end()) return;
            if (std::find(taken.begin(), taken.end(), addr) != taken.end()) return;
            float v; if (!game::ReadAt(addr, v)) return;
            taken.push_back(addr);
            d.fields.push_back({addr, v, v, k});
        };
        if (d.slot) {
            if (!a.power || !ValidDrive(d, a)) return;
            if (a.pull) add(a.pull, Power);
            add(a.power, Power);
            add(a.speed, Speed);
            add(a.brake, Brake);
            return;
        }
        // Attachments can end before the vehicle settings window does.
        uintptr_t candidates[0x400 / sizeof(uintptr_t)];
        const size_t bytes = build.tuning_scan_end - build.tuning_scan_begin;
        if (!bytes || bytes > sizeof candidates) return;
        const size_t count = ReadSome(m + build.tuning_scan_begin, candidates, bytes) / sizeof(uintptr_t);
        std::vector<uintptr_t> seen;
        for (size_t index = 0; index < count; ++index) {
            const uintptr_t p = candidates[index];
            if (!Plaus(p)) continue;
            bool dup = false; for (auto s : seen) if (s == p) dup = true;
            if (dup) continue;
            seen.push_back(p);
            float f[0x300];
            size_t n = ReadSome(p, f, sizeof f) / 4;
            for (size_t k = 0; k + 6 <= n; ++k) {
                float a = f[k], b = f[k + 1], c = f[k + 2], r = f[k + 3], pw = f[k + 4], s = f[k + 5];
                if (a >= 300 && a <= 10000 && b >= 300 && b <= 10000 && c >= 300 && c <= 10000 && r >= 1e4f && r < 1e8f &&
                    pw >= 1e4f && pw < 1e8f && s > 0.3f && s < 80) {
                    add(p + 4 * (k + 3), Power); add(p + 4 * (k + 4), Power); add(p + 4 * (k + 5), Speed);
                }
            }
            for (size_t k = 0; k + 4 <= n; ++k) {
                float deg = f[k], rate = f[k + 1], brake = f[k + 2], top = f[k + 3];
                if (deg >= 10 && deg <= 90 && Whole(deg) && rate >= 0.05f && rate <= 10 && brake >= 1000 && brake <= 1e5f &&
                    Whole(brake) && top >= 3 && top <= 100) {
                    add(p + 4 * (k + 2), Brake); add(p + 4 * (k + 3), Speed);
                }
            }
            // geared engine: torque, max rpm, min rpm at +0x60 of a struct starting on this pointer's 16-byte line
            // bike (dirt bike, snowmobile): from B().bike_row (+0x300 on public) mass, wheelbase, thrust, brake ...
            // Earlier bikes store power 0x64 bytes after mass.
            const size_t r = game::B().bike_row / 4;
            const size_t power = build.bike_power ? build.bike_power / 4 : r + 0x19;
            bool bike = n > power && n > r + 3 && f[r] >= 50 && f[r] <= 2000 && f[r + 1] >= 0.5f && f[r + 1] <= 3 && f[r + 2] >= 100 &&
                        f[r + 2] <= 1e5f && f[r + 3] >= 100 && f[r + 3] <= 1e5f && f[power] >= 1e3f && f[power] <= 1e7f;
            if (bike) { add(p + 4 * r + 8, Power); add(p + 4 * power, Power); add(p + 4 * r + 0xC, Brake); d.geared = true; }
            // geared engine at +0x60: torque, max rpm, min rpm, and no rimpull right after (that is the rimpull shape)
            else if (n > 0x1B && f[0x18] >= 50 && f[0x18] <= 30000 && Whole(f[0x18]) && f[0x19] >= 1000 && f[0x19] <= 12000 &&
                     f[0x1A] >= 300 && f[0x1A] <= 3000 && f[0x1A] < f[0x19] && f[0x1B] < 1000) {
                add(p + 0x60, Power); d.geared = true;
            }
        }
    }

    // Remember attachments too. A missing drive should not trigger another
    // full settings search every three seconds while the same yard sits idle.
    struct DriveRoster {
        struct Slot {
            uintptr_t machine, table, spec;
            bool operator==(const Slot&) const = default;
        };
        std::vector<Slot> slots;

        bool Changed() {
            const size_t count = game::MachineCount();
            bool changed = slots.size() != count;
            slots.resize(count);
            for (size_t i = 0; i < count; ++i) {
                const auto m = game::Machine(i);
                Drive d;
                if (m) Locate(m, d);
                const Slot current{m, d.table, d.spec};
                if (slots[i] != current) {
                    slots[i] = current;
                    changed = true;
                }
            }
            return changed;
        }
    };

    void ScanDrives(std::map<size_t, Drive>& drives) {
        // A loader's scan can see another vehicle's drive. Reserve known fields
        // first, even when the loader appears earlier in the roster.
        const size_t n = game::MachineCount();
        std::vector<uintptr_t> reserved, taken;
        for (size_t i = 0; i < n; ++i) {
            uintptr_t m = game::Machine(i);
            if (!m) continue;
            Drive d;
            auto a = Locate(m, d);
            if (a.power) reserved.insert(reserved.end(), {a.power, a.speed, a.brake, a.pull});
        }
        for (auto& [i, d] : drives) {
            // A newly delivered truck can reclaim a setting from an earlier scan.
            if (!d.spec) std::erase_if(d.fields, [&](const Field& f) {
                if (std::find(reserved.begin(), reserved.end(), f.addr) == reserved.end()) return false;
                GiveBack(f);
                return true;
            });
            for (auto& f : d.fields) taken.push_back(f.addr);
        }
        std::erase_if(drives, [](const auto& entry) { return entry.second.fields.empty(); });
        for (size_t i = 0; i < n; ++i) {
            uintptr_t m = game::Machine(i);
            if (!m || drives.contains(i)) continue;
            char name[64];
            if (!game::MachineName(i, name, sizeof name) || !strncmp(name, "walker", 6)) continue;
            Drive d; Find(m, d, taken, reserved);
            if (d.fields.empty()) continue;
            if (!game::MachineClass(i, d.cls, sizeof d.cls)) d.cls[0] = 0;
            drives.emplace(i, std::move(d));
        }
    }
}

struct Vehicle : Feature {
    float mult[KindCount] = { 1, 1, 1 };
    float boost = 3.0f;                   // extra power and top speed while Left Alt is held
    bool boosting = false;
    std::map<size_t, Drive> drives;       // by machine number
    DriveRoster roster;
    int lastSeat = -1;
    ULONGLONG lastScan = 0;
    uintptr_t scannedFor = 0;
    char note[96] = "";

    bool Badge(char* b, size_t n) override {
        if (boosting) { snprintf(b, n, "BOOST x%g", boost); return true; }
        float hi = mult[0]; for (float m : mult) if (m > hi) hi = m;
        if (mult[0] == 1 && mult[1] == 1 && mult[2] == 1) return false;
        snprintf(b, n, "ENGINE x%g", hi);
        return true;
    }
    void Reset() override { mult[Power] = mult[Speed] = mult[Brake] = 1; }
    void LoadSettings() override {
        mult[Power] = settings::F("veh.power", 1, 0.5f, 20.0f); mult[Speed] = settings::F("veh.speed", 1, 0.5f, 10.0f); mult[Brake] = settings::F("veh.brake", 1, 0.5f, 10.0f); boost = settings::F("veh.boost", 3, 1.0f, 10.0f);
    }
    void SaveSettings() override {
        settings::Set("veh.power", mult[Power]); settings::Set("veh.speed", mult[Speed]); settings::Set("veh.brake", mult[Brake]); settings::Set("veh.boost", boost);
    }

    const char* Name() override { return "Engine & speed"; }
    const char* Page() override { return "Engine"; }
    const char* Tab() override { return "Vehicle"; }
    int Order() override { return 10; }

    // drop machines that are gone or whose slot now holds another one (before anything is written to them)
    void DropGone() {
        bool any = false;
        for (auto it = drives.begin(); it != drives.end();) {
            const Drive& d = it->second;
            if (game::Machine(it->first) == d.machine && (!d.spec || d.SharesSpec(d.machine))) { ++it; continue; }
            GiveBack(it->second); it = drives.erase(it); any = true;
        }
        if (any) lastScan = 0;                           // look again soon: a field another machine shares is free now
    }

    void Report() {                                       // %TEMP%\dt_vehicles.txt: what was found, for checking
        FILE* fp = nullptr;
        if (_wfopen_s(&fp, paths::Temp(L"dt_vehicles.txt").c_str(), L"w") || !fp) return;
        const char* kn[] = { "power", "speed", "brake" };
        for (auto& [i, d] : drives) {
            char name[64] = "?"; game::MachineName(i, name, sizeof name);
            fprintf(fp, "%zu %s%s:", i, name, d.geared ? " (geared)" : "");
            for (auto& f : d.fields) {
                const char* label = d.Format2() && f.kind == Brake ? "brake_rise_s" : kn[f.kind];
                fprintf(fp, " %s=%g@+%llx", label, f.orig, (unsigned long long)(f.addr - (d.spec ? d.spec : d.machine)));
            }
            fputc('\n', fp);
        }
        fclose(fp);
    }

    void Apply(bool restore) {
        char seatCls[32] = "";
        int seat = game::Seat();
        if (boosting && (seat < 0 || !game::MachineClass(size_t(seat), seatCls, sizeof seatCls))) seatCls[0] = 0;
        uintptr_t active = boosting && seat >= 0 ? game::Machine(size_t(seat)) : 0;
        for (auto& [i, d] : drives) {
            // Several trucks can share a single definition. Scale it once, whichever seat is active.
            bool match = d.spec ? d.SharesSpec(active) : (int(i) == seat || (seatCls[0] && !strcmp(d.cls, seatCls)));
            ApplyDrive(d, mult, boosting && match ? boost : 1.0f, restore);
        }
    }

    void Tick() override {
        const auto session = game::Session();
        if (!session) { drives.clear(); scannedFor = 0; lastSeat = -1; return; }
        if (mp::role()!=mp::Role::Solo) {
            drives.clear(); scannedFor=0; lastSeat=-1; boosting=false;
            if (keys::Pressed(keys::Unflip)) Unflip();
            return;
        }
        const bool newSite = scannedFor != session;
        if (newSite) drives.clear();
        DropGone();
        const int seat = game::Seat();
        // Retry a machine whose drive was still loading when it first appeared.
        const bool entered = seat >= 0 && seat != lastSeat && !drives.contains(size_t(seat));
        lastSeat = seat;
        const auto now = GetTickCount64();
        if (newSite || entered || !lastScan || now - lastScan > 3000) {
            const bool changed = roster.Changed();
            if (changed || newSite || entered || !lastScan) {
                size_t before = drives.size();
                ScanDrives(drives);
                if (drives.size() != before) Report();
            }
            scannedFor = session;
            lastScan = now;
        }
        boosting = boost > 1.0f && seat >= 0 && keys::Down(keys::Boost);
        Apply(false);
        if (keys::Pressed(keys::Unflip)) Unflip();
    }

    void Shutdown() override { if (game::Session()) { DropGone(); Apply(true); } }

    void Unflip() {
        int seat = game::Seat();
        if (seat < 0) { snprintf(note, sizeof note, "get in a machine first"); ui::Toast("Get in a machine first"); return; }
        game::Vec3 p, c; float yaw = 0, pitch = 0;
        if (!game::MachinePos(seat, p)) return;
        game::Camera(c, yaw, pitch);
        float g; if (game::GroundHeight(p.x, p.z, g) && p.y < g + 1.5) p.y = g + 1.5;
        else p.y += 1.0;
        bool ok = game::Place(seat, p, yaw);
        snprintf(note, sizeof note, ok ? "set back on its wheels" : "could not move it");
        ui::Toast(ok ? "Unflipped" : "Could not move it");
    }

    void Draw() override {
        if (!game::Session()) { ui::Hint("Load into a site to use this."); return; }
        int seat = game::Seat();
        if (mp::role()!=mp::Role::Solo) {
            ui::Hint("Engine tuning affects shared definitions and is solo only.");
            if (seat<0 || !mp::simulatedHere(seat)) ui::Hint("Drive a machine simulated here to unflip it.");
            else if (ui::Button("Unflip this machine")) Unflip();
            return;
        }
        char seatName[64] = "";
        if (seat >= 0) { char raw[64]; if (game::MachineName(seat, raw, sizeof raw)) tp::Pretty(raw, seatName, sizeof seatName); }
        auto it = seat >= 0 ? drives.find(size_t(seat)) : drives.end();
        if (seat >= 0 && it == drives.end()) {
            uintptr_t m = game::Machine(size_t(seat));
            it = std::find_if(drives.begin(), drives.end(), [m](const auto& pair) { return pair.second.SharesSpec(m); });
        }
        if (seat < 0) ui::Hint("Applies to every machine. Get in one to see its numbers.");
        else if (it == drives.end()) ui::Hint("%s: no engine settings found for this one.", seatName);
        else {
            const Drive& d = it->second;
            float pw = 0, sp = 0;
            for (const auto& f : d.fields) {
                if (f.kind == Speed) sp = f.orig;
                if (f.kind != Power) continue;
                if (d.Format2()) {
                    const auto& layout = game::B().formatDrive;
                    if (f.addr == d.spec + layout.engine + layout.power) pw = f.orig;
                } else if (f.orig > pw) pw = f.orig;
            }
            ui::Strong("Driving: %s", seatName);
            float extra = boosting ? boost : 1.0f;
            char line[96];
            snprintf(line, sizeof line, "%.0f -> %.0f", pw, pw * mult[Power] * extra); ui::Stat(d.Format2() ? "power (W)" : d.geared ? "engine" : "rimpull", line);
            if (sp > 0) {
                snprintf(line, sizeof line, "%.0f -> %.0f %s", ui::Speed(sp), ui::Speed(sp * mult[Speed] * extra), ui::SpeedUnit());
                ui::Stat("top speed", line);
            }
        }
        ui::Mult("Engine power", &mult[Power], 0.5f, 20.0f);
        ui::Mult("Top speed", &mult[Speed], 0.5f, 10.0f);
        ui::Mult("Brakes", &mult[Brake], 0.5f, 10.0f);
        if (it != drives.end() && it->second.Format2()) {
            for (const auto& f : it->second.fields) if (f.kind == Brake) {
                ui::Hint("Time to full brake: %.3g -> %.3g s. Peak force stays the same.", f.orig, Scaled(it->second, f, mult[Brake]));
            }
        }
        char bl[64]; snprintf(bl, sizeof bl, "Boost, hold %s###boost", keys::Name(keys::Boost));
        ui::Slider(bl, &boost, 1, 10, boost > 1 ? "%.1f\xC3\x97" : "off");
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Hold %s while driving for this much extra power and top speed.", keys::Name(keys::Boost));
        static const char* presets[] = { "Stock", "Fast \xC3\x97" "2", "Monster \xC3\x97" "5" };
        bool stock = mult[Power] == 1 && mult[Speed] == 1 && mult[Brake] == 1;
        bool fast = mult[Power] == 2 && mult[Speed] == 2 && mult[Brake] == 2;
        bool monster = mult[Power] == 5 && mult[Speed] == 4 && mult[Brake] == 4;
        int p = ui::Pick("Preset", presets, 3, stock ? 0 : fast ? 1 : monster ? 2 : -1);
        if (p == 0) { mult[Power] = mult[Speed] = mult[Brake] = 1; }
        if (p == 1) { mult[Power] = 2; mult[Speed] = 2; mult[Brake] = 2; }
        if (p == 2) { mult[Power] = 5; mult[Speed] = 4; mult[Brake] = 4; }
        ui::Hint("Power helps climbing, pushing and digging. Top speed raises the limit. Gearing and power can still limit speed. %zu drive settings found.", drives.size());

        ui::Sub("Recovery");
        ImGui::BeginDisabled(seat < 0);
        char uf[64]; snprintf(uf, sizeof uf, "Unflip this machine (%s)###unflip", keys::Name(keys::Unflip));
        if (ui::Button(uf, ImVec2(-1, 0))) Unflip();
        ImGui::EndDisabled();
        if (note[0]) ui::Note("%s", note);
    }
};

REGISTER_FEATURE(Vehicle);
