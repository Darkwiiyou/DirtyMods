#include "../sdk/simulation_controller.hpp"
#include "../src/runtime_events.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <map>
#include <stdexcept>

namespace {
using namespace dirtysim;
dirtyruntime::Events events;
dirtyruntime::Observation world;
DirtyVehicleInfo roster[] = {
    {101, 0, "crane",   "delivered_crane"},
    {102, 1, "crane",   "delivered_crane"},
    {103, 2, "crane_x", "crane"},
    {104, 3, "crane",   "stock"}
};
bool poseReady = true, seatReady = true, enumerateReady = true, failTurn = false;
int writes = 0, clears = 0, scans = 0;
std::map<std::pair<DirtyVehicle, std::string>, float> axes;
const DirtyRuntimeApi runtime = {
    sizeof(runtime), 1,
    [](const char* o, const char* id, DirtyRuntimeCallback fn, void* ctx) {
        return events.subscribe(o, id, fn, ctx);
    },
    [](const char* o, uint64_t token) { return events.unsubscribe(o, token); },
    [](DirtyRuntimeStatus* out) { return events.status(out); }
};
const DirtyVehicleApi api = {
    sizeof(api), 1,
    [](DirtyVehicleInfo* out, uint32_t n) {
        if (!n) { ++scans; return 4; }
        if (!enumerateReady || n != 4) return -1;
        std::memcpy(out, roster, sizeof(roster));
        return 4;
    },
    [](int32_t i) -> DirtyVehicle { return i >= 0 && i < 4 ? roster[i].handle : 0; },
    []() -> DirtyVehicle { return seatReady ? world.seat : 0; },
    nullptr,
    [](DirtyVehicle h, int32_t body, DirtyVehiclePose* p) {
        if (body || !poseReady || h == 104) return 0;
        p->origin.z = double(h);
        return 1;
    },
    nullptr, nullptr,
    [](const char* owner, DirtyVehicle h, const char* channel, float value) {
        assert(!std::strcmp(owner, "Fleet") && world.seat == h);
        assert(world.active && world.focused && (h == 101 || h == 102 || h == 105));
        if (failTurn && !std::strcmp(channel, "turn")) return 0;
        axes[{h, channel}] = value;
        ++writes;
        return 1;
    },
    [](const char* owner, DirtyVehicle h, const char* name) {
        assert(world.active && !std::strcmp(owner, "Fleet"));
        assert(axes.erase({h, name}) == 1);
        ++clears;
        return 1;
    },
    nullptr
};

struct Memory { int samples = 0; };
using Controller = ObservedController<Memory>;
int calls = 0, age = 0;
double elapsed = -1;
CabCommand output;
bool throwOnUpdate = false;
CabCommand drive(Memory& memory, const CabObservation& sample) {
    assert(&sample.vehicles == &api && sample.body0.origin.z == double(sample.event.seat));
    ++calls;
    age = ++memory.samples;
    elapsed = sample.seconds;
    if (throwOnUpdate) throw std::runtime_error("bad client");
    return output;
}
void next(int ticks = 1) {
    world.tick += ticks;
    events.observe(world, true, true);
}
} // namespace

