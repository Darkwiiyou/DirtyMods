# Seated controllers for format-2 machines

[simulation_controller.hpp](simulation_controller.hpp) is an optional C++17 client helper for build 27314317. It uses the existing [observed lifecycle](CAPABILITIES.md) and [per-instance cab axes](dirtyvehicles.h). A client supplies a function that evaluates one seated vehicle on each eligible observation. The game continues to own physical simulation and native cab input.

Use this for opt-in assistance that tolerates gaps in observations. Choose the exact item ID from the profile's `[[item]]` entry. A matching display name, a shared prefix, a native-family alias or a shop listing alone cannot activate the controller. The seated handle must also match its roster slot and support the registered format-2 body pose query.

## Example

This example releases the throttle override below 5 m/s and commands zero travel after two observations above 6 m/s. The thresholds illustrate controller memory and hysteresis. The example supplies no braking and cannot guarantee a speed limit.

~~~cpp
#include "vehicle_client.hpp"
#include "simulation_controller.hpp"
#include <cmath>

struct Assist {
    int above = 0;
    bool coasting = false;
};

dirtysim::CabCommand drive(Assist& state, const dirtysim::CabObservation& sample) {
    DirtyVehicleVec v{};
    if (!sample.vehicles.velocity ||
        !sample.vehicles.velocity(sample.event.seat, &v)) {
        state = {};
        return {};
    }
    const double speed = std::hypot(v.x, v.z);
    if (speed < 5) state.coasting = false;
    if (speed <= 6) state.above = 0;
    else if (!state.coasting && ++state.above >= 2) state.coasting = true;
    dirtysim::CabCommand command;
    if (state.coasting) command.travel = 0.0f;
    return command;
}

// Call after DirtyLib startup, outside DllMain. Save the subscription token.
uint64_t enableAssist() {
    auto vehicles = dirtyVehicles();
    if (!vehicles || vehicles->size < sizeof(DirtyVehicleApi)) return 0;
    auto get = reinterpret_cast<DirtyGetRuntimeApi>(GetProcAddress(
        GetModuleHandleW(L"DirtyLib.dll"), "DirtyLib_GetObservedRuntimeAPI"));
    if (!get) return 0;
    static dirtysim::ObservedController<Assist> controller(
        vehicles, "YardFleet", "yard_truck", drive, 6);
    return controller.subscribe(get(1), "assist");
}
~~~

The example keeps the object and its subscription for the life of the client. For a removable controller, retain the object, observed runtime table and token together. Call `controller.stop()` on the game thread outside the step function. This clears its successful overrides and permanently disables that object. Then call `observed->unsubscribe("YardFleet", token)` before destroying the object. Unsubscribing alone leaves existing axis values in effect. Never call cab operations from a worker or during DLL teardown. Follow the [subscription lifetime rules](RUNTIME.md).

## Combining a controller with the simulation API

Existing format-2 clients can use the helper with their profile alone. To restrict assistance to items published through [the simulation SDK](dirtysimulation.h), resolve `DirtyLib_GetSimulationAPI(1)` at startup. Inside the step function check the current seat and observation with the following helper. Return an empty command on failure. Pass the accepted instance tick to any `hub` or `surface` queries and check each result independently.

~~~cpp
#include "dirtysimulation.h"
#include "simulation_controller.hpp"

bool registeredTruck(const DirtySimulationApi* sim, const dirtysim::CabObservation& sample,
                     DirtySimInstance& current) {
    if (!sim || sim->size < sizeof(*sim) || sim->version != 1 || !sim->inspect) return false;
    current = {};
    current.size = sizeof(current);
    return sim->inspect(sample.event.seat, &current) == DSIM_OK &&
           current.registered && current.backend == DSIM_PROFILE &&
           current.vehicle == sample.event.seat && current.tick == sample.event.tick &&
           std::strcmp(current.item, "yard_truck") == 0;
}
~~~

## Control and timing rules

- Use one controller per owner, item and control set. DirtyLib reserves a class/control combination for its first successful owner for the process. Other mods cannot clear those overrides. Two components sharing the same owner must coordinate their writes.
- The first eligible sample establishes identity and timing. The following continuous observation creates a fresh default-constructed state and calls the supplied function. It receives that state, the callback event, the vehicle table, body-zero pose and elapsed seconds. Event and pose references are valid only during this call.
- Only the selected instance receives values. The helper releases its axes and discards memory when the player switches seats, loses focus or the roster changes. Leaving a site or rewinding invalidates old handles. DirtyLib discards their overrides. Two identical trucks cannot inherit one another's commands. Returning to the same truck starts fresh.
- A missing field returns control to the game. An explicit zero actively overrides it. Use finite values within [−1, 1]. Choose either `brake` or `serviceBrake` according to the profile. The latter maps to `service_brake`. On this build `lift` and `tilt` require a compatible five-channel layout. Invalid values reject the entire command before writes. Cab calls are sequential. On rejection the helper attempts to release all its successful writes and starts fresh. A throwing step releases controls and propagates the exception to DirtyLib's callback quarantine.
- Time uses `deltaTicks / 60.0`. Skipped intervals produce one call. A gap above the configured maximum (default six ticks), inconsistent tick counts or lost seat/pose validation releases controls when observed. There is no background watchdog. While the simulation is paused or sampling stalls, the last override can persist until another event. Focus means that the game owns the foreground window. In-game menus may still be open.
- The helper does not create a simulation phase, resolve collisions, move soil or emulate missing native-family behaviors. Query other optional SDK capabilities separately.

## Verification

[The synthetic fixture](../tests/simulation_controller.cpp) connects the public vehicle table to the production lifecycle dispatcher. It covers a pair of same-item trucks, exact ID checks, a native target without a profile pose, seat and roster changes, pause, focus, gaps, rewind, invalid input, ownership rejection, callback failure and shutdown. Run it with the DirtyLib build tests. Verify live input, controller behavior, recovery and reload on a disposable solo site for every shipping vehicle.
