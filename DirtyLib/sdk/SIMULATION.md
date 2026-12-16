# DirtyLib Native Simulation SDK v1

Steam staging3 27397682 and staging2 27314317, Win64. Use the [C table](dirtysimulation.h) from C or C++ and the existing ABI-1 station contract. The [compiled client example](simulation_example.cpp) publishes two independent item IDs. The SDK leaves all original machine IDs in place and the game runs physics once per machine.

## Choose the route before building a profile

On 27397682 the planner limits profile and hooklift IDs to 32 characters. The shorter family limits in this table still apply. Call `plan` for the limit on the selected build.

| Backend | Item ID limit | What the game creates |
|---|---:|---|
| DSIM_PROFILE | 80 | A format-2 machine with its own bodies, joints, drives and controls |
| DSIM_HOOKLIFT | 64 | Native hooklift with its three-axle layout, carrier and optional initial cargo |
| DSIM_LARGE_LOADER | 12 | Native articulated loader with the matching loader attachment path |
| DSIM_HAULER | 12 | Native hauler with its bed and articulation |
| DSIM_DOZER | 14 | Native dozer with the family's track and blade arrangement |
| DSIM_COMPACTOR | 14 | Native compactor with the family's drum and rear wheels |

A whole family uses the game's dedicated simulation, including the family's terrain behavior. Model, dimensions, attachment, load and controls must fit that family's specification. A five-axle hooklift, an independently hinged blade and a custom bucket linkage can require the profile path.

**Custom chassis collision on 27314317.** For `DSIM_PROFILE`, set [`hull = true` on each chosen chassis body](SIMULATION_PROFILES.md#chassis-collision-and-soil-contact) in the machine TOML. The game provides native terrain contact while retaining the custom assembly. The offline inspector reports `hull_bodies`. This option works independently of the C table. The planner still rejects `DSIM_INDEPENDENT_CHASSIS`, `DSIM_CONTACT_IMPULSES` and `DSIM_SOLVER_STEP`. It never rewrites the definition.

## Publish one additional vehicle

1. Choose a unique owner and item ID. Use an owner-specific prefix on the item. Reserve a new ID when changing to an incompatible layout. The API checks the pinned build, family ID length, stock names, flags, registration conflicts and file presence. Keep the same case in profile, paths and API calls.
2. Install the vehicle's format-2 folder under the target profile's mods directory, including its mod.toml, item definition, assets and scripts. Run the [offline inspector](SIMULATION_PROFILES.md) on that folder. For native routes the item is also a station/profile entry. Provide a compatible private native file under `mods/<owner>/override/machines/<item>.toml` in the game directory. Never overwrite a stock machine file. Keep the companion client installed across launches. Missing companions may leave only a profile offer.
3. At client startup outside DllMain, obtain [dirtySimulation()](simulation_client.hpp) or resolve DirtyLib_GetSimulationAPI(1). Verify table size, version and required function pointers. A null table means this installation lacks the extension. Query [DIRTY_SERVICE_SIMULATION_SDK](CAPABILITIES.md). If build selection is pending, retry after initialization. A native order needs registration before delivery or reconstruction.
4. Fill a DirtySimSpec as in [simulation_example.cpp](simulation_example.cpp). Use `plan` to check required features and inspect `missing` on DSIM_UNSUPPORTED. It performs no registration or file loading. The supported flags describe what a route can provide. Check the actual operation on each instance. Set `carried` only for new native hooklift orders. Null or empty means no initial cargo. Saved placements retain their own state.
5. Call `publish` and require DSIM_OK. Identical declarations are idempotent. Changing price, owner, description, family, cargo or requirements in a repeated declaration is rejected. Change an existing listing price through DirtyApi::price. Check DirtyApi::offerState separately. The values 0, 1 and 2 mean absent, queued and applied. The board and delivery still depend on valid profile content. Test an order and a save/reload. Use one registration path per item. Do not publish the same ID again through a legacy family API.

All clients are process-lifetime on this build. Calls copy registration strings. The simulation SDK does not replace or unregister a live machine. Backend selection is fixed through process exit. Neither definition shape nor the presence of an offer proves that an ordered instance resolved as intended.

## Work with a live instance

Use [observed lifecycle events](RUNTIME.md) on the game thread in a loaded local solo site. Supply a fresh [vehicle handle](VEHICLES.md) and initialize each sized record with its own `sizeof`. The example reads a body point and an optional wheel. Keep all observations from one handle and one simulation tick. A new instance, site, rewind, seat transition or large observation gap requires a new baseline.

- `inspect` reports the placement key, live handle, tick, position, optional velocity and the inferred route. The key comes from the placement record. Format-2 requires the registered definition. A native route uses the registered family alias or stock class plus a non-profile instance. It does not certify a particular private file, collision solver or attachment. `registered` means a matching declaration was accepted by this SDK in this process. Unknown or mismatched routes must not acquire control. Live counts describe verified format-2 storage. Zero can indicate unavailable storage.
- `hub` returns a world center, body index and last published normal load in newtons for a supported format-2 wheel. The reader verifies matching owner, hub and load arrays, body identity, finite orthonormal axes and plausible values. Normal loads may be published separately from pose updates. A load is neither a tire touching flag nor a direct chassis force. Use the vehicle API for touching state on 27397682. That call stays off on 27314317. No per-shape impulse is exposed.
- `surface` accepts 1–64 points in one call. Supply a body index and local coordinates in metres, or DSIM_WORLD and absolute world coordinates for fixed references on either route. A native class does not expose format-2 body poses. The result gives the selected point in world space, the containing cell, raw terrain sample, tick and signed point height above that cell in metres. Negative means below the sampled elevation. It cannot establish an actual collision. Do not interpret differences between two moving points as soil displacement. Compare a fixed site and column over time. Use the inspector's probe batches for larger sets. Discard the entire batch on any error. The API never edits terrain.
- [ObservedController](SIMULATION_CONTROLLERS.md) manages opt-in per-seat state and compatible controls for format-2 machines. It releases owned overrides on lifecycle changes. These callbacks may skip ticks. The SDK does not advertise the older native post-springs service on 27314317.

## Results and recovery

| Result | Meaning and response |
|---|---|
| DSIM_OK | This operation succeeded. |
| DSIM_UNAVAILABLE | Initialization, site, pose or measurement unavailable. Check capability and thread first. |
| DSIM_INVALID | Check sizes, IDs, price, point count, body or wheel indices. |
| DSIM_UNSUPPORTED | Build, requested feature or backend mismatch. Review the plan. |
| DSIM_COLLISION | Existing or reserved item or contradictory registration. Keep the established owner and route. |
| DSIM_SPEC_MISSING | Private native machine file missing from the owner folder. |
| DSIM_STALE | Reacquire a handle and start a new tick sample. |
| DSIM_OUTSIDE | A point falls outside the loaded site. |
| DSIM_PROVIDER_FAILED | A family, alias, listing or other provider declined the request. Inspect the game log and conflicting clients. |

Use equality with DSIM_OK. Some failure values are negative. The checks in Build.cmd cover the binary API, owner conflicts, instance replacement, surface sampling and controller lifetime. Run `python tests/simulation_profile.py -v` from DirtyLib for the Python fixtures. See [verification](../VERIFICATION.md) for the distinction between fixture checks, isolated native runs and player operation.
