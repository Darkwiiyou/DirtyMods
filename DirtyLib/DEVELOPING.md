# Developing a DirtyLib client

**Supported games for this release** are public 27535554 and staging5 27700264 only. Earlier build numbers below identify the original SDK examples. Check [current capabilities](sdk/CAPABILITIES.md) before using a service. See [display rows](sdk/VEHICLE_PANEL.md), [road wheels](sdk/ROAD.md) and [Tipper controls](sdk/TIPPER.md) for the new solo vehicle APIs.

[Controller input and rumble](sdk/CONTROLLERS.md) exposes four XInput slots, raw and normalized controls and timed two-motor pulses. The optional example turns wheel-load changes into feedback. Existing clients keep their current ABI.

The [Native Simulation SDK](sdk/SIMULATION.md) combines machine registration and per-instance soil observations on 27314317. See the [compiled example](sdk/simulation_example.cpp), [profile inspector](sdk/SIMULATION_PROFILES.md) and [cab controller](sdk/SIMULATION_CONTROLLERS.md).

The optional [physics diagnostics API](sdk/DIAGNOSTICS.md) exposes read-only wheel
motion and bounded timing statistics on 27397682 and 27267753. It preserves all existing ABI
tables. The [DA-612C investigation](../DirtyAsphalt/PHYSICS.md) covers its capture
workflow, native grade limits and experimental discharge/optimization work.

## Choose a service on staging2 27314317

