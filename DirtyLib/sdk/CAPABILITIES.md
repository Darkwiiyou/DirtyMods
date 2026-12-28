# Check a DirtyLib service before use

[Controller input and rumble](CONTROLLERS.md) exposes four XInput slots, raw and normalized controls and timed two-motor pulses. The optional example turns wheel-load changes into feedback. Existing clients keep their current ABI.

Resolve `DirtyLib_GetCapabilityAPI(1)` using [dirtycapabilities.h](dirtycapabilities.h). A returned table describes the API. Each query reports the selected executable build, service version, current state and reason. Check the package's EXE and pack hashes separately during release testing.

```cpp
auto module = GetModuleHandleW(L"DirtyLib.dll");
auto get = module ? reinterpret_cast<DirtyGetCapabilityApi>(
    GetProcAddress(module, "DirtyLib_GetCapabilityAPI")) : nullptr;
auto caps = get ? get(1) : nullptr;
DirtyCapability status{sizeof(status)};
if (caps && caps->size >= sizeof(*caps) && caps->version == 1 &&
    caps->query(DIRTY_SERVICE_ROSTER, &status) && status.state == DIRTY_CAP_READY) {
    // Enumerate live vehicles on this game thread.
}
```

Iterate services 1 through `lastService` to build a diagnostics view. A zero return rejects the ID or output buffer. A recognized query returns 1 even when the service is disabled. Check the result of each actual operation as well. A ready station can still reject a listing or wait on a particular vehicle. A roster may include vehicles that lack the requested body, lever or wheel.

| State | Client response |
| --- | --- |
| STARTING | Wait for executable selection or the game message service. |
| READY | The adapter is available in this context. Check individual receipts or return values. |
| REGISTER | The provider attaches on demand. Make a compatible registration or axis request, then recheck. |
| GAME_THREAD | Request live state in a game-thread callback. |
| SOLO_SITE | Wait for a loaded local solo site. Discard handles on exit or rewind. |
| CONFLICT | Inspect the reason. A provider, site layout, density calibration or transaction check failed. |
| DISABLED | The player has left an optional service off. |
| UNSUPPORTED | Do not call this operation on the selected build. |

## Vehicle services on public 27535554 and staging5 27700264

[Road wheels](ROAD.md) use `DIRTY_SERVICE_ROAD_WHEELS` (30). Register before delivery or load. [Custom display rows](VEHICLE_PANEL.md) use `DIRTY_SERVICE_VEHICLE_PANEL` (32). Publish from the game message thread while seated. Both services start on first use. Controller input keeps ID 28 and ID 29 is reserved.

