// The sell point's trucks. The game reads loadout.toml into the block resolved by B().loadout:
//   cruise_mps +0, lat_accel +0xC, brake_decel +0x10, fill_m3 +0x14, idle_s +0x18, leave_m3 +0x1C, settle_s +0x20
// A truck drives off when its tipper is full (fill_m3), or when nothing has gone in for idle_s seconds.
#include "../feature.h"
#include "../game.h"
#include "../settings.h"
#include "../ui.h"
#include "imgui.h"
#include <cmath>
#include <cstdio>

namespace {
    enum { Cruise, LatAccel, Brake, Idle, Settle, NL };
    constexpr uintptr_t at[NL] = { 0x00, 0x0C, 0x10, 0x18, 0x20 };
}

struct Loadout : Feature {
    Access access() const override { return Access::Host; }
    float speed = 1;                 // truck speed multiplier
    bool quick = false; float idle = 3;   // leave after this many idle seconds
    uintptr_t seen = 0, block = 0;
    bool have = false;
    float orig[NL] = {}, wrote[NL] = {};

    const char* Name() override { return "Sell trucks"; }
    const char* Page() override { return "Trucks"; }
    const char* Tab() override { return "Money"; }
    int Order() override { return 25; }
    bool Badge(char* b, size_t n) override { if (speed == 1 && !quick) return false; snprintf(b, n, "TRUCKS+"); return true; }
    void Reset() override { speed = 1; quick = false; }
    void LoadSettings() override {
        speed = settings::F("trucks.speed", 1); quick = settings::B("trucks.quick", false); idle = settings::F("trucks.idle", 3);
        if (!(speed >= 1 && speed <= 3)) speed = 1;
        if (!(idle >= 1 && idle <= 60)) idle = 3;
    }
    void SaveSettings() override { settings::Set("trucks.speed", speed); settings::Set("trucks.quick", quick); settings::Set("trucks.idle", idle); }

    void Apply(bool restore) {
        const uintptr_t s = game::Session();
        const uintptr_t offset = game::B().loadout;
        const uintptr_t base = offset ? game::FieldAddress(s, offset) : 0;
        have = false;
        if (!base) return;

        // Validate the whole block before writing. A site can replace its truck owner
        // independently, or temporarily detach it and return with our changes intact.
        float cur[NL], stock[NL];
        for (int f = 0; f < NL; ++f) {
            if (!game::ReadAt(base + at[f], cur[f])) return;
            stock[f] = s == seen && base == block && cur[f] == wrote[f] ? orig[f] : cur[f];
            if (!std::isfinite(stock[f]) || stock[f] <= 0.01f || stock[f] >= 1000) return;
        }
        for (int f = 0; f < NL; ++f) orig[f] = stock[f];
        seen = s;
        block = base;
        have = true;
        float k = restore ? 1.0f : speed;
        bool q = quick && !restore && idle < orig[Idle];
        float want[NL] = { orig[Cruise] * k, orig[LatAccel] * k, orig[Brake] * k,
                           q ? idle : orig[Idle], q ? orig[Settle] * idle / orig[Idle] : orig[Settle] };
        for (int f = 0; f < NL; ++f) {
            if (cur[f] == want[f] || game::WriteAt(base + at[f], want[f])) wrote[f] = want[f];
            else have = false;
        }
    }
    void Tick() override { Apply(false); }
    void Shutdown() override { Apply(true); }

    void Draw() override {
        if (!game::Session()) { ui::Hint("Load into a site to use this."); return; }
        if (!have) { ui::Warn("This game version keeps its load-out settings somewhere else."); return; }
        ui::Mult("Truck speed", &speed, 1.0f, 3.0f);
        ui::Toggle("Trucks leave sooner", &quick);
        if (ui::Slider("Wait when nothing is loaded", &idle, 1, orig[Idle] > 2 ? orig[Idle] : 2, "%.0f s")) quick = true;
        ui::Hint("The sell trucks drive at %.0f %s (the game's own: %.0f) and leave with a part load after %.0f s without "
                 "anything going in (the game's own: %.0f s). A full tipper always leaves at once.",
                 ui::Speed(orig[Cruise] * speed), ui::SpeedUnit(), ui::Speed(orig[Cruise]), quick && idle < orig[Idle] ? idle : orig[Idle], orig[Idle]);
    }
};

REGISTER_FEATURE(Loadout);
