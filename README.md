# DirtyMods

## Staging5 27700264 prerelease

> [!WARNING]
> **I haven't playtested this update in-game yet.** Back up your saves and start with a disposable solo site. Multiplayer is experimental.

**[Download DirtyLib and DirtyTools for Windows x64](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27700264-r1/DirtyMods-27700264.zip)**

**TL;DR** Both mods now support Dirt Town staging5 **27700264**. This build requires the bundled loader. Keemm4 4.1.6 reports this game revision as unsupported.

### Install

Close Dirt Town and extract the combined ZIP into a fresh folder.

- **No loader or already using the bundled loader** — Run `Install.cmd`.
- **Keemm4 4.1.1 through 4.1.6** — Open PowerShell in the extracted folder and run `.\Install.cmd -UseBundledLoader`. This backs up your existing `version.dll` and disables Keemm4 features while switched. Keep the backup. After returning to public 27535554, run `.\Install.cmd -RestoreKeemm4` from the same folder.

The combined ZIP also supports staging4 27634278 and public 27535554.

### What changed

- DirtyLib updates vehicle controls, station and shipment lookups, and simulation hooks for this patch.
- DirtyTools updates camera targeting, terrain edits, Creative placement and vehicle tuning.
- Experimental host and guest support is available under **F6 → Game → Multiplayer**. Use the same build on both PCs. Pair only with trusted players and verify their player numbers together. The host controls permissions and approves shared edits.

Automated tests loaded both mods together, checked pipe alignment and Creative operations, and verified installer upgrades and rollback. Driving, live terrain edits, two-player synchronization and save/reload still need [hands-on testing](DirtyTools/source/tests/staging-27700264.md).

## Previous staging5 build 27678834 only

**I haven't tested this update in-game yet.** Back up your saves and use a new solo site for testing.

