# DirtyMods

## Dirt Town staging4 27601761 and public 27535554

**[Download both mods](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27601761-r2/DirtyMods-27601761.zip)** for Windows x64. Extract the ZIP, close Dirt Town and run **Install.cmd**. Run it again after switching Steam branches.

- **DirtyTools** supports staging4 and public in one DLL. New Creative pipes land at the preview location, including rotated placements.
- **DirtyLib** adds staging4 support for stations and vehicles, restores vehicle detection after reloading and corrects wheel-load readings.
- **Installation** selects the matching DirtyLib for either branch. The installers keep Keemm4 4.1.2 on both branches. The mod DLLs are unchanged from r1.

| Individual download | Steam build |
| --- | --- |
| [DirtyLib v1 for staging4](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27601761-r2/DirtyLib-v1-27601761.zip) | 27601761 |
| [DirtyLib v1 for public](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27601761-r2/DirtyLib-v1-27535554-412.zip) | 27535554 |
| [DirtyTools](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27601761-r2/DirtyTools-27601761.zip) | Both |

Flower Hill solo testing covered pipe placement, hauler delivery, driving, wheel readings and save reload. The wider fleet, material workflows and live replacement scenarios still need testing. See [DirtyLib verification](DirtyLib/VERIFICATION.md) and [DirtyTools checks](DirtyTools/source/tests/staging-27601761.md).

## Supported builds

