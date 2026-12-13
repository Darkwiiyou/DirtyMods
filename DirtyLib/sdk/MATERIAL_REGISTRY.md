# Site material capacity on staging2 27314317

**Decision.** Keep native IDs in the range 0–15. Neither stock site has a free slot. Adding two rows to the site table would fail during loading. Extending only the loader and volume ledgers would still leave two material IDs invisible to native grain accounting.

This investigation covers Dirt Town 0.2.0 revision `4b79ec0bbdee`. The [test](../tests/material_registry_27314317.py) pins the executable and pack SHA-256 hashes from [the build manifest](../compatibility-27314317.json). Addresses below are RVAs for that executable only.

## Stock data

The pack's `materials/materials.toml` has 18 definitions. The two entries with `default = false` are `blue_ore_2` and `rusty_ore_2`. Aliases give existing materials additional names.

| Stock configuration | How the site selects materials | Missing definitions | Dirt ID |
| --- | --- | --- | --- |
| `sites/valley/valley.toml` | Explicit 16 names in `site.materials` | `clay`, `moraine` | 10 |
| `sites/flower_hill/flower_hill.toml` | No explicit list, 16 default entries | `blue_ore_2`, `rusty_ore_2` | 12 |

Resolve each name on the loaded site. For example, native ID 2 means asphalt on Valley and clay in the default table. An Earthworks button position is never a substitute for a native ID.

## Executable evidence

| Path | Observation |
| --- | --- |
| Table construction | The loader advances by `0x170` bytes per row at `0x5E1FC2`. At `0x5E27A1` it compares the table span with `0x1700` bytes. Up to 16 rows pass this check. Larger spans supply 16 as the diagnostic capacity at `0x5E27B8`. Both the explicit list and the default list go to the fatal reporter at `0x1989CA0`, from `0x5E3A8C` and `0x5E27E0` respectively. The reporter calls the CRT exit path with status 1. Both diagnostics identify the grain pool and the spill portion of a load record. |
| Rain | Discharge calls the pool append routine at `0x106801F`. On success it indexes the emitted-volume ledger at session offset `0x1DB18` by material ID. A successful append alone cannot establish correct accounting. |
| Grain counters | Append at `0x12EB040` writes a 48-byte grain, increments the total at pool offset `0xC58`, then checks ID ≤ 15 at `0x12EB144` before incrementing the corresponding 32-bit counter. Two other paths check the same boundary at `0x12EAEA1` and `0x12EC473`. |
| Recount and presence | The routine at `0x12FB970` clears four 16-byte groups at offsets `0xC14` through `0xC53` and applies the same ID check at `0x12FBB3B`. The next fields at `0xC54` and `0xC58` are separate counters. Growing the array in place would overlap them. The mask routine at `0x12F7210` checks bits 0–15 and stores its result at `0xC64`. |
| Saved loads and ledgers | The save reader resolves names against the current site at `0x103A1FA`. An unresolved name reaches the dropped-ledger diagnostic at `0x103A212`. The load reader at `0x100F240` validates and remaps the palette. Its failure paths distinguish an emptied container from an unassigned load left on the file ledger. The same routine masks cell IDs with `0x1F` at `0x100F6FE` and other layer reads. Five bits in a cell do not establish five-bit support across the simulation. |

## Reproduce

Run from the project root with Windows x64 Python 3.11 or newer. Supply the matching game directory.

```powershell
python DirtyLib/tests/material_registry_27314317.py "C:\Program Files (x86)\Steam\steamapps\common\Dirt Town"
```

The test checks both hashes and reads the stock lists with the project's Update Analyzer pack reader. A standalone DirtyLib copy without that reader skips list enumeration. It maps a temporary copy of the executable without starting the game, reads the loader operands, then calls the original append and mask routines on fresh, preallocated test pools. Each case checks the stored ID, record length, total count, all 16 counters and three masks. No mod, game file or save is changed.

| Native test | Grain stored | Total incremented | Correct material counter incremented | Detected by matching mask |
| --- | --- | --- | --- | --- |
| Each ID 0–15 | Yes | Yes | Yes | Yes |
| Each ID 16–17 | Yes | Yes | No | No |

Both the checkout and standalone tests passed. Wrong executable and pack fixtures were rejected separately. The loader branch and save handling were inspected statically. The test does not exercise the fatal path, serialized spill format, GPU simulation, gameplay, networking or a saved reload.

## Scope of a future extension

A separate new site could choose a different set of 16 after checking all required recipes, missions, fines, weather and machine references. Reusing slots in an existing site risks changing material identity or losing saved quantities. Neither approach gives all 18 materials simultaneously.

Before exposing more IDs, establish independent storage for counters and spill quantities, update every producer and consumer including mask evaluation and recount, and verify any GPU and save representations. Test ID 15 alongside 16 and 17 through Rain, settling, excavation, hauling, partial discharge, compaction and reload. Reconcile each material's volume at every step, including a mixed load and an existing 16-material save. Keep the existing [property and outlet limits](MATERIALS.md) until those checks pass.
