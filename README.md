# DirtyMods

**Current source and next release support only Steam public 27535554 (stable) and staging5 27700264.** We’ve retired staging4 and all earlier game builds. For an older game, use the [matching archived release](https://github.com/Darkwiiyou/DirtyMods/releases).

## What’s new in source

DirtyLib adds Goodgui’s [custom vehicle display rows](DirtyLib/sdk/VEHICLE_PANEL.md), [pivot steering and a fifth driven axle](DirtyLib/sdk/ROAD.md), and [stock Tipper cradles and tailgate controls](DirtyLib/sdk/TIPPER.md). Vehicle mods opt in on solo sites. The old asphalt compaction extension is excluded. **Earthworks → Compact** remains available in DirtyTools.

Both builds passed offline checks. The new vehicle services still need [in-game testing](DirtyLib/VERIFICATION.md).

## Install

[Download the published 27700264 r2 prerelease](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27700264-r2/DirtyMods-27700264.zip). This download and the repository’s root installer still use the previous release. The new services are in source only.

1. Close Dirt Town, extract the ZIP to a fresh folder and run `Install.cmd`. Repeat after switching Steam branches. The installer selects the matching DirtyLib. DirtyTools uses one DLL for both builds.
2. Use [Keemm4 4.1.7](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.7) on staging5. Public also accepts recognized Keemm4 4.1.1 through 4.1.6 loaders. If no loader is present, the installer supplies one.
3. Start Dirt Town and press **F6**. Back up saves before testing.

To switch from an older Keemm4 loader on staging5, `.\Install.cmd -UseBundledLoader` backs it up and disables Keemm4 features. Return to public and run `.\Install.cmd -RestoreKeemm4` to restore it.

**Multiplayer is experimental.** Use the same build on both PCs. Pair only with trusted players under **F6 → Game → Multiplayer**. See the [player guide](DirtyTools/README.txt).

## DirtyTools

<details>
<summary>Controls, brushes and Creative placement</summary>

Load a local site and press **F6** to open the menu. Open **Hotkeys** to change a binding.

| Action | Default control |
| --- | --- |
| Toggle flight on foot or in a vehicle | F3 |
| Fly | WASD to move, Space to rise, Ctrl to descend, Shift to boost |
| Turn a seated machine in flight | Q / E |
| Teleport to the ground under the crosshair | F2 |
| Jump forward | F4 |
| Save or recall a position | Move â†’ Teleport |
| Pick a destination on the map | World â†’ Map |

**Esc** closes DirtyTools. While assigning a hotkey, the first Esc cancels the assignment. With DirtyTools open on a site, press **Backtick** (the key below Esc on a US keyboard) to look around. Press it again to return to the cursor. This works on foot, in a machine, and while flying. The menu and toolbars show your current binding. Select **Hotkeys** to change it.

### Earthworks

Open **F6 > Earthworks** on a local site or as host. Choose a brush and scroll to change the radius from 1 to 16 m. Click or hold the left mouse button outside the menu to paint. Press **Esc** to deselect the tool. Terrain edits can persist in the site save.

| Brush | How to use it |
| --- | --- |
| Compact | Choose **All** or one exposed material. Click or drag to set compaction to 100% inside the circle without changing height or material quantities. Skips bare bedrock and blocks with caves or overhangs. |
| Pile / Circle | Hold to deposit material in a mound or evenly across the circle. |
| Spread | Push exposed material outwards within the circle while preserving its volume. |
| Excavate | Choose **All** to cut through successive layers, or choose one material to stop at a different layer. Adjust the density to change the cutting rate. |
| Flatten / Grade | Flatten cuts or fills to the height where the hold began. Grade follows the selected grade sticks. |
| Rain | Hold the left button to release loose grains from 1â€“40 m. The blue footprint shows the landing area. **Mix two materials** sets the second materialâ€™s share by loose volume. The rate and per-hold mass limit apply to the whole mix. |
| Replace | Choose the source and destination materials. Replace converts the full matching surface layer and preserves ground height. |
| Restore | Pause over the ground for the preview. Green areas rise, amber areas lower, and blue indicates a layer change. Click or press Enter to restore, or drag to paint. For large brushes, keep the canvas open after release until the queued work finishes. |

### Creative, HUD and shop

On a local site, step out of the cab and open **Creative â†’ Shop materials** to place a pipe or attachment. Choose **Pick placement on ground**, hold R and move the mouse to rotate, then click to confirm. Right-click cancels placement. The station checks delivery space and limits. Trees and boulders use the same ground picker. **World â†’ Rocks** lets you move, break or remove individual rocks.

Under **Creative > Trees**, choose **Move an existing tree** or **Delete an existing tree** and click the ground at its trunk. To move it, click clear ground at the destination. The tool replants a standing pine, birch or oak with its original size and orientation. To delete a tree, check its outline and click **Confirm deletion**.

To remove a delivered pipe, bucket, fork attachment, breaker or claw, step out of the cab and choose **Shop materials > Delete an existing shop item**. Click the item, check the selection, then confirm. Right-click cancels before confirmation.

Use **Game â†’ HUD** to position the speed display. The + and âˆ’ buttons move it one pixel, and right-clicking a slider centres that axis. The **Shop** page controls the live catalogue and the catalogue used at next startup. With DirtyLib installed, **Game â†’ Keys â†’ Open DirtyLib mod settings** opens its shared menu.

</details>

<details>
<summary>Update, roll back or remove DirtyTools</summary>

Close the game and run the new installer to update. It backs up recognized older files, keeps custom active catalogues and reports backup paths. To remove DirtyTools, restore the stock catalogue from the Shop page if you enabled an override, close the game, then move `mods/DirtyTools` outside the game. Player settings live under `%LOCALAPPDATA%\DirtyTools`.

To roll back an upgrade, close Dirt Town and copy the previous DLL backup over `mods/DirtyTools/DirtyTools.dll`. If the installer also migrated an older shop catalogue, restore the corresponding catalogue backups it reported.

</details>

## DirtyLib

[DirtyLib](DirtyLib/README.md) gives code mods access to the station, vehicle controls, controller input, terrain and materials. It works without DirtyTools. Start with the [SDK guide](DirtyLib/DEVELOPING.md) and [service availability](DirtyLib/sdk/CAPABILITIES.md).

## Build from source

Use Visual Studio x64 C++ tools and Python. Follow the [DirtyLib build instructions](DirtyLib/README.md#build-and-test). For DirtyTools, run the following commands from the repository root with the bundled `version.dll` from the published release in `DirtyTools`.

~~~powershell
.\DirtyTools\source\build.bat
.\DirtyTools\source\tests\run.bat
python DirtyTools/package_release.py
~~~

To test local builds, extract each newly built ZIP separately and run its own `Install.cmd`. The root command verifies published ZIP hashes.

## Credits

- **Darkwiiyou** — DirtyMods project lead, DirtyLib and its SDK, original DirtyTools Earthworks and rock tools, Creative placement, shop profiles, controller support, multiplayer and game updates.
- **Keemm4 / veilednet** — [Original Dirt Town Trainer](https://www.nexusmods.com/dirttown/mods/66), [v1.2 source](https://github.com/veilednet/DirtTownTrainer/tree/fca9fc9a8c37ce532bc04375323e5350a522795b) and bundled loader.
- **Goodgui** — Speed HUD positioning, menu and input improvements, material redistribution with Spread, Flatten and Grade, staging3 ports, custom vehicle displays, steering pivots, fifth axles and stock Tipper support.
- **Omar Cornut and contributors** — [Dear ImGui](https://github.com/ocornut/imgui/tree/5635ee045a44345c42ab906d341018a3123568a6).

At [the r2 snapshot](https://github.com/Darkwiiyou/DirtyMods/tree/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyTools/source/src), surviving DirtyTools source lines trace to Darkwiiyou (44.2%, including the confirmed first import), Keemm4 (41.3%) and Goodgui (14.5%). These historical percentages exclude DirtyLib.

The [trainer](DirtyTools/LICENSE-trainer.txt) and [Dear ImGui](DirtyTools/LICENSE-imgui.txt) MIT notices ship with DirtyTools.
