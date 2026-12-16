# Shared machinery on 27397682 and 27267753

For road drives on 27427751, use the [road API](ROAD.md) for steering pivots, a fifth axle or a rigid Tipper cradle.

`DirtyLib_GetMachineryAPI(1)` supplies the optional `machinery-physics-v1` table in `dirtymachinery.h`. Check its version and size. The existing base, vehicle, terrain and runtime tables are unchanged. The executable fingerprint must match before either native hook can install. Unknown or already-owned hook locations fail closed; no chaining over another loader is attempted.

Register immutable specifications on a startup worker after the runtime service reports ready. `registerRig` owns native drive inputs and payload updates for one vehicle class. `registerGear` owns wheel assembly for one class and profile-mod ID. Repeating the same specification and owner is idempotent. A different owner or changed specification is rejected; changing geometry or tuning requires relaunch. Each service accepts up to 64 registrations. Specifications are copied, and contain names, dimensions and limits rather than callbacks or engine pointers.

The wheel adapter supports the native pair of four-station vectors: eight wheels. Supply their design-height centres in metres, their body indices and names, the expected body count, root name and suspension values. The library verifies the profile-mod ID, registered definition, body names/count and original station-vector shape. It preserves the game's single factory call and its vector allocations. Completion attaches wheel contacts to the specified instance's bodies, after those bodies exist. Other machines pass through unchanged. It is not a general replacement for tracked vehicles or arbitrary wheel counts.

The rig specification declares up to 16 named native drive axes and eight payload carriers. Carrier dimensions describe a box approximation for added rotational inertia about the authored fixed load centre. Mass includes the body's factory mass; the load in kilograms is additional. The library verifies every carrier name, index, dynamic body, body generation and inertia before applying a batch. It uses the native mass setter and adjusts suspension spring/damper values using total gross mass and the declared frequency/damping ratio. This preflight does not make native physics changes a save transaction.

From a local solo site's game-thread callback, call `submit(owner, handle, &command)`. Each set bit in `axisMask` selects the corresponding declared axis; unselected axes retain the native cab input. Values must be finite and within [-1,1]. Payload values must be finite, nonnegative and within their carrier limits. `applyPayload=0` leaves mass alone. The library caches resolved control indices by loaded handle/definition, copies the caller-owned native cab input, and applies the submitted packet before the native physics step.

Refresh commands on each runtime `TICK`. They expire after two simulation ticks. `clear` immediately releases drive overrides for that handle; it does not discard carried material or reset the body's last physical mass. Removal, replacement, rewind and site changes invalidate the handle binding. Wrong-thread, network-site and stale-handle calls are unavailable. Return values are 1 for success, 0 for unavailable, -1 for invalid input and -2 for ownership or schema conflict. Neither submit nor clear serializes the command into a save.

`bodyContact` reads the named-material contact result for a checked format-2 body. A successful call with `touching=0` is distinct from an unavailable query. `cabToggle` reads the resolved control value above 0.5, using the game's bindings and latch state. These operations use public vehicle handles and require the solo game thread.

## Staging3 build 27397682

Check `DIRTY_SERVICE_MACHINERY` on the game thread. A matching build can report `DIRTY_CAP_REGISTER` until a rig or a vehicle axis attaches the shared step provider. Running gear has its own check. Keep all item IDs within 32 bytes.

Declare the exact format 2 body and wheel counts. Only wheeled rigs can take payload commands. Use a carrier with a fixed load centre and leave native container loads under game control. On the first payload step, DirtyLib checks that each live carrier still has its unloaded mass. It takes the inertia from that body, including the orientation of the principal axes. Each load starts from this baseline. The suspension keeps the original share of gross weight on each wheel. Send zero kg with `applyPayload=1` to unload before calling `clear`. A successful submit queues the command. A failed check at the physics step cancels it and logs the rejection.

A rig reserves its named axes against other owners in the vehicle API. A selected rig axis takes priority over a single-axis override from the same owner. The game keeps all other inputs. Seat exit clears pending commands for the old machine. Focus loss clears all commands and blocks new submissions until focus returns. Neither event removes weight already on a carrier.

`cabToggle` reads the current value by its resolved index. `bodyContact` reads the same material result as the format 2 script call `Body:touching()`. A cutting edge pressed into dirt can return 1. A chassis resting on its wheels returns 0. Use the vehicle wheel query for tyre contact.

## Earlier client checks on 27267753

The DA-612C declares its eight-wheel layout in `DirtyAsphalt/runtime/running_gear.hpp` and carrier/control specification in `combo_payload.hpp`. Gearing, steering feedback, assist decisions and load distribution remain mod policy. The shipped controller no longer installs wheel or physics-step hooks. Conditional reference adapters in its native test harness remain available for independent fixture comparisons.

`Build.cmd` exercises registration/ownership, immutable specifications, twin handle isolation, input preservation, expiration, clear, replacement/rewind and wheel remapping. Native DA-612C benches exercise the installed shared wheel factory and the production payload implementation against real physics routines. They use controlled sites/commands; loaded-site driving, focus changes, material transfer and save/reload still need player-session acceptance. Loose-grain/material adapters and journal/density provenance are separate remaining work.