[Format 2 Tipper cradles](TIPPER.md) use `DIRTY_SERVICE_TIPPER_CRADLE` and `DirtyLib_GetTipperAPI(1)`. Register on a startup worker in `REGISTER` or `READY`. The first registration checks the game code and starts the service. A conflict leaves new pickups off. Only a local solo site can use the service. No wheel registration is required. Set [tailgateControl](TIPPER.md#operate-the-stock-tailgate) to add a separate button for the attached Tipper's gate.

## Shared services

DirtyLib reports the selected build after it verifies the executable and data pack. A failed file check leaves the build at zero. Settings and timing work locally. Actions and the station wait for the game message thread. The station also needs matching code and an available allocator. Use `offerState` to check each request.

DirtyLib checks the site layout before enabling gameplay. If the check fails, the station can still work. Query each provider and check its return value.

| Service | Behavior |
| --- | --- |
| Native machines | Dozer, hauler, compactor, large loader with bucket, hooklift with initial cargo, and trailers with a matching spec. Each offer needs its own profile item. |
| Running gear | Register eight wheel stations for a matching vehicle, mod, root and body list. Stock vehicles keep their own settings. |
| Solo vehicles | [`vehicle-instances-v1`](VEHICLES.md) covers roster, seat, position, velocity, parent and child links including stock tools, format 2 body poses, wheel contact and load. The wheel owner query remains separate. |
| [Physics diagnostics](DIAGNOSTICS.md) | Query `DIRTY_SERVICE_WHEEL_DIAGNOSTICS` on the solo game thread. Read a format 2 wheel's hub, roll, supporting body, contact, load, spring and damper. Timing works separately. |
| [Machinery physics](MACHINERY.md) | Register a wheeled rig, submit per-vehicle lever and payload changes, read cab values and check cutting edge contact. The step provider also serves vehicle axes. |
| [Model poses](../DEVELOPING.md#per-instance-model-poses) | `DIRTY_SERVICE_MODEL_POSE` reports `REGISTER` until a client attaches the draw provider. Use the owner token inside the callback to change visible parts on one format 2 vehicle. |
| Cab controls | Use declared lever names on a single format 2 vehicle. Duplicate names and toggles fail. Only a live cab input can receive an override. Seat exit clears that vehicle. Focus loss clears all overrides and blocks new writes. |
| Terrain and materials | Read and edit plain columns, check material density, and emit through the point outlet. The game uses gravel for roadmix. Check the receipt for partial acceptance. |
| [Material transfers](MATERIALS.md) | Query `DIRTY_SERVICE_MATERIAL_TRANSFER`. Select loose grains outside their donor and consume them once in the same tick. Prepare the inventory and an interruption marker before the game removes anything. |
| [Simulation](RUNTIME.md) | Check the native event table for post-springs ticks. The observed table samples on the message thread and can skip ticks. Both require a local solo site for live data. |
| [Live imports](DROPS.md) | Add a distinct versioned item. Dirt Town loads default controls and saved keys for the new ID. Unsaved key changes delay the refresh. |
| [Versioned saves](DROPS.md#versioned-saves-on-27397682) | Check `DIRTY_SERVICE_VERSIONED_SAVE`, then `DirtyLib_DropStatusV1` for each required item. DirtyLib verifies each revision on startup and can use a second copy if the working files change or go missing. |

Class-wide axes and save migration stay off. The [simulation SDK](SIMULATION.md) planner reports limits for each route.

## Historical notes for 27314317 (retired)

The site adapter requires revision `4b79ec0bbdee` and the selected game profile's routine checks. The 27290801 edition retains station and running gear support. The legacy 27267753 native simulation contract stays separate.

| Contract | Operation and limit |
| --- | --- |
| `additive-simulation-sdk-v1` | Query `DIRTY_SERVICE_SIMULATION_SDK` for [machine registration and observation](SIMULATION.md). Check each requested backend with `plan`. Registration readiness is independent of the local site and of the older `DIRTY_SERVICE_SIMULATION` physics callback. |
| `observed-lifecycle-v1` | Resolve `DirtyLib_GetObservedRuntimeAPI(1)` as `DirtyGetRuntimeApi` from [dirtyruntime.h](dirtyruntime.h). Subscribe even before site entry. The game message loop samples loaded solo sites while subscribers exist. It reports enter, leave, rewind, roster, seat, focus and `DIRTY_RUNTIME_OBSERVED` for distinct tick observations. Expect gaps and use `deltaTicks`. This table never sends `DIRTY_RUNTIME_TICK`. Its tokens belong to this table only. See [callback ownership](RUNTIME.md). |
| `vehicle-roster-v1` | Use [the vehicle table](dirtyvehicles.h) for enumeration, slot, seat, position and velocity. Reacquire handles after replacement, exit and rewind. Velocity uses the last two distinct tick samples at 60 Hz. |
| `profile-body-pose-v1` | Call `pose` for a format-2 vehicle with a registered definition. Read synchronized world axes and origin. No render callback is required. |
| `profile-wheel-owner-v1` | Resolve `DirtyLib_GetWheelOwnerV1` as `DirtyGetWheelOwnerV1`. It maps a wheel to its supporting body index. Use `pose` on that body. Contact forces, slip and touching state remain unverified. |
| `profile-cab-axes-v1` | `axis` and `clearAxis` target one format-2 machine. The first three controls must be travel, turn and brake or service_brake. A five-control layout ending in lift and tilt also supports those axes. Only existing native cab input is modified for the physics call. No input is synthesized for an unattended machine. Clear owned values on loss of focus or control. Claim conflicts persist for the process. Class defaults, automatic grade, payload changes and arbitrary toggle writes remain unsupported. |
| `terrain-batches-v1` | Use the [terrain table](TERRAIN.md). The selected build determines dimensions, block layout, extra slab list and voxel pool. Unavailable solo sites, occupied upper columns and stale receipts reject work. |
| `material-properties-v1` | Use [material properties](MATERIALS.md) for calibrated density and site identity. Loose donor selection, GPU synchronization and grain retirement lack verified staging adapters. Snapshot and consume return unavailable. |
| `material-outlet-v1` | Resolve `DirtyLib_GetOutletAPI(1)` using [dirtyoutlet.h](dirtyoutlet.h). Submit a point above terrain with the current site token and material name. See the accounting rules below. |

### Outlet accounting

Provide world X and Z coordinates in metres, height 1 to 40 metres above ground, and 1 to 4096 grains. Emission starts vertically downward at 1 m/s. All clients share a limit of 96 accepted grains per observed game tick. Record the reservation before returning 1 from `reserve`. In `settle`, refund only the reserved grains that the game declined. Never change sites or yield from either callback. A changed tick or site following reservation results in zero acceptance. Only a successful settlement closes that reservation.

Initialize the receipt size before calling. Inspect `accepted` and `acceptedKg` on `DMAT_OK`, which permits partial or zero acceptance. A native exception or failed settlement keeps the reservation open and blocks the outlet for this process. Preserve the journal for manual reconciliation. Neither the journal nor the library provides an atomic commit with the game save.

## Evidence to collect on the next staging

Run `Build.cmd`. The vehicle fixture checks two separate instances, same-slot replacement, output size, unknown versions, build mismatch and a conflicting provider. The terrain and material fixtures use the staging field layout and exercise edits, upper layers, outlet limits and failed settlement. The lifecycle fixture distinguishes observed ticks from native physics and checks paused and rewound clocks. These use synthetic storage. The [native yard](../tests/factory_27290801.hpp) exercises the staging game's cab input and body layout on assembled vehicles.

Before accepting a staging update, use a disposable solo site to confirm independent controls after purchase, seat and focus changes, the loaded-site callback cadence, material ledger changes, terrain edits, outlet recovery and save/reload. Verify rejection in a network session and after leaving the site. Require a separately verified native phase before advertising `simulation-events-v1` and native grain ownership and retirement before advertising `material-transfers-v1`.
