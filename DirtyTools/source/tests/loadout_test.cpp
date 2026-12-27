// Run the real Sell trucks feature with both forms of the game's loadout.toml block.
#include "../src/feature.h"
#undef REGISTER_FEATURE
#define REGISTER_FEATURE(T)
#include "../src/features/loadout.cpp"
#include "../src/staging_27601761.h"
#include "../src/staging_27634278.h"
#include "../src/staging_27700264.h"
#include "../src/staging_27678834.h"
#include <array>
#include <cassert>
#include <cstring>

namespace game {
    Build profile = kStaging27634278;
    const Build& B() { return profile; }
    uintptr_t session;
    uintptr_t Session() { return session; }
    unsigned writes;
    bool CopyIn(uintptr_t a, void* dst, size_t n) { memcpy(dst, (void*)a, n); return true; }
    bool CopyOut(uintptr_t a, const void* src, size_t n) {
        ++writes;
        memcpy((void*)a, src, n);
        return true;
    }
}
namespace settings {
    float F(const char*, float v) { return v; }
    bool B(const char*, bool v) { return v; }
    void Set(const char*, float) {}
    void Set(const char*, bool) {}
}
namespace ui {
    bool Mph() { return false; }
    bool Mult(const char*, float*, float, float) { return false; }
    bool Toggle(const char*, bool*, const char*) { return false; }
    bool Slider(const char*, float*, float, float, const char*, bool) { return false; }
    void Hint(const char*, ...) {}
    void Warn(const char*, ...) {}
}

using Config = std::array<float, 13>;
// From staging4 loadout.toml, including fields the feature must leave alone.
constexpr Config stock{9, 1.4f, 1.2f, 2, 1.5f, 8, 12, .25f, 2, 20, 5, .5f, .5f};
constexpr Config fast{18, 1.4f, 1.2f, 4, 3, 8, 3, .25f, .5f, 20, 5, .5f, .5f};
struct Owner {
    uintptr_t header[0xc8 / 8]{};
    Config config = stock;
};

static void indirect(const game::Build& profile, size_t owner) {
    game::profile = profile;
    game::writes = 0;
    alignas(8) unsigned char site[0x14000]{};
    game::session = uintptr_t(site);
    auto connect = [&](uintptr_t p) { memcpy(site + owner, &p, sizeof p); };
    // Plausible values in roads.toml must never enable writes to the wrong block.
    memcpy(site + 0x1558, &stock, sizeof stock);
    Loadout feature;
    feature.speed = 2;
    feature.quick = true;
    feature.Tick();
    assert(!feature.have && !game::writes);
    Owner a, b;
    connect(uintptr_t(&a) + 1);
    feature.Tick();
    assert(!feature.have && !game::writes);
    connect(uintptr_t(&a));
    a.config[8] = 0;
    feature.Tick();
    assert(!feature.have && !game::writes);
    a.config = stock;
    feature.Tick();
    assert(feature.have && a.config == fast && game::writes == 5);
    connect(0);
    feature.Tick();
    assert(!feature.have);
    connect(uintptr_t(&a));
    feature.Tick();
    assert(feature.have && a.config == fast && game::writes == 5);
    feature.Reset();
    feature.Tick();
    assert(a.config == stock);
    feature.speed = 2;
    feature.quick = true;
    feature.Tick();
    // A replacement can share a value with our last write and still have its own defaults.
    b.config[0] = 18;
    const auto original = b.config;
    connect(uintptr_t(&b));
    feature.Tick();
    assert(b.config[0] == 36 && a.config == fast);
    feature.Shutdown();
    assert(b.config == original);
    assert(!memcmp(site + 0x1558, &stock, sizeof stock));

}

int main() {
    indirect(kStaging27634278, 0x11a50);
    indirect(kStaging27700264, 0x11a18);
    indirect(kStaging27678834, 0x119d0);
    alignas(8) unsigned char site[0x14000]{};
    game::session = uintptr_t(site);
    Loadout feature;
    feature.speed = 2;
    feature.quick = true;
    game::profile = kStaging27601761;
    memcpy(site + 0x13888, &stock, sizeof stock);
    feature.Tick();
    assert(!memcmp(site + 0x13888, &fast, sizeof fast));
    feature.Shutdown();
    assert(!memcmp(site + 0x13888, &stock, sizeof stock));
    puts("PASS Sell trucks: indirect and direct, speed, delay, owner changes, restore, roads unchanged");
}