| Mod | What it adds | Default key | Steam builds |
| --- | --- | --- | --- |
| [DirtyTools](#dirtytools) | Flight, teleport, terrain brushes, Creative placement and shop controls | **F6** | 27601761 (staging4, solo tested), 27535554 (solo tested), 27427751 (test), 27397682 (test), 27345207 (full), retains 27314317, 27290801, 27267753 and 27236198 |
| [DirtyLib](#dirtylib) | Shared settings, station listings, vehicle controls and terrain APIs for compatible mods | DirtyTools **Game → Keys** when present | 27601761 (staging4, solo tested), 27535554 (solo tested), 27427751 (test), 27397682 (test), 27345207 and 27314317 (full), 27290801 (station services), 27267753 (full) |

## Steam staging3 27427751

Use the [DirtyLib](Releases/DirtyLib-v1-27427751.zip) and [DirtyTools](Releases/DirtyTools-27427751.zip) test packages with a copy of your site.

## Steam staging3 27397682

Use the tested [DirtyLib](Releases/DirtyLib-v1-27397682.zip) and [DirtyTools](Releases/DirtyTools-27397682.zip) ZIPs on a disposable site. Both install orders passed. See the [DirtyLib checks](DirtyLib/VERIFICATION.md) and [DirtyTools checks](DirtyTools/source/tests/staging-27397682.md) for limits. The DirtyLib ZIP keeps the original SDK snapshot. Use the [current profile checker](DirtyLib/sdk/simulation_profile.py) for named tailgate frames.

### Checking the next update

Run the native build checks, [the session scan test](tests/check_session.cmd) and UpdateAnalyzer first. The session test checks that both mods skip invalid vehicle lists during menu previews. Before asking for a drive, run [verify_update.py](verify_update.py) on the new local packages with Python 3.11 or later. Supply the game folder and build number.

~~~powershell
python -B .\verify_update.py "$game" "$build" --previous .\Releases\verified-packages-27535554.json
~~~

Place both individual release ZIPs in the Releases folder before verifying. The script checks the game files, both ZIPs, official profiles, SDK tests and both install orders in a temporary folder. For 27601761, keep the published public DirtyLib archive and its verification report in Releases. The branch switch test also needs the original DirtyTools-27535554.zip from the [public r2 release](https://github.com/Darkwiiyou/DirtyMods/releases/tag/staging-27535554-r2). Add `--bundle --public-game "<public game folder>"` to test rollback and repeat installations and build the combined ZIP from the verified packages. Repeat `--keemm4-loader "path/to/version.dll"` for the 4.1.1 and 4.1.2 DLLs to check preservation, switching and rejection of modified copies. The 27601761 bundle refreshes the public installer from the verified public ZIP and keeps the original public runtime. Use `--fleet <directory>` to include the test yard's mod profiles. It never starts the game. Keep the previous report until the new packages pass.

Compare the installed files and the game separately from the ZIPs. Group affected controls, machines and one save and reload in a single yard visit. A change to a document or an offline checker alone needs no drive. A different game build still needs a compatibility review. The strict release report stays tied to the exact tested ZIP.

## Steam staging 27345207

Use **DirtyLib-v1-27345207.zip** and **DirtyTools-27345207.zip**. This tree includes the DirtyTools vehicle Fly position-slot fix for 27345207. The prior 27314317 packages remain installable for that executable. Running gear and large-loader bucket helpers are not remapped on 27345207 yet.

Older builds still have matching ZIPs under Releases. **27290801** DirtyLib covers station offers, prices and shipments. **27267753** DirtyLib adds the earlier full machinery APIs.

## Install

1. Close Dirt Town and back up your saves. Download [DirtyMods-27601761.zip](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27601761-r2/DirtyMods-27601761.zip) for staging4 or public. Use a separate solo site when trying staging4.
2. Right-click the download, choose **Extract All**, then run **Install.cmd** in the top folder. For the combined download, leave the Releases folder beside it. The combined installer checks both packages and installs them in order.
3. Start Dirt Town through Steam. Press **F6** to open DirtyTools.

The combined ZIP works offline. If you downloaded the repository instead, its root **Install.cmd** uses the individual ZIPs in Releases or downloads missing ones from GitHub. It verifies both SHA-256 hashes before installation.

If the installer asks for the game folder, right-click Dirt Town in Steam and select **Manage → Browse local files**. Open PowerShell in the extracted mod folder and supply the path Steam opened.

```powershell
.\Install.cmd -GameDirectory "D:\SteamLibrary\steamapps\common\Dirt Town"
```

### Keemm4's Dirt Town Mod Loader

**4.1.2** works on public and staging4. Keep your existing `version.dll` and run **Install.cmd** normally. The installers recognize the official download and one tested local build by [SHA-256](DirtyLib/VERIFICATION.md). Other builds with the same version number stop the installer before copying files. If you saw a conflict with version.dll in r1, extract the new ZIP into a fresh folder first.

**4.1.1** still works on public. For staging4, close the game and upgrade to [Keemm4's 4.1.2 player ZIP](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.2) before running **Install.cmd**. Alternatively, use `.\Install.cmd -UseBundledLoader` in the combined package to back up 4.1.1 and switch loaders. This disables Keemm4 features. After returning to public in Steam, `.\Install.cmd -RestoreKeemm4` restores that backup.

With no loader installed, the installers supply the bundled loader. If a different loader is detected, installation stops. Keep the file in place and report its version and SHA-256.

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
| Save or recall a position | Move → Teleport |
| Pick a destination on the map | World → Map |

**Esc** closes DirtyTools. While assigning a hotkey, the first Esc cancels the assignment. With DirtyTools open on a site, press **Backtick** (the key below Esc on a US keyboard) to look around. Press it again to return to the cursor. This works on foot, in a machine, and while flying. The menu and toolbars show your current binding. Select **Hotkeys** to change it.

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

Under **Creative > Trees**, choose **Move an existing tree** or **Delete an existing tree** and click the ground at its trunk. To move it, click clear ground at the destination. The tool replants a standing pine, birch or oak with its original size and orientation. To delete a tree, check its outline and click **Confirm deletion**.

To remove a delivered pipe, bucket, fork attachment, breaker or claw, step out of the cab and choose **Shop materials > Delete an existing shop item**. Click the item, check the selection, then confirm. Right-click cancels before confirmation.

Use **Game → HUD** to position the speed display. The + and − buttons move it one pixel, and right-clicking a slider centres that axis. The **Shop** page controls the live catalogue and the catalogue used at next startup. With DirtyLib installed, **Game → Keys → Open DirtyLib mod settings** opens its shared menu.

</details>

<details>
<summary>Update, roll back or remove DirtyTools</summary>

Close the game and run the new installer to update. It backs up recognized older files, keeps custom active catalogues and reports backup paths. To remove DirtyTools, restore the stock catalogue from the Shop page if you enabled an override, close the game, then move `mods/DirtyTools` outside the game. Player settings live under `%LOCALAPPDATA%\DirtyTools`.

To roll back an upgrade, close Dirt Town and copy the previous DLL backup over `mods/DirtyTools/DirtyTools.dll`. If the installer also migrated an older shop catalogue, restore the corresponding catalogue backups it reported.

</details>

## DirtyLib

Close the Forward Station and press **F10** to open the shared menu. Installed clients register their actions and settings. After changing a vehicle price, reopen the station to see it. Install vehicle packs separately to add machines to the game.

<details>
<summary>Menu key and station prices</summary>

Choose **Mod menu key** in the popup to rebind F10. You can also edit `mods/DirtyLib/DirtyLib.ini` before launch. To set a vehicle price, enter a whole currency amount in its section, clear its free-price checkbox and choose **Apply station price**. Reopen the station to see the result. The DirtyTools free catalogue takes precedence.

```ini
[DirtyLib]
MenuVK=121
[MJDT10]
StationPrice=980000
[NativeAsphalt]
StationPrice=150000
```

</details>

<details>
<summary>Update or remove DirtyLib</summary>

Close the game and run the new installer to update. It keeps `mods/DirtyLib/DirtyLib.ini` and creates adjacent backups of replaced library files. To remove DirtyLib, first remove any clients that depend on it, then move `mods/DirtyLib` outside the game with the game closed.

</details>

## Build from source

<details>
<summary>Build DirtyTools</summary>

Install Visual Studio with Desktop development with C++ and Python 3.11+. From the `DirtyTools/` source folder, copy the matching `version.dll` from the DirtyTools release ZIP beside `Install.cmd`. Generate the shop profiles from your own supported game pack, then build and package.

```powershell
python source/tools/prepare_shop.py "D:\SteamLibrary\steamapps\common\Dirt Town\data.pack" mods/DirtyTools/catalogues
.\source\build.bat
.\source\tests\run.bat
python package_release.py
```

The ZIP is written under `Releases/`. Run `source\tests\run.bat` with the local Valley rock fixtures in `source/tests/`. Pass a ground fixture path to include the captured block replay. To build the loader from source, run `source\modloader\build.bat`. [Staging 27267753 verification record](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyTools/source/tests/staging-27267753.md)

</details>

<details>
<summary>Build DirtyLib</summary>

Install Visual Studio with Desktop development with C++ and Python 3. From the `DirtyLib/` source folder, copy `version.dll` and `src/dt10_rig.inc` from the matching DirtyLib release ZIP to the same relative paths. The latter is the generated DT10 track geometry table. Run the following commands.

```powershell
$env:DIRTYLIB_STAGING_BUILD = "27601761"
.\Build.cmd
python package_release.py --station-27601761 --game "D:\SteamLibrary\steamapps\common\Dirt Town"
```

For public, use 27535554 in both commands and point `--game` at the matching game folder. The build also checks simulation events, machinery, material transfers and diagnostics. Packaging writes the installable ZIP under `Releases/`. [SDK guide](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyLib/DEVELOPING.md) · [Vehicle SDK](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyLib/sdk/VEHICLES.md) · [Terrain SDK](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyLib/sdk/TERRAIN.md)

</details>

## Credits

The original Dirt Town Trainer is by keemm4 on Nexus Mods. DirtyTools includes MIT-licensed code from veilednet’s trainer and Dear ImGui. Both license notices ship with the mod. [Original mod on Nexus Mods](https://www.nexusmods.com/dirttown/mods/66) · [Upstream trainer source](https://github.com/veilednet/DirtTownTrainer/tree/fca9fc9a8c37ce532bc04375323e5350a522795b) · [Dear ImGui source](https://github.com/ocornut/imgui/tree/5635ee045a44345c42ab906d341018a3123568a6)
