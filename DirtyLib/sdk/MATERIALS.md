# Material transfers v1

Builds 27397682 and 27267753 support loose grain intake. On 27397682, query `DIRTY_SERVICE_MATERIAL_TRANSFER` from the solo game thread. DirtyLib checks the game files, grain storage, GPU sync, ownership and removal code. A failed grain check leaves [properties and the outlet](CAPABILITIES.md) separate. Build 27314317 supports only those two services.

`DirtyLib_GetMaterialAPI(1)` returns the optional table in [dirtymaterials.h](dirtymaterials.h). Require `material-transfers-v1` in the client manifest and check table size/version before registering the client. Existing ABI tables are unchanged. Use the shared runtime tick on the main thread of a local solo site.

## Site capacity

Build 27314317 enforces 16 site materials. A grain with ID 16 or 17 can be stored without being counted. See the [native test and registry findings](MATERIAL_REGISTRY.md) before changing any ID limits.

## Properties and snapshots

Initialize `DirtyMaterialProperties.size`, then call `properties("asphalt", &p)`. The result includes the current site epoch, native material ID, observed density in kg/m³, volume per loose grain in m³ and the calibration match count. The adapter finds one uniquely best density field with at least three matching non-target reference rows. Asphalt, gravel and roadmix are excluded from the reference anchors, so their modified values are read from the actual table. Missing or ambiguous calibration and invalid requested densities fail; there is no nominal-density fallback. The field identification is build-specific evidence, not a general material schema. Properties are cached for one simulation tick and refreshed on a changed tick/site. Treat definitions as immutable during a transfer callback.

Supply 1–64 world-space AABBs, a mask of material IDs 0–15, and capacity 1–4096 to `snapshot`. Each axis of a box must be finite, ordered and no longer than 100 m. It copies matching active loose grains, excludes those still owned by a donor, and supplies opaque selection indices. Overlapping boxes do not duplicate grains. Bounded snapshots rotate through native slots to prevent rejected material from starving later candidates. Empty results are successful. Exact hopper/receiver tests and inventory capacity remain client policy.

No native pointers or native slot IDs escape. A successful new snapshot invalidates the earlier batch, including another client's batch. Consume immediately, before yielding to another client. The adapter skips GPU synchronization when its preliminary scan finds no candidate. A zero return from the game can mean the GPU has finished. DirtyLib checks that the pending flag cleared, then reads the slots again. On 27397682, DirtyLib checks the live grain count for each material before calling `commit`. Each removal must clear its slot and lower that count by one.

In an F8 dump, `injected` tracks signed volume changes. It can start at zero or go negative. Each successful removal subtracts one grain volume from this field. The outlet records accepted emissions in `ejected`. The game reports total material in `volumes`.

## Durable preparation and consumption

1. Plan accepted indices and the resulting inventory without changing live client state.
2. Call `consume(owner, batch, indices, count, commit, context)` in the same simulation tick. All indices must be distinct and belong to that batch.
3. The service validates owner, site, tick, complete native grain records, source ownership and material counts and tallies. It then invokes `commit` once. Return 1 only after the inventory and an interruption marker have been durably prepared together. Keep the callback short; do not call game APIs, change material definitions, yield or mutate grains from it. Reentrant transfers are rejected.
4. After successful preparation the batch is invalidated, the native grains are retired and measured grain volume is debited. Even a partial native failure cannot replay the batch.
5. Only after `DMAT_OK`, durably clear the interruption marker and publish the new client inventory. If the callback prepared successfully but consumption or marker completion fails, stop and preserve evidence for recovery.

`DMAT_UNAVAILABLE` means the thread/site is unavailable or another transfer is committing. `DMAT_INVALID` denotes invalid arguments; `DMAT_STALE` denotes an expired batch or changed grain; `DMAT_DENSITY` denotes unavailable density evidence; `DMAT_COMMIT` denotes failed durable preparation; `DMAT_IO` denotes a native view, synchronization, tally or retirement failure. Never treat a negative result as success. Return codes do not prove that a failed prepared transaction changed no native grains.

The API does **not** make SQLite and the game save atomic. A crash after a completed transfer but before the game saves may restore loose grains from an older game state. The client must reconcile its journal against the loaded tick; durable machine identity and exact same-tick save reconciliation remain separate problems. See the [DA-612C journal policy](../../DirtyAsphalt/JOURNAL.md).

## Verification

`Build.cmd` runs `tests/materials.cpp` against the production transfer policy with injected storage failures, and `tests/material_api.cpp` through the exported C table with native-shaped material rows. DA-612C's `runtime/check_combo_workflow.py` additionally exercises real SQLite preparation/recovery and intake query geometry. These establish controlled-fixture behavior. See the [test results](../VERIFICATION.md) for each build. Test GPU readback, loaded hauling, discharge, intake and a saved reload in a disposable solo site.
