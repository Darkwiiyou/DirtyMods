# DirtyLib terrain SDK

For custom vehicle collision on 27314317, use [`hull = true` on the selected format-2 bodies](SIMULATION_PROFILES.md#chassis-collision-and-soil-contact). The native site handles compression and displacement. Applying an extra depth or packing edit under the chassis can count that work twice.

Include `dirtyterrain.h`. Acquire the optional `DirtyLib_GetTerrainAPI` export with `GetProcAddress`, request version 1 and check the returned table size. Existing station clients may continue using the original SDK. Use the game thread in a loaded solo site on 27267753 or 27314317. Check [the current service and callback type](CAPABILITIES.md) first.

Call `grid` for the current terrain token, origin, cell size and dimensions. Convert a world coordinate to a grid cell with `floor((world - origin) / cell_size)` on each horizontal axis. Check the signed bounds before converting to unsigned. Resolve material names with `material` for this site. Use `siteName` when a tool should operate only on a particular test site. It returns the filename stem, without the directory or extension.

```cpp
DirtyTerrainGrid grid{};
DirtyTerrainSample road{};
int32_t asphalt = -1;
if (api->grid(&grid) != DTERR_OK ||
    api->material(grid.site, "asphalt", &asphalt) != DTERR_OK ||
    api->sample(grid.site, x, z, &road) != DTERR_OK) return;

DirtyTerrainEdit add{x, z, asphalt, 19661, 0.095, road.revision};
double cubicMetres = 0;
uint64_t receipt = 0;
if (api->apply(grid.site, &add, 1, &cubicMetres, &receipt) == DTERR_OK) {
    // Charge actual volume against the mod's own inventory.
    // api->undo(grid.site, receipt) can roll back an unconfirmed transfer.
}
```

A sample contains substrate-plus-layers elevation, up to four native material layers, normalized packing and a revision for optimistic concurrency. A material ID of -1 denotes an empty layer. Read the exposed layer with the returned `top` index. The adapter declines a column with occupied upper slabs, an invalid layer layout or unreadable native data.

Each batch contains 1 to 256 ordered operations and each delta is limited to one metre of added or removed depth. Supply the original sampled revision for all operations on the same column. Positive deltas add an exposed layer or extend the current one. Negative deltas remove only matching exposed material, capped by the available depth. Use zero delta and specify packing for a compaction-only pass. Packing ranges from 0 to 65535, or -1 to leave it untouched. Setting packing requires some of the specified material to remain at the surface. Water and unrelated material flags are preserved. The service changes the game's existing columns and material ledgers. The client owns material supply, grade targets, drive speed and contact-based compaction rules.

`apply` preflights the entire batch, checks native writeback and updates the material tallies. On success it returns one signed volume per edit, in cubic metres, measured from the representable layer depths. A failure after a partial write triggers reverse-order restoration. A failed rollback returns `DTERR_ROLLBACK_FAILED` and blocks further edits in that site context. Treat every non-OK result as a failed transfer. Keep inventory checkpoints on the same simulation thread. A caller can explicitly undo any of the eight most recent successful batches, provided the affected cells and material ledgers still match. Intervening edits to the same material can therefore invalidate an undo receipt even on another cell. Receipts and grid tokens are session-local. Re-query metadata and material IDs after a site load or a rewind.

Run the terrain fixtures through `DirtyLib/Build.cmd`. The transaction fixture exercises duplicate cells, partial writes, rollback and third-party changes. When available it also reads the captured Valley terrain column. A second fixture calls the public API against native-layout test buffers, including site changes, material IDs, occupied overhead slabs and handle expiry. It times 2,000 groups of 25 samples with and without an additional slab. These figures measure adapter overhead against a test getter. A signed-in player site is needed to measure frame impact, real native lookup and setter costs during play.
