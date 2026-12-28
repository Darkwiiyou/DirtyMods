# Per-instance vehicles

On public 27535554 and staging5 27700264, `attachment` also recognizes the stock Tipper. To find the Tipper on a [registered cradle](TIPPER.md) even when the carrier has other children, call `dirtyTipper()->carried(carrier)` after checking that `dirtyTipper()` returned a table.

Both supported builds provide the optional `vehicle-instances-v1` table in a local solo site. See the [service table](CAPABILITIES.md).

- For a direct site placement with an empty class, DirtyLib looks up the exact format 2 definition in the game registry. It requires one matching definition and one matching item ID. A name alone never grants access. If the definition changes or loses its registration, discard the old handle and enumerate again.
- Read format 2 poses, wheel load and contact by handle. Call `attachment(handle,0)` for the carrier and `attachment(handle,1)` for its first child. The lookup covers format 2 implements, native loader buckets, tools and trailers. A native tool can report its parent without providing a format 2 pose.
- Call `axis` with a declared lever name. Clear your values when done. Leaving the seat clears its overrides. Losing game focus clears all overrides and blocks new ones until focus returns. A class and control pair stays reserved for its first owner. DirtyLib only changes existing cab input. It cannot create keyboard bindings or a station preview for a live import. Toggle writes and class-wide controls stay off.

## Earlier builds

For custom chassis collision on 27314317, set [`hull = true` in the selected machine body tables](SIMULATION_PROFILES.md#chassis-collision-and-soil-contact). Choose the owners in the vehicle definition before import. The option needs no per-instance callback.

For the 27314317 roster, body pose, wheel owner and cab controls, see [the staging contract table](CAPABILITIES.md). Check these operations individually. The full 27267753 attachment, contact and class-axis behavior below requires the earlier adapter.

Include `vehicle_client.hpp` and call `dirtyVehicles()` to discover the optional C table in `dirtyvehicles.h`. The original `DirtyLib_GetAPI(1)` table retains its ABI. A client can still start on an older DirtyLib and detect absence of the optional extension. Run vehicle queries on the simulation/window thread during a loaded solo site. Calls from a worker, the main menu or a network site return unavailable.

```cpp
auto api = dirtyVehicles();
if (api) {
    DirtyVehicle seated = api->seat();
    DirtyVehiclePose pose{};
    if (seated && api->pose(seated, 0, &pose)) {
        // "lift" must be a declared custom control on this vehicle.
        api->axis("MyImplement", seated, "lift", 0.4f);
    }
}
```

- `enumerate(nullptr,0)` returns the number of live machine records other than the walker. Supply an array of `DirtyVehicleInfo` to obtain slot, handle, class and name. `atSlot` and `seat` return zero for unavailable instances. Store the handle between ticks and reacquire it when an operation reports failure. Reacquire after a save load or site change.
- `attachment(handle,0)` returns the format-2 implement's parent. Direction 1 finds the first format-2 child that reports the supplied unit as parent. This supports the native single work-hitch relationship. Chain, cable and multi-tool rigs would need a different query.
- `pose(handle, body, &out)` queries the engine's rigid-body origin in world metres and three unit basis vectors. `wheel(handle, index, &out)` reads the native wheel contact flag and normal-load channel. Body and wheel indices are zero-based. These queries require a format-2 vehicle matched to its actual registered definition. Check each return value before using the output.
- `position(handle, &point)` reads the engine's machine position in world metres, including stock haulers. It is available on the first valid sample. `velocity` returns mean world velocity in metres per second between two observed simulation ticks. It becomes available after the second sample and includes changes in position from teleporting. Speed is its vector length.
- Instance axis values must be finite in [-1,1]. An instance override is evaluated before its owner's optional class default. Another instance of the same model keeps its own override or default. `clearAxis` releases the value so the existing class or game input takes effect. A claimed class/control pair remains associated with its mod owner for the current process, consistent with the lifetime of v1 registrations.
- A handle is scoped to the current loaded roster. Slot identity, resident machine pointer, name and class are rechecked. Observed removals, replacements, world changes and simulation rewind discard instance state. The game does not supply a persistent generation ID for an unseen destroy/recreate that reuses every identity field between observations.

Run `Build.cmd` for the twin-machine fixture and the existing grade, track, catalogue and terrain regressions. The fixture exercises the exported table and the real named-axis reader with two native-shaped units, including stale handles and owner conflicts. It substitutes a pose reader and registry provider. Driving two purchased vehicles in an authenticated site is a separate gameplay check.
