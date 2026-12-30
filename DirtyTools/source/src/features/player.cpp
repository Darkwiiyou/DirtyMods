// On-foot movement, carrying and pushing (avatar.toml values, scaled live).
#include "../feature.h"
#include "multiplayer.h"
#include "../game.h"
#include "../settings.h"
#include "../ui.h"
#include "imgui.h"
#include <cmath>
#include <cstdio>

struct Player : Feature {
    struct Knob { const char* label; float maximum; float mult=1, orig=0, wrote=-1; };
    Knob knobs[6] = {
        {"Walk speed", 8}, {"Run speed", 8}, {"Jump height", 10},
        {"Swim speed", 8}, {"Rock you can carry", 50}, {"Reach for a rock", 5},
    };
    uintptr_t cfg = 0;            // the avatar config the originals came from
    bool applied = false;
    static constexpr float maxPush=10.f;
    float push=1.f, originalPush=0.f, writtenPush=0.f;
    uintptr_t pushOwner=0;

    const char* Name() override { return "On foot"; }
    const char* Tab() override { return "Move"; }
    int Order() override { return 30; }
    bool Badge(char* b, size_t n) override {
        float hi = 0; for (auto& k : knobs) if (k.mult > hi) hi = k.mult;
        bool any = false; for (auto& k : knobs) any |= k.mult != 1;
        if (!any && pushOwner) {
            snprintf(b,n,"PUSH x%g",push);
            return true;
        }
        if (!any) return false;
        snprintf(b, n, hi > 1 ? "SUPER x%g" : "SLOW WALK", hi);
        return true;
    }
    void Reset() override { for (auto& k : knobs) k.mult = 1; push=1.f; }
    void LoadSettings() override {
        push=settings::F("foot.push",1.f,1.f,maxPush);
        const char* keys[] = { "foot.walk", "foot.run", "foot.jump", "foot.swim", "foot.carry", "foot.reach" };
        for (int i = 0; i < 6; ++i) knobs[i].mult = settings::F(keys[i], 1.0f, 0.5f, knobs[i].maximum);
    }
    void SaveSettings() override {
        settings::Set("foot.push",push);
        const char* keys[] = { "foot.walk", "foot.run", "foot.jump", "foot.swim", "foot.carry", "foot.reach" };
        for (int i = 0; i < 6; ++i) settings::Set(keys[i], knobs[i].mult);
    }

    uintptr_t Config() {
        if (!mp::simulatedHere(game::PlayerMachine())) return 0;
        uintptr_t w = game::Walker(), c = 0;
        if (!w || !game::ReadAt(w + game::B().w_config, c)) return 0;
        return c;
    }

    void ApplyPush(uintptr_t config, bool restore) {
        const auto offset=game::B().push_force;
        if (!offset || config<0x10000 || config%8 || config>UINTPTR_MAX-offset) return;
        const auto addr=config+offset;
        if (addr!=pushOwner) pushOwner=0;
        const bool active=!restore && std::isfinite(push) && push>1.f && push<=maxPush;
        if (!active && !pushOwner) return;
        float value;
        if (!game::ReadAt(addr,value)) return;
        // Preserve a replacement config or another mod's new base on reset.
        if (pushOwner && value!=writtenPush) pushOwner=0;
        if (!active) {
            if (pushOwner && game::WriteAt(addr,originalPush)) pushOwner=0;
            return;
        }
        if (!pushOwner) {
            if (!std::isfinite(value) || value<=0.f || value>100000.f) return;
            originalPush=value;
        }
        const float target=originalPush*push;
        if (value!=target && game::WriteAt(addr,target)) {
            pushOwner=addr;
            writtenPush=target;
        }
    }

    void Apply(bool restore) {
        uintptr_t c = Config();
        if (!c) { cfg = 0; return; }
        ApplyPush(c,restore || mp::role()!=mp::Role::Solo);
        const auto& offsets=game::B().foot_controls;
        if (c != cfg) {                                       // a new site: read fresh originals; a value that is still
            float v[6];                                       // exactly what we wrote keeps the original noted before
            for (int i = 0; i < 6; ++i) {
                if (!game::ReadAt(c + offsets[i], v[i]) || !std::isfinite(v[i]) || v[i] < 0 || v[i] > 100000) return;
                if (knobs[i].wrote >= 0 && v[i] == knobs[i].wrote) v[i] = knobs[i].orig;
            }
            cfg = c; applied = false;
            for (int i = 0; i < 6; ++i) knobs[i].orig = v[i];
        }
        bool any = false;
        for (int i = 0; i < 6; ++i) {
            auto& k = knobs[i];
            float want = restore ? k.orig : k.orig * k.mult, cur;
            if (game::ReadAt(c + offsets[i], cur) && cur != want) game::WriteAt(c + offsets[i], want);
            k.wrote = want;
            any |= k.mult != 1;
        }
        applied = any && !restore;
    }

    void Tick() override { if (game::Session()) Apply(false); else cfg = 0; }
    void Shutdown() override { if (game::Session()) Apply(true); }

    static float PresetValue(int preset, float maximum) {
        return preset==2 ? maximum : preset==1 ? 3.f : 1.f;
    }
    int SelectedPreset(bool includePush) const {
        for (int p=0; p<3; ++p) {
            bool match=!includePush || push==PresetValue(p,maxPush);
            for (const auto& k : knobs) match &= k.mult==PresetValue(p,k.maximum);
            if (match) return p;
        }
        return -1;
    }
    void SetPreset(int preset,bool includePush) {
        if (preset<0 || preset>2) return;
        for (auto& k : knobs) k.mult=PresetValue(preset,k.maximum);
        if (includePush || preset==0) push=PresetValue(preset,maxPush);
    }
    void Draw() override {
        if (!game::Session()) { ui::Hint("Load into a site to use this."); return; }
        for (auto& k : knobs) ui::Mult(k.label, &k.mult, 0.5f, k.maximum);
        const bool includePush=mp::role()==mp::Role::Solo && game::B().push_force;
        if (includePush) ui::Mult("Vehicle push strength",&push,1.f,maxPush);
        static const char* presets[] = { "Normal", "Super \xC3\x97" "3", "Max" };
        SetPreset(ui::Pick("Attribute Preset",presets,3,SelectedPreset(includePush)),includePush);
        if (!includePush) ui::Hint("Vehicle push strength is available on solo sites.");
    }
};

REGISTER_FEATURE(Player);