**[Download DirtyMods r2 for Windows x64](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27678834-r2/DirtyMods-27678834.zip)** and extract it into a fresh folder. The installer selects DirtyLib for staging5, staging4 27634278 or public 27535554. DirtyTools covers all three builds. The [earlier r1 prerelease](https://github.com/Darkwiiyou/DirtyMods/releases/tag/staging-27678834-r1) requires the bundled loader on staging5.

On 27678834, the r2 installers keep **Keemm4 4.1.5 and 4.1.6** in place. Close Dirt Town and run `Install.cmd` normally. For older Keemm4 versions, extract the [4.1.6 player ZIP](https://github.com/veilednet/DirtTownModLoader/releases/download/v4.1.6/DirtTownModLoader_4.1.6.zip) into the game folder first.

Without an existing loader, `Install.cmd` supplies the bundled loader. To switch from an older Keemm4 on staging5, the combined `.\Install.cmd -UseBundledLoader` saves the old loader and disables Keemm4 features. Keep the backup. After switching back to public in Steam, run `.\Install.cmd -RestoreKeemm4` while the bundled loader is still active.

Isolated staging5 launches with Keemm4 4.1.5 and 4.1.6 loaded both mods and passed station and vehicle registration checks. Please use a new solo site for the [staging5 gameplay checks](DirtyTools/source/tests/staging-27678834.md).

## Stable release for staging4 27634278 and public 27535554

**[Download DirtyMods for Windows x64](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27634278-r2/DirtyMods-27634278.zip)** to get both mods. Extract the ZIP, close Dirt Town and run **Install.cmd**. Run it again after switching Steam branches.

- **DirtyTools** supports both builds in one DLL. Open **F6 > Earthworks > Compact** to fully compact a selected area. This release also fixes Sell trucks speed and departure timing on staging4.
- **DirtyLib** includes the updated station and vehicle adapters and the [optional controller API](DirtyLib/sdk/CONTROLLERS.md). Mods can read XInput controllers and request rumble. Physical controller input and vibration remain untested.
- **Installation** selects the matching DirtyLib. If you use Keemm4 on staging4, install [4.1.3](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.3) first.

| Individual download | Steam build |
| --- | --- |
| [DirtyLib v1 for staging4](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27634278-r2/DirtyLib-v1-27634278.zip) | 27634278 |
| [DirtyLib v1 for public](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27634278-r2/DirtyLib-v1-27535554-413.zip) | 27535554 |
| [DirtyTools](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27634278-r2/DirtyTools-27634278.zip) | Both |

On 27634278, a Flower Hill solo session with Keemm4 4.1.3 confirmed pipe placement, movement and deletion, driving the test hauler, and reloading the save while seated. See [DirtyLib verification](DirtyLib/VERIFICATION.md) and [DirtyTools checks](DirtyTools/source/tests/staging-27634278.md).

## Supported builds

| Mod | What it adds | Default key | Steam builds |
| --- | --- | --- | --- |
| [DirtyTools](#dirtytools) | Flight, teleport, terrain brushes, Creative placement and shop controls | **F6** | 27700264 and 27678834 (staging5, gameplay checks pending), 27634278 (staging4, solo tested), 27601761 (previous staging4), 27535554 (solo tested), 27427751 (test), 27397682 (test), 27345207 (full), retains 27314317, 27290801, 27267753 and 27236198 |
| [DirtyLib](#dirtylib) | Shared settings, station listings, vehicle controls and terrain APIs for compatible mods | DirtyTools **Game → Keys** when present | 27700264 and 27678834 (staging5, gameplay checks pending), 27634278 (staging4, solo tested), 27601761 (previous staging4), 27535554 (solo tested), 27427751 (test), 27397682 (test), 27345207 and 27314317 (full), 27290801 (station services), 27267753 (full) |

## Steam staging3 27427751

Use the [DirtyLib](Releases/DirtyLib-v1-27427751.zip) and [DirtyTools](Releases/DirtyTools-27427751.zip) test packages with a copy of your site.

## Steam staging3 27397682

Use the tested [DirtyLib](Releases/DirtyLib-v1-27397682.zip) and [DirtyTools](Releases/DirtyTools-27397682.zip) ZIPs on a disposable site. Both install orders passed. See the [DirtyLib checks](DirtyLib/VERIFICATION.md) and [DirtyTools checks](DirtyTools/source/tests/staging-27397682.md) for limits. The DirtyLib ZIP keeps the original SDK snapshot. Use the [current profile checker](DirtyLib/sdk/simulation_profile.py) for named tailgate frames.

### Checking the next update

Run the native build checks, [the session scan test](tests/check_session.cmd) and UpdateAnalyzer first. The session test checks that both mods skip invalid vehicle lists during menu previews. Before asking for a drive, run [verify_update.py](verify_update.py) on the new local packages with Python 3.11 or later. Supply the game folder and build number.

~~~powershell
python -B .\verify_update.py "$game" "$build" --previous .\Releases\verified-packages-27634278.json
~~~

For 27700264, put the two staging5 ZIPs in Releases. Use the exact DirtyLib-v1-27535554-416.zip and DirtyLib-v1-27634278-416.zip archives from [staging5 r2](https://github.com/Darkwiiyou/DirtyMods/releases/tag/staging-27678834-r2). Keep both previous verification reports and the original DirtyLib and DirtyTools ZIPs from the [public r2 release](https://github.com/Darkwiiyou/DirtyMods/releases/tag/staging-27535554-r2) for the upgrade test.

The first pass checks the game files, packages, official profiles, SDK tests and both install orders in a temporary folder. Review the generated report in the sibling temp folder and copy it to Releases. Repeat with `--bundle --public-game "<public game folder>"` to build and test the combined ZIP, rollback and branch switching. Repeat `--keemm4-loader "path/to/version.dll"` for versions 4.1.1 through 4.1.6 to test backup, restoration and rejection of modified copies. Use `--fleet <directory>` to include the test yard's mod profiles. This script never launches Dirt Town.

Compare the installed files and the game separately from the ZIPs. Group affected controls, machines and one save and reload in a single yard visit. A change to a document or an offline checker alone needs no drive. A different game build still needs a compatibility review. The strict release report stays tied to the exact tested ZIP.

## Steam staging 27345207

Use **DirtyLib-v1-27345207.zip** and **DirtyTools-27345207.zip**. This tree includes the DirtyTools vehicle Fly position-slot fix for 27345207. The prior 27314317 packages remain installable for that executable. Running gear and large-loader bucket helpers are not remapped on 27345207 yet.

Older builds still have matching ZIPs under Releases. **27290801** DirtyLib covers station offers, prices and shipments. **27267753** DirtyLib adds the earlier full machinery APIs.

## Install

1. Close Dirt Town and back up your saves. Download [DirtyMods-27634278.zip](https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-27634278-r2/DirtyMods-27634278.zip) for staging4 or public. Use a separate solo site when trying staging4.
2. Right-click the download, choose **Extract All**, then run **Install.cmd** in the top folder. For the combined download, leave the Releases folder beside it. The combined installer checks both packages and installs them in order.
3. Start Dirt Town through Steam. Press **F6** to open DirtyTools.

The combined ZIP works offline. The repository root **Install.cmd** uses the individual ZIPs in Releases and verifies both SHA-256 hashes before installation. It downloads missing ZIPs from the matching GitHub release.

If the installer asks for the game folder, right-click Dirt Town in Steam and select **Manage → Browse local files**. Open PowerShell in the extracted mod folder and supply the path Steam opened.

```powershell
.\Install.cmd -GameDirectory "D:\SteamLibrary\steamapps\common\Dirt Town"
```

### Keemm4's Dirt Town Mod Loader

**Build 27700264 requires the bundled loader.** Follow the [prerelease instructions](#staging5-27700264-prerelease) above.

**4.1.5 and 4.1.6** work on staging5 build 27678834, staging4 and public with the updated installers. **4.1.3 and 4.1.4** work on staging4 and public. Keep the official version.dll in place and run **Install.cmd** normally. All installers check the [exact loader hash](DirtyLib/VERIFICATION.md).

**4.1.1 and 4.1.2** still work on public. For 27634278, close Dirt Town and install [the 4.1.3 player ZIP](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.3). Alternatively run .\Install.cmd -UseBundledLoader from the combined package to back up the older loader. This disables Keemm4 features. After switching to public, .\Install.cmd -RestoreKeemm4 restores the backup.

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

Open **F6 > Earthworks** on a local site or as host. Choose a brush and scroll to change the radius from 1 to 16 m. Click or hold the left mouse button outside the menu to paint. Press **Esc** to deselect the tool. Terrain edits can persist in the site save.

| Brush | How to use it |
| --- | --- |
| Compact | Choose **All** or one exposed material. Click or drag to set compaction to 100% inside the circle without changing height or material quantities. Skips bare bedrock and blocks with caves or overhangs. |
| Pile / Circle | Hold to deposit material in a mound or evenly across the circle. |
| Spread | Push exposed material outwards within the circle while preserving its volume. |
| Excavate | Choose **All** to cut through successive layers, or choose one material to stop at a different layer. Adjust the density to change the cutting rate. |
| Flatten / Grade | Flatten cuts or fills to the height where the hold began. Grade follows the selected grade sticks. |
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
$env:DIRTYLIB_STAGING_BUILD = "27700264"
.\Build.cmd
python package_release.py --station-27700264 --game "D:\SteamLibrary\steamapps\common\Dirt Town"
```

For public or staging4, use 27535554 or 27634278 in both commands, add --output-dir build/previous to the packaging command and point `--game` at the matching game folder. The build also checks simulation events, machinery, material transfers and diagnostics. Packaging writes the installable ZIP under `Releases/`. [SDK guide](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyLib/DEVELOPING.md) · [Vehicle SDK](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyLib/sdk/VEHICLES.md) · [Terrain SDK](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyLib/sdk/TERRAIN.md)

</details>

## Credits

The original Dirt Town Trainer is by keemm4 on Nexus Mods. DirtyTools includes MIT-licensed code from veilednet’s trainer and Dear ImGui. Both license notices ship with the mod. [Original mod on Nexus Mods](https://www.nexusmods.com/dirttown/mods/66) · [Upstream trainer source](https://github.com/veilednet/DirtTownTrainer/tree/fca9fc9a8c37ce532bc04375323e5350a522795b) · [Dear ImGui source](https://github.com/ocornut/imgui/tree/5635ee045a44345c42ab906d341018a3123568a6)