For custom chassis collision, add [`hull = true` to each load-bearing chassis body](sdk/SIMULATION_PROFILES.md#chassis-collision-and-soil-contact) in the format-2 machine TOML. Keep ground contact enabled. Run the SDK inspector on the packaged vehicle folder and check `hull_bodies` before delivery. Each mod chooses its own bodies. The game applies native terrain contact independently of registration callbacks.

Install seated format-2 vehicles as startup profiles so the game registers their input bindings. Reserve the [drop protocol](sdk/DROPS.md) for isolated import experiments. For native families, resolve `DirtyLib_RegisterMachineOfferV1` using [dirtyfamilies.h](sdk/dirtyfamilies.h). Supply the owner, item ID, family, text and price. K1M and Walce use this route for dozers, haulers and compactors. Each supplies its own machine spec and profile. DirtyLib owns the game reader and reserves the alias and listing together. Check `offerState` after registration.

Use the [capability API](sdk/CAPABILITIES.md) for per-build and per-site readiness. The staging lifecycle table reports observations from the game message thread and can skip physics steps. Only a ready native simulation table can guarantee post-springs timing.

## Dependency and lifecycle

Build a 64-bit Windows DLL with the headers in sdk. Deploy the client under <game>/mods/<your-mod>/ and install DirtyLib v1. Supply native vehicle definitions, controllers and models as a separate game vehicle package. MJDT10/station/station.cpp and NativeAsphalt/station/station.cpp are complete clients in this repository.

Call dirtyLib() from a worker after DLL initialization. It loads the absolute sibling mods/DirtyLib/DirtyLib.dll relative to the executable, resolves DirtyLib_GetAPI, requests version 1 and checks the table. Its first result is cached for the session. A missing dependency therefore requires installing it and relaunching. The two plugin discovery orders are covered by the process tests. Other mods' global discovery and override precedence are unknown.

The exported signature is `const DirtyApi* DirtyLib_GetAPI(uint32_t version)` with C linkage. An unsupported version returns null. The table begins with `uint32_t size, version`. The following are member function pointer signatures, called as `api->offer(...)`, etc. The full C/C++ header is [sdk/dirtylib.h](sdk/dirtylib.h).

| Member signature | Contract |
| --- | --- |
| `int offer(const char* owner,const char* vehicle,const char* description,float price,int delivery)` | Queues a station listing for an existing board vehicle ID. A nonzero delivery requests a matching single-vehicle shipment. Identical registrations by the owner are idempotent. A conflicting claimant is rejected. |
| `int price(const char* owner,const char* vehicle,float price)` | Queues a finite, nonnegative price for an owned listing. Close the shop before requesting a change. |
| `int offerState(const char* owner,const char* vehicle)` | 0 absent for this owner, 1 queued, 2 last applied. State 2 records an adapter operation. Purchase, renderer refresh and delivery require separate verification. |
| `int menu(const char* owner,const char* key,const char* label,int initial,DirtyAction callback)` | Registers an entry for an optional action host. Initial -1 creates an action with callback argument 1. Initial 0/1 creates a saved checkbox. Its new value is written before invoking the callback. |
| `int setting(const char* owner,const char* key,int fallback)` | Reads an integer from the owner's INI section. Read it on startup to apply saved checkbox state. |
| `int saveSetting(const char* owner,const char* key,int value)` | Writes an integer and returns success. Use consistent capitalization because Windows INI lookup is case-insensitive. |
| `void openMenu(void)` | Legacy ABI slot. No-op. |
| `int axis(const char* owner,const char* vehicle,const char* control,float value)` | Registers or changes an input value in [-1,1] for a named control declared on a vehicle class. A different owner cannot replace the binding. A successful registration alone does not establish a live native hook. |
| `void enableDt10Grade(void)` | Requests the build-specific DT10 grade sensor adapter. It shares the game's input slot with generic axes. |
| `int gradePanel(int toggle)` | Returns 0 inactive, 1 manual or 2 holding for a recently observed locally controlled DT10. A nonzero argument requests a short-lived toggle. |

DirtyAction is `void (*)(int value)`. Identifiers accept 1–80 ASCII letters, digits, dots, underscores or hyphens. Registration strings are copied. Action callbacks execute on the game window thread. Keep callbacks short and keep their DLL loaded. The v1 lifecycle covers registration, queued application and process exit. The example in [README.md](README.md) uses the same interface as the shipping clients.

## Optional machinery extensions

The shared runtime exposes [per-instance vehicles](sdk/VEHICLES.md) and [bounded terrain edits](sdk/TERRAIN.md) through independent C tables. A client can discover them individually alongside the existing v1 ABI.

## Build boundary

Clients that advance machinery can use the optional [simulation/lifecycle service](sdk/RUNTIME.md). It delivers native simulation ticks, site lifetime, roster, seat and focus notifications through a versioned C table. Prefer this service over a client-owned Windows message hook.

The optional [machinery service](sdk/MACHINERY.md) on 27397682 and 27267753 owns native wheel assembly, per-instance drive packets, payload mass/inertia, cab values and body contact. Keep machine dimensions, gearing policy and inventory distribution in the client specification.

The optional [material service](sdk/MATERIALS.md) supplies validated runtime densities and guarded loose-grain snapshot/consume operations. Clients keep receiver geometry and recipes, and durably prepare their own inventory with an interruption marker before consumption. This is not an atomic game-save transaction.

The worker verifies the executable hash and native signatures. It locates the game's SDL window and processes registrations on its thread. Changes use the existing board, catalogue and shipment structures. The board must contain the vehicle before the offer can apply. An incompatible shipment stays queued for explicit clients. DirtyTools free startup profiles take precedence on application. Inspect DirtyLib.log beside the DLL for the reason a listing is waiting.

On 27397682, register an existing vehicle with `offer`. A client may queue the request while DirtyLib checks the game files. Check `DIRTY_SERVICE_STATION` and `offerState` before reporting success. A stock offer keeps its price until the owner calls `price`. The game keeps its own fee and ownership rules. DirtyLib skips automatic profile prices. The native large loader can start with its own bucket. The hooklift can start with its registered cargo.

A profile offer needs one enabled board row and one definition. DirtyLib remembers the mod ID for that item during the process. After a profile reload it withdraws its own offer if the item disappears or another mod claims it. It leaves the original IDs, saved records and matching shipment in place. The original mod can restore the offer. The game handles missing content when opening a save. For drops on 27397682, [check the saved revision](sdk/DROPS.md#versioned-saves-on-27397682) before loading a site.

On 27267753, 27290801 and 27314317, the station adapter scans the game's imported vehicle registry and board at service intervals after profile initialization. A discovery needs a loaded definition and a unique mod vehicle board row. Existing catalogue entries and incompatible shipments are skipped. A later client registration can take ownership of a DirtyLib-added row and supply its own description and price. The [player guide](README.md) documents INI prices for automatic listings.

Clients can request a price or set an existing control value during a session. The optional [action host interface](sdk/actions.h) exposes registered entries and queues their callbacks. Install or replace DLLs, model and physics files, vehicle definitions and startup overrides before launch. Close the shop before changing the catalogue to see the updated prices when it reopens.

The adapter retains older catalogue allocations after appending a new vehicle because another publisher or UI may hold references. Existing-price edits are in place. A long session registering many distinct IDs can consume additional memory. On 27397682 the adapter checks for missing offers, changed prices and replaced shipment tables on each scan.

## After a game update

Run the analyzer handoff and compare against a saved supported build. Check board layout and readiness, shipment node insertion, catalogue row size and allocation, input-slot ownership and grade readings. Exercise the real vehicle clients, then certify purchases, seats and save/reload in a Steam-launched local site. Update the native adapter and compatibility.json together. A client also needs review if its own assets, script inputs or stock overrides changed. Record each supported client contract in the manifest.



## Per-instance model poses

Builds 27397682 and 27267753 support `model-pose-v1` and `model-pose-owner-v1`.
Resolve `DirtyLib_RegisterModelPose` and `DirtyLib_ModelPoseOwner` with
[dirtymodelpose.h](sdk/dirtymodelpose.h). On 27397682, query
`DIRTY_SERVICE_MODEL_POSE` after startup. The first valid registration attaches
the format 2 draw provider. An occupied slot returns zero and reports a conflict.
Only 27267753 runs the built-in DT10 belt animation.

Register ABI 1 from a worker with the mesh's node and primitive counts, a marker
index, its exact name and a callback. Use up to 512 nodes and a name of 1 to 32
bytes. The provider holds up to 16 registrations for the life of the process.
Repeating a registration succeeds. A different callback for the same counts,
index and name fails.

During a draw, the callback gets copies of visible node transforms and up to 64
wheel stations in world space. Positions use metres. Edit only drawn nodes and
set `changed` on each edited node. Each change applies to all visible primitives
of that node for this pass. The game keeps its mesh, body poses and collisions.
Do not retain the buffers or call game-thread physics APIs from a draw callback.

`DirtyLib_ModelPoseOwner()` returns an opaque token for the machine during the
callback on that thread. It returns zero outside a callback. Compare tokens to
tell identical machines apart. Never dereference a token, save it or pass it as
a `DirtyVehicle` handle. Clear mappings on site changes, rewind or replacement.

## Native large loaders on 27314317

Resolve `DirtyLib_RegisterLargeLoaderV1` using [dirtyfamilies.h](sdk/dirtyfamilies.h). Pass a catalogue ID of up to 12 characters. The loader reads `machines/<item>.toml` and keeps its spec separate from the stock loader cache. The client supplies a format-2 profile item with the same ID and calls the ordinary station offer API.

Require `native-loader-bucket-v1` for a starting bucket. On a fresh station delivery DirtyLib asks the game to build the loader's own `bucket` attachment before it registers the new bodies for physics. DirtyLib then pins that bucket to the loader. The game handles saved attachments and swaps. Keep the external item name `large_bucket` out of the internal attachment field. It selects the stock loader spec.

## Native haulers on 27314317

Resolve `DirtyLib_RegisterHaulerV1` using [dirtyfamilies.h](sdk/dirtyfamilies.h). Pass a catalogue ID of up to 12 characters. Register the same ID in the format-2 profile and offer it through the station API. The hauler reads `machines/<item>.toml` into its own spec during delivery and reload. The contract is `native-hauler-spec-v1`.

## Station trailer category

Resolve the optional `DirtyLib_RegisterTrailerOfferV1` export using the signature in `sdk/dirtylib.h`. Register a seated profile item with its normal ID, description and price. The `station-category-v1` contract places it in the trailer group and retains its same-ID shipment.

On 27397682, register the trailer with its format 2 item ID. The station groups the trailer after the offer and shipment succeed. When the game has a matching native trailer spec, DirtyLib lets the native trailer factory handle that ID. Other items keep their format 2 physics. Check the offer state before ordering.

Call native provider registration from a client worker after DLL load. A request can wait for DirtyLib to check the game files. On the game thread, query each [service](sdk/CAPABILITIES.md) before using a vehicle handle. Use the simulation event table for post-springs callbacks. The observed table can skip ticks.

On 27314317, require `native-trailer-spec-v1` for a towable trailer. Add a spec with the same name to the site's trailer list. At delivery and site load, DirtyLib lets the game skip the seated preview when it finds a matching native trailer. A profile item without a matching trailer keeps its own physics.

## Custom hooklift on 27314317

Resolve `DirtyLib_RegisterHookliftV1` using `DirtyRegisterHookliftV1` in [dirtyfamilies.h](sdk/dirtyfamilies.h). Register the stable item ID, a relative path such as `machines/hooklift_paving.toml` and a default body such as `tipper` before publishing the offer. Supply the resource under the mod's `override/machines` folder. The shared reader resolves the path under the game's data directory. An identical repeat succeeds. A conflicting registration, invalid path or unsupported build returns zero. The initial carried body applies to new deliveries only. A saved placement keeps its own body, including an empty carrier.
