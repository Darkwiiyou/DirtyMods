# Developing a DirtyLib client

Steam staging 27290801 supports station offers, price updates and same-ID shipment registration. Its compatibility manifest lists those capabilities. On 27267753 the full runtime adds four optional versioned interfaces. Clients can check availability before activating a feature.

- [Simulation and lifecycle events](sdk/RUNTIME.md) report site, seat, roster and simulation changes.
- [Machinery](sdk/MACHINERY.md) handles per-instance drive commands, wheel assembly, payload mass and contact.
- [Material transfers](sdk/MATERIALS.md) let a client prepare, commit or cancel a measured transfer.
- [Physics diagnostics](sdk/DIAGNOSTICS.md) expose wheel motion and timing samples.

## Dependency and lifecycle

Build a 64-bit Windows DLL with the headers in sdk. Deploy the client under <game>/mods/<your-mod>/ and install DirtyLib v1. Supply native vehicle definitions, controllers and models as a separate game vehicle package. MJDT10/station/station.cpp and NativeAsphalt/station/station.cpp are complete clients in the original Dirt Town Modding project.

Call dirtyLib() from a worker after DLL initialization. It loads the absolute sibling mods/DirtyLib/DirtyLib.dll relative to the executable, resolves DirtyLib_GetAPI, requests version 1 and checks the table. Its first result is cached for the session. A missing dependency therefore requires installing it and relaunching. The two plugin discovery orders are covered by the process tests. Other mods' global discovery and override precedence are unknown.

The exported signature is `const DirtyApi* DirtyLib_GetAPI(uint32_t version)` with C linkage. An unsupported version returns null. The table begins with `uint32_t size, version`. The following are member function pointer signatures, called as `api->offer(...)`, etc. The full C/C++ header is [sdk/dirtylib.h](sdk/dirtylib.h).

| Member signature | Contract |
| --- | --- |
| `int offer(const char* owner,const char* vehicle,const char* description,float price,int delivery)` | Queues a station listing for an existing board vehicle ID. A nonzero delivery requests a matching single-vehicle shipment. Identical registrations by the owner are idempotent. A conflicting claimant is rejected. |
| `int price(const char* owner,const char* vehicle,float price)` | Queues a finite, nonnegative price for an owned listing. Close the shop before requesting a change. |
| `int offerState(const char* owner,const char* vehicle)` | 0 absent for this owner, 1 queued, 2 last applied. State 2 records an adapter operation. Purchase, renderer refresh and delivery require separate verification. |
| `int menu(const char* owner,const char* key,const char* label,int initial,DirtyAction callback)` | Adds a row to the shared popup. Initial -1 creates an action with callback argument 1. Initial 0/1 creates a saved checkbox. Its new value is written before invoking the callback. |
| `int setting(const char* owner,const char* key,int fallback)` | Reads an integer from the owner's INI section. Read it on startup to apply saved checkbox state. |
| `int saveSetting(const char* owner,const char* key,int value)` | Writes an integer and returns success. Use consistent capitalization because Windows INI lookup is case-insensitive. |
| `void openMenu(void)` | Requests the popup for the next eligible foreground game-window message. |
| `int axis(const char* owner,const char* vehicle,const char* control,float value)` | Registers or changes an input value in [-1,1] for a named control declared on a vehicle class. A different owner cannot replace the binding. A successful registration alone does not establish a live native hook. |
| `void enableDt10Grade(void)` | Requests the build-specific DT10 grade sensor adapter. It shares the game's input slot with generic axes. |
| `int gradePanel(int toggle)` | Returns 0 inactive, 1 manual or 2 holding for a recently observed locally controlled DT10. A nonzero argument requests a short-lived toggle. |

DirtyAction is `void (*)(int value)`. Identifiers accept 1Ã¢â‚¬â€œ80 ASCII letters, digits, dots, underscores or hyphens. Registration strings are copied. Native menu callbacks execute on the game window thread. Keep callbacks short and keep their DLL loaded. The v1 lifecycle covers registration, queued application and process exit. There are no generic tick, vehicle-spawn, despawn, unload, unregister or rollback callbacks.

### Register a vehicle listing and a settings checkbox

