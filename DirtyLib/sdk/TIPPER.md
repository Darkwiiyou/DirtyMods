# Carry a stock Tipper on a Format 2 vehicle

The `format2-tipper-v1` service works on public 27535554 and staging5 27700264 in a local solo site. Your mod supplies the hook, loading motion, collision shapes and controls. DirtyLib secures an unclaimed stock Tipper once you place it on the cradle. The vehicle can drive, tip, operate the stock tailgate and recover with the bin. Wheel type, axle count and body order do not matter.

## Register a cradle

Call from a startup worker outside `DllMain`, before loading a site. Include [tipper_client.hpp](tipper_client.hpp) for C++17 or resolve `DirtyLib_GetTipperAPI(1)` with [dirtytipper.h](dirtytipper.h) for C. Check [DIRTY_SERVICE_TIPPER_CRADLE](CAPABILITIES.md) after build selection. Both `REGISTER` and `READY` allow registration. Check the return value for each vehicle.

This example uses a platform and one folding latch. Replace the example names and measurements with the ones from your mod.

```cpp
#include "tipper_client.hpp"

int registerCarrier() {
    auto api = dirtyTipper();
    if (!api) return 0;
    DirtyTipperCradle spec{sizeof(spec), "demo_fleet", "yard_carrier", "platform",
                           {0.f, 1.f, -2.f}, {.05f, .04f, .07f}, 3.f};
    spec.guardCount = 1;
    spec.guards[0] = {"latch", {}, 1.f};
    return api->registerCradle("DemoFleet", &spec);
}
```

Zero unused fields. Use the profile mod ID for `modId`, the imported item ID for `vehicleClass` and a unique body name for `cradle`. The root body works too. Names accept up to 32 ASCII letters, digits, underscores, dots or dashes. The owner accepts up to 80. DirtyLib copies up to 64 registrations and allows one owner and one spec per class until restart. It checks the live definition, class and mod before use.

| Result | Meaning |
| --- | --- |
| 1 | DirtyLib accepted this registration or an identical repeat. |
| 0 | The service cannot run or the registry is full. |
| -1 | The owner or spec is invalid. |
| -2 | Another owner claimed the class, the spec changed or DirtyLib could not install the service. |

## Set the fit and release rules

Measure all targets in the cradle body's frame. Use metres, with +X left, +Y up and +Z forward.

- `seat` locates the Tipper body's origin. `tolerance` gives the maximum error on each axis, greater than zero and at most 0.25 m. Each Tipper axis must align with its cradle axis within `alignmentDegrees` (0.05 to 10 degrees).
- Supply one to four guards, a `lockControl`, or both. Every check must pass to secure the load. Opening any one releases it. Pick limits that let the joint release before the hook starts to push the load.
- For a folding latch, set `body` and `maxDegrees` (0.05 to 90). DirtyLib checks the body's forward axis by default. If the latch turns about that axis, set `axis` to `DTIP_UP` or `DTIP_LEFT` so the angle changes when it opens. Use a separate guard for each moving part.
- Leave `target` at zero to compare the chosen axis with the same cradle axis. For a latch that closes at an angle, give its closed direction as a unit vector in the cradle's frame.
- For a sliding latch, set `origin` and `radius` (greater than zero and at most 0.25 m). For example, `{"bolt", {}, 0, {0, 0, 2}, .02f}` allows 2 cm of travel from the target. A guard can check both angle and position. Zero disables the corresponding limit.
- For a driver switch alone, omit the guards and set `lockControl` to a named cab control. Keep its value above 0.5 to hold the load. DirtyLib only reads it. Turn it off to set down the Tipper.

DirtyLib checks the fit before coupling and keeps the actual offset and angle during recovery. It releases the joint when either machine leaves. It never pulls a nearby Tipper onto the bed or takes one from another carrier.

On the solo game thread, `api->carried(carrier)` returns the [vehicle handle](VEHICLES.md) of the Tipper this service holds, or zero. Use it when a trailer may also occupy the first child slot. `attachment(tipper, 0)` returns the parent. Discard handles on reload. DirtyLib keeps the joint only for the current session.

## Operate the stock tailgate

Add a press control to the carrier's item file. The game follows the player's Tailgate lock binding on each device. This build defaults to **N** on the keyboard. The player can also rebind the carrier's control separately.

```toml
[[control]]
name = "release_gate"
label = "Tailgate lock"
kind = "press"
like = "machines.tailgate_lock"
```

Set the same control name before calling `registerCradle`. Include `<cstring>` for the copy.

```cpp
strcpy_s(spec.tailgateControl, "release_gate");
```

Use a separate name for `lockControl`, which holds the bin on the cradle. Leave `tailgateControl` empty to omit tailgate operation. DirtyLib also accepts the original v1 record that ends after `guards`.

With the engine running, stow the hook, release the button and press once to unlock. Tip to discharge, lower the bed and press again to lock. DirtyLib changes only the attached Tipper's lock. The game moves the lip and gate, limits travel with the chains and handles the load. Releasing the cradle leaves the gate setting on that bin.

The driver must control the carrier and own both machines in local solo play. A press during pickup or release has no effect. After pickup, a seat change or a missing control, the service waits for a neutral reading. A missing or unreadable control leaves the cradle working. Check the DirtyLib log for the carrier and bin slots. In a Ctrl+F8 dump, look under that bin in `state.txt`. The `flatrack` line reports `hooked` for attachment and `locked` for the gate.

## Migrate a staging3 client

Replace the old `DirtyLib_GetRoadAPI` cradle call with `dirtyTipper()` and rebuild the client. Use body names in place of indices. For two folding arms, add a direction guard for each arm with a zero target. Register wheels separately only if the truck needs custom steering or a fifth axle. The separate native hooklift offer API still serves whole stock machines.

Start with the old seat, tolerances and angles. Check where the Tipper rests on the rails and how far the folded arms move when you start and stop tipping. Even one tick past a guard limit releases the joint. Allow for that movement, then check that opening the arm still releases the load before the hook pushes it.
