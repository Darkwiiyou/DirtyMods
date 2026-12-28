# DirtyMods

Two Windows x64 mods for **Dirt Town**. **DirtyTools** adds terrain brushes, Creative tools, flight and shop controls. **DirtyLib** provides shared settings, station listings and vehicle APIs for other mods. You can install either one on its own.

**Current source and next release support only Steam public 27535554 (stable) and staging5 27700264.** We’ve retired staging4 and all earlier game builds. For an older game, use the [matching archived release](https://github.com/Darkwiiyou/DirtyMods/releases).

## What’s new in source

DirtyTools adds [tree and boulder destroy brushes](#creative) under **F6 → Creative**. Both delete in batches without confirmation. Check the preview before holding the mouse button.

DirtyLib adds Goodgui’s [custom vehicle display rows](DirtyLib/sdk/VEHICLE_PANEL.md), [pivot steering and a fifth driven axle](DirtyLib/sdk/ROAD.md), and [stock Tipper cradles and tailgate controls](DirtyLib/sdk/TIPPER.md). Vehicle mods opt in on solo sites. The old asphalt compaction extension is excluded. **Earthworks → Compact** remains available in DirtyTools.

On both supported builds, automated solo tests on Flower Hill verified that each brush selected and removed two objects within 5 m and left a third at 6 m intact. The tests called the brush logic directly. Mouse controls, visible outlines and save persistence still need a player check.

Both builds passed offline checks. The new vehicle services still need [in-game testing](DirtyLib/VERIFICATION.md).

## Install

[Download the published 27700264 r2 prerelease](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27700264-r2/DirtyMods-27700264.zip). This download and the repository’s root installer still use the previous release. The new vehicle services and brushes require a source build.

1. Close Dirt Town and back up your saves.
2. Extract the entire ZIP into a fresh folder. Keep `Releases` beside `Install.cmd`.
3. Run **Install.cmd**, launch through Steam and press **F6** in a site. Rerun the matching installer after switching Steam branches.

If auto-detection fails, use Steam → Manage → Browse local files. From the extracted folder, run `.\Install.cmd -GameDirectory "D:\SteamLibrary\steamapps\common\Dirt Town"` with your path.

### Already using Keemm4’s loader?

Use [Keemm4 4.1.7](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.7) on staging5. Public also accepts recognized Keemm4 4.1.1 through 4.1.6 loaders. If no loader is present, the installer supplies one.

<details>
<summary>Switch loaders, update or uninstall</summary>

- On staging5, use `.\Install.cmd -UseBundledLoader` to back up a recognized older loader and switch. Keemm4’s features are unavailable while switched. After returning to public 27535554, run `.\Install.cmd -RestoreKeemm4` with the bundled loader still active. An unknown loader stops installation.
- To update, close the game and rerun the matching installer. It keeps settings and reports backups of recognized files it replaces. To roll back, restore those backups with the game closed.
- To remove DirtyTools, first restore the stock catalogue in **Money → Shop** if you changed it. Close the game and move `mods/DirtyTools` outside the game folder. Settings remain in `%LOCALAPPDATA%\DirtyTools`.
- Remove dependent mods before moving `mods/DirtyLib` out of the game. Keep `version.dll` if another mod uses it.

</details>

## DirtyTools

| Action | Default |
| --- | --- |
| Open the menu or change bindings | **F6** → Hotkeys |
| Deselect a tool, then close the menu | **Esc** twice |
| Toggle freelook or switch temporarily | **Backtick** or hold **right mouse** |
| Teleport to the crosshair, jump forward or use the map | **F2**, **F4** or **Move → Teleport** |
| Toggle flight on foot or in a vehicle | **F3**, then WASD, Space / Ctrl, Shift to boost and Q / E to turn a machine |
| Adjust the speed display or shop catalogue | **Game → HUD** or **Money → Shop** |

### Creative

Open **F6 → Creative** on a solo site or as host.

| Category | One object | Area removal |
| --- | --- | --- |
| **Trees** | Move or delete an existing tree by clicking the base of its trunk. Confirm single deletions. | **Existing trees → Destroy brush** removes standing trees whose roots fall inside the circle. Fallen trees and logs have a separate site-wide cleanup button. |
| **Boulders** | Choose **Select a boulder**, click one, then choose **Move**, **Break** or **Destroy**. | **Existing boulders → Destroy brush** removes loose boulders whose centers fall inside the circle. |
| **Shop materials** | Step out of the cab to place a pipe or attachment, move a pipe or delete a delivered item. | — |

**Brushes delete without confirmation.** Aim at the ground, scroll to set a **1–50 m** radius and check the highlighted targets and count. Hold left mouse to clear in batches. Attached objects are skipped. Press **Esc** to stop. Test on a spare save first. Placing another object nearby can rebuild the block and bring back previously removed objects.

To place an object, choose **Pick placement on ground**, hold **R** and move the mouse to rotate, then left-click to place.

### Earthworks

Choose a brush, scroll to resize and hold left mouse over the ground. **Pile** and **Circle** deposit material. **Spread** moves it outward. **Excavate** cuts, **Flatten** levels and **Grade** follows grade sticks. **Compact** packs the surface without changing its height. **Rain** drops loose grains, **Replace** swaps exposed material and **Restore** previews the original ground. [Full controls](DirtyTools/README.txt)

### Multiplayer

**Experimental.** Use the same build on both PCs and pair only with trusted players under **Game → Multiplayer**. The host grants specific requests. Guests cannot use the destroy brushes. Two-player synchronization and save/reload still need in-game testing.

## DirtyLib

Compatible mods can register actions under **F6 → Game → Keys**. Vehicle packs install separately. DirtyLib keeps client settings in `mods/DirtyLib/DirtyLib.ini`. [SDK guide](DirtyLib/DEVELOPING.md) · [Vehicles](DirtyLib/sdk/VEHICLES.md) · [Terrain](DirtyLib/sdk/TERRAIN.md) · [Controllers](DirtyLib/sdk/CONTROLLERS.md) · [Verification](DirtyLib/VERIFICATION.md)

## Build from source

See [build, test and packaging instructions](BUILDING.md). To test the new brushes, run `DirtyTools\Install.cmd` from your packaged build. The repository root installer verifies published ZIP hashes.

## Credits

- **Darkwiiyou** — DirtyMods project lead, DirtyLib and its SDK, original DirtyTools Earthworks and rock tools, Creative placement, shop profiles, controller support, multiplayer, tree brush and game updates.
- **Keemm4 / veilednet** — [Original Dirt Town Trainer](https://www.nexusmods.com/dirttown/mods/66), [v1.2 source](https://github.com/veilednet/DirtTownTrainer/tree/fca9fc9a8c37ce532bc04375323e5350a522795b) and bundled loader.
- **Goodgui** — Speed HUD positioning, menu and input improvements, material redistribution with Spread, Flatten and Grade, staging3 ports, custom vehicle displays, steering pivots, fifth axles and stock Tipper support.
- **SmackTheJack427-commits** — [Boulder destroy brush](https://github.com/Darkwiiyou/DirtyMods/pull/2), preview counts, held-object checks and scan improvements.
- **Omar Cornut and contributors** — [Dear ImGui](https://github.com/ocornut/imgui/tree/5635ee045a44345c42ab906d341018a3123568a6).

At [the r2 snapshot](https://github.com/Darkwiiyou/DirtyMods/tree/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyTools/source/src), surviving DirtyTools source lines trace to Darkwiiyou (44.2%, including the confirmed first import), Keemm4 (41.3%) and Goodgui (14.5%). This count predates both brushes and excludes DirtyLib.

The [trainer](DirtyTools/LICENSE-trainer.txt) and [Dear ImGui](DirtyTools/LICENSE-imgui.txt) MIT notices ship with DirtyTools.