Include `sdk/client.hpp` and run registration on a worker after DLL initialization.

```cpp
void setWorkingRange(int checked) {
    dirtyLib()->axis("MyGrader","my_grader","range_limit",checked ? 0.5f : 1.0f);
}
void registerGrader() {
    auto api=dirtyLib();
    if(!api || !api->offer("MyGrader","my_grader","Six-wheel grader",175000,1)) return;
    if(api->menu("MyGrader","WorkingRange","Working range",1,setWorkingRange))
        setWorkingRange(api->setting("MyGrader","WorkingRange",1));
}
```

Supply my_grader through a game vehicle package. Declare range_limit as a control in that vehicle and read it in the vehicle's controller. DirtyLib scopes axis values by vehicle class and named control. A second owner cannot replace an existing binding. Mods can register actions, persistent checkboxes, settings or listings independently. Menu callbacks run on the game window thread and should return promptly. Call price() while the station is closed to queue a live change. offerState() reports absent, queued or applied. An offer waits for a matching native board ID. Delivery=1 also needs an empty slot or compatible existing single-vehicle shipment. Incompatible deliveries stay queued. See DirtyLib.log alongside the DLL for adapter and registration results.

## Optional machinery extensions

The shared runtime exposes [per-instance vehicles](sdk/VEHICLES.md) and [bounded terrain edits](sdk/TERRAIN.md) through independent C tables. A client can discover them individually alongside the existing v1 ABI.

## Build boundary

The worker verifies the executable hash and native signatures. It locates the game's SDL window and processes registrations on its thread. Changes use the existing board, catalogue and shipment structures. The board must contain the vehicle before the offer can apply. An incompatible shipment stays queued. DirtyTools free startup profiles take precedence on application. Inspect DirtyLib.log beside the DLL for the reason a listing is waiting.

Opening the mod popup, changing a checkbox, requesting a price or setting an existing control value can happen during one session. The popup is a Win32 menu owned by DirtyLib. ABI v1 provides no insertion point in the game's native settings page. Install or replace DLLs, model/physics files, vehicle definitions and startup overrides before launch. An open shop is not synchronously rebuilt. The caller is responsible for closing it before a catalogue change.

The adapter retains older catalogue allocations after appending a new vehicle because another publisher or UI may hold references. Existing-price edits are in place. A long session registering many distinct IDs can consume additional memory. Applied registrations are not continually reconciled if another mod later replaces the catalogue. These constraints matter for a dynamic mod browser.

## After a game update

Run the analyzer handoff and compare against a saved supported build. Check board layout and readiness, shipment node insertion, catalogue row size and allocation, input-slot ownership and grade readings. Exercise the real vehicle clients, then certify purchases, seats and save/reload in a Steam-launched local site. Update the native adapter and compatibility.json together. A client also needs review if its own assets, script inputs or stock overrides changed. Record each supported client contract in the manifest.



## Per-instance model poses

Clients that need the exact machine can resolve `DirtyLib_ModelPoseOwner` alongside
the model-pose callback. This returns the current draw's native machine identity
on the calling thread and zero outside a callback. Refresh any mapping when the
site or its vehicle instances change. The compatibility contract is `model-pose-owner-v1`.

The optional `DirtyLib_RegisterModelPose` export accepts the ABI in
`sdk/dirtymodelpose.h`. Register a callback once with the original mesh's node
count, primitive count and a distinctive named marker at a known node index.
Matching draws supply world-space poses for authored nodes that have visible
primitives and the native wheel stations for that machine. The callback updates
the poses it needs and sets their `changed` flags. Coordinates and wheel travel
use metres. Each pass receives its own copy and leaves the mesh definition
available to every other vehicle instance. Registration spans the process
lifetime and accepts the same callback repeatedly. The generic draw dispatcher
also runs the DT10 belt animation.

## Station trailer category on 27267753

Resolve the optional `DirtyLib_RegisterTrailerOfferV1` export using the signature in `sdk/dirtylib.h`. Register an independently owned profile item with its normal ID, description and price. The station adapter places that item in the native trailer group and retains its same-ID shipment. The item definition supplies its physics and controls. The contract name is `station-category-v1`.