int main() {
    Controller control(&api, "Fleet", "crane", drive, 3);
    assert(!control.subscribe(&runtime, "drive")); // starting
    events.availability(DIRTY_RUNTIME_READY, "observed");
    auto abi = runtime;
    abi.version = 2;
    assert(!control.subscribe(&abi, "drive"));
    abi = runtime;
    abi.size--;
    assert(!control.subscribe(&abi, "drive"));
    auto bad = api;
    bad.pose = nullptr;
    assert(!Controller(&bad,"Fleet","crane",drive).valid());
    assert(!Controller(&api,"Fleet","bad item",drive).valid());
    assert(!Controller(&api,"Fleet","crane",drive,0).valid());
    assert(!Controller(&api,"Fleet","crane",nullptr).valid());
    const auto token = control.subscribe(&runtime, "drive");
    assert(token && control.subscribe(&runtime, "drive") == token);
    Controller rival(&api,"Fleet","crane",drive);
    assert(!rival.subscribe(&runtime,"drive"));

    world.active = world.focused = true;
    world.session = 1; world.walker = 2; world.path = "demo";
    world.tick = 40; world.roster = {101,102,103,104};
    output.travel = .7f; output.turn = 0.0f;
    for (DirtyVehicle seat : {0, 103, 104}) {
        world.seat = seat; next(); next();
    }
    assert(!calls && !writes && scans == 1);
    world.seat = 101;
    enumerateReady = false; next(); next();
    enumerateReady = true; next();
    assert(!calls && !writes);
    next(3);
    assert(calls == 1 && age == 1 && elapsed == .05);
    assert(axes.size() == 2 && axes.at({101,"turn"}) == 0);
    next(0);
    assert(calls == 1);
    output.turn.reset(); next();
    assert(age == 2 && axes.size() == 1 && clears == 1);
    world.seat = 102; next(0);
    assert(axes.empty() && clears == 2);
    next(); next();
    assert(age == 1 && axes.at({102, "travel"}) == .7f);
    world.focused = false; next(0);
    assert(axes.empty());
    world.focused = true;
    next(); next();
    assert(age == 1 && !axes.empty());
    next(4);
    assert(axes.empty());
    next();
    assert(age == 1 && !axes.empty());
    ++world.tick;
    events.observe(world); // Wrong service would deliver native TICK.
    assert(axes.empty());
    next(); next(); assert(age == 1 && !axes.empty());
    world.roster.push_back(200); // unrelated roster change during a pause
    next(0); assert(axes.empty());
    next(); next(); assert(age == 1 && !axes.empty());
    roster[1].handle = world.roster[1] = world.seat = 105;
    next(); assert(axes.empty());
    next(); assert(age == 1 && axes.at({105, "travel"}) == .7f);
    poseReady = false; next();
    assert(axes.empty());
    poseReady = true; next(); next();
    seatReady = false; next();
    assert(axes.empty());
    seatReady = true; next(); next();
    assert(age == 1 && !axes.empty());

    // Runtime invalidates old handles before LEAVE and never accepts old writes.
    axes.clear();
    world.tick = 1; next();
    assert(axes.empty());
    next(); assert(age == 1 && !axes.empty());
    axes.clear(); world.active = false; next();
    world.active = true; next();
    assert(axes.empty());
    next(); assert(age == 1 && !axes.empty());

    // Validate every value before the first write. A failed secondary channel
    // also releases any successful first channel, without clearing the rival's.
    const auto before = writes;
    output.turn = std::numeric_limits<float>::quiet_NaN(); next();
    assert(axes.empty() && writes == before);
    output.turn = 1.1f; next(); next();
    assert(axes.empty() && writes == before);
    output.turn = .3f; output.brake = .2f; output.serviceBrake = .2f;
    next(); next();
    assert(axes.empty() && writes == before);
    output.brake.reset(); output.serviceBrake.reset();
    failTurn = true; next(); next();
    assert(axes.empty() && writes == before + 1);
    failTurn = false; next(); next();
    assert(axes.size() == 2);
    output.serviceBrake = .25f; output.lift = -.5f; output.tilt = .5f;
    next();
    assert(axes.size() == 5 && axes.at({105,"service_brake"}) == .25f);
    assert(axes.at({105,"lift"}) == -.5f && axes.at({105,"tilt"}) == .5f);
    output.serviceBrake.reset(); output.lift.reset(); output.tilt.reset();
    throwOnUpdate = true; next();
    DirtyRuntimeStatus status{};
    status.size = sizeof(status);
    assert(runtime.status(&status) && status.callbackFailures == 1);
    assert(axes.empty() && !events.subscribed());

    throwOnUpdate = false;
    const auto second = rival.subscribe(&runtime,"drive");
    assert(second);
    next(); next(); assert(axes.size() == 2);
    rival.stop(); assert(axes.empty());
    next(); next(); assert(axes.empty());
    assert(runtime.unsubscribe("Fleet", second));
    assert(!rival.subscribe(&runtime,"drive"));
    std::puts("PASS observed controller: identity, twins, focus, roster, stale handles, gaps, rewind, validation, conflicts, fault and release");
}
