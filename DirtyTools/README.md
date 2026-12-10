# DirtyTools for Dirt Town

DirtyTools adds flight, teleport, terrain brushes, Creative placement and shop controls to Dirt Town on Windows x64. It runs independently on Steam staging builds **27267753** and **27236198**.

## Install on Windows

1. Close Dirt Town. Download **DirtyTools-27267753.zip** under **Assets** on the [DirtyMods Releases page](https://github.com/Darkwiiyou/DirtyMods/releases/latest).
2. Right-click the ZIP and choose **Extract All**. Open the extracted folder and double-click **Install.cmd**. The installer finds Dirt Town in your Steam libraries and checks the executable.
3. Start Dirt Town through Steam.

The ZIP includes the shared `version.dll` loader. No separate mod loader download is required. DirtyTools and DirtyLib can be installed in either order. If the installer finds a different loader, it stops before copying. Keep the shared loader in place while another installed mod uses it.

For a custom game path, use **Manage → Browse local files** in Steam. Open PowerShell in the extracted folder and supply that path.

```powershell
.\Install.cmd -GameDirectory "D:\SteamLibrary\steamapps\common\Dirt Town"
```

## In game

Load a local site and press **Ctrl+F6** to open the menu. Open **Hotkeys** to change a binding.

| Action | Default control |
| --- | --- |
| Toggle flight on foot or in a vehicle | F3 |
| Fly | WASD to move, Space to rise, Ctrl to descend, Shift to boost |
| Turn a seated machine in flight | Q / E |
| Teleport to the ground under the crosshair | F2 |
| Jump forward | F4 |
| Save or recall a position | Move → Teleport |
| Pick a destination on the map | World → Map |

**Esc** closes DirtyTools. While assigning a hotkey, the first Esc cancels the assignment. Hover over **Hotkeys** to see the freelook binding. The default is backtick, which switches between the camera and the menu cursor while flying.

### Earthworks

Choose **World → Earthworks → Paint with mouse**. Scroll to change the brush radius from 1 to 16 m. Right-click to return to settings. Pile, Spread and Excavate also support **Pick ground under crosshair → Apply brush once**. Terrain edits can persist in the site save.

In **World → Earthworks → Excavate**, set **Remove up to (metric tons per stamp)**. Choose **All materials** to cut through successive layers, or select one material to stop at a different layer. Each click or drag stamp shares one limit across its footprint. If less material is available, the stamp removes that amount and reports the result.

| Brush | How to use it |
| --- | --- |
| Pile / Spread | Click to deposit material at the centre or spread it evenly. Drag one brush radius to place another stamp. |
| Rain | Hold the left button to release loose grains from 1–40 m. The blue footprint shows the landing area. **Mix two materials** sets the second material’s share by loose volume. The rate and per-hold mass limit apply to the whole mix. |
| Replace | Choose the source and destination materials. Replace converts the full matching surface layer and preserves ground height. |
| Restore | Pause over the ground for the preview. Green areas rise, amber areas lower, and blue indicates a layer change. Click or press Enter to restore, or drag to paint. For large brushes, keep the canvas open after release until the queued work finishes. |

### Creative, HUD and shop

On a local site, step out of the cab and open **Creative → Shop materials** to place a pipe or attachment. Choose **Pick placement on ground**, hold R and move the mouse to rotate, then click to confirm. Right-click cancels placement. The station checks delivery space and limits. Trees and boulders use the same ground picker. **World → Rocks** lets you move, break or remove individual rocks.

Use **Game → HUD** to position the speed display. The + and − buttons move it one pixel, and right-clicking a slider centres that axis. The **Shop** page controls the live catalogue and the catalogue used at next startup. With DirtyLib installed, **Game → Keys → Open DirtyLib mod settings** opens its shared menu.

## Update or uninstall

Close the game and run the new installer to update. It backs up recognized older files, keeps custom active catalogues and reports backup paths. To remove DirtyTools, restore the stock catalogue from the Shop page if you enabled an override, close the game, then move `mods/DirtyTools` outside the game. Player settings live under `%LOCALAPPDATA%\DirtyTools`.

To roll back an upgrade, close Dirt Town and copy the previous DLL backup over `mods/DirtyTools/DirtyTools.dll`. If the installer also migrated an older shop catalogue, restore the corresponding catalogue backups it reported.

## Build from source

Install Visual Studio with Desktop development with C++ and Python 3.11+. From this component’s folder, copy the matching `version.dll` from the DirtyTools release ZIP beside `Install.cmd`. Generate the shop profiles from your own supported game pack, then build and package.

```powershell
python source/tools/prepare_shop.py "D:\SteamLibrary\steamapps\common\Dirt Town\data.pack" mods/DirtyTools/catalogues
.\source\build.bat
python package_release.py
```

The ZIP is written under `Releases/`. Run `source\tests\run.bat` with the local Valley rock fixtures in `source/tests/`. Pass a ground fixture path to include the captured block replay. To build the loader from source, run `source\modloader\build.bat`. [Staging 27267753 verification record](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyTools/source/tests/staging-27267753.md)

## Credits

The original Dirt Town Trainer is by keemm4 on Nexus Mods. DirtyTools includes MIT-licensed code from veilednet’s trainer and Dear ImGui. Both license notices ship with the mod. [Original mod on Nexus Mods](https://www.nexusmods.com/dirttown/mods/66) · [Upstream trainer source](https://github.com/veilednet/DirtTownTrainer/tree/fca9fc9a8c37ce532bc04375323e5350a522795b) · [Dear ImGui source](https://github.com/ocornut/imgui/tree/5635ee045a44345c42ab906d341018a3123568a6)
