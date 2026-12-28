# Build from source

<details>
<summary>Build DirtyTools</summary>

Install Visual Studio with Desktop development with C++ and Python 3.11+. From the `DirtyTools/` source folder, copy the matching `version.dll` from the DirtyTools release ZIP beside `Install.cmd`. Generate the shop profiles from your own supported game pack, then build and package.

```powershell
python source/tools/prepare_shop.py "D:\SteamLibrary\steamapps\common\Dirt Town\data.pack" mods/DirtyTools/catalogues
.\source\build.bat
.\source\tests\run.bat
.\source\tests\hud_layout_test.bat
python package_release.py
.\Install.cmd -GameDirectory "D:\Test\Dirt Town"
```

The ZIP is written under `Releases/`. If available, place both local Valley rock fixtures in `source/tests/` before running the tests. Pass a ground fixture path to include the captured block replay. To build the loader from source, run `source\modloader\build.bat`. [Staging 27267753 verification record](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyTools/source/tests/staging-27267753.md)

</details>

<details>
<summary>Build DirtyLib</summary>

Install Visual Studio with Desktop development with C++ and Python 3. From the `DirtyLib/` source folder, copy `version.dll` from the matching DirtyLib release ZIP beside `Build.cmd`. Run the following commands.

```powershell
$env:DIRTYLIB_STAGING_BUILD = "27700264"
.\Build.cmd
python package_release.py --station-27700264 --game "D:\SteamLibrary\steamapps\common\Dirt Town"
```

For public or staging4, use 27535554 or 27634278 in both commands, add --output-dir build/previous to the packaging command and point `--game` at the matching game folder. The build also checks simulation events, machinery, material transfers and diagnostics. Packaging writes the installable ZIP under `Releases/`. [SDK guide](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyLib/DEVELOPING.md) · [Vehicle SDK](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyLib/sdk/VEHICLES.md) · [Terrain SDK](https://github.com/Darkwiiyou/DirtyMods/blob/main/DirtyLib/sdk/TERRAIN.md)

</details>

## Checking the next update

Run the native build checks, [the session scan test](tests/check_session.cmd) and UpdateAnalyzer first. The session test checks that both mods skip invalid vehicle lists during menu previews. Before asking for a drive, run [verify_update.py](verify_update.py) on the new local packages with Python 3.11 or later. Supply the game folder and build number.

~~~powershell
python -B .\verify_update.py "$game" "$build" --previous .\Releases\verified-packages-27634278.json
~~~

For 27700264, put the two staging5 ZIPs in Releases. Use the exact DirtyLib-v1-27535554-417.zip and DirtyLib-v1-27634278-417.zip archives from [27700264 r2](https://github.com/Darkwiiyou/DirtyMods/releases/tag/staging-27700264-r2). Keep both previous verification reports and the original DirtyLib and DirtyTools ZIPs from the [public r2 release](https://github.com/Darkwiiyou/DirtyMods/releases/tag/staging-27535554-r2) for the upgrade test.

The first pass checks the game files, packages, official profiles, SDK tests and both install orders in a temporary folder. Review the generated report in the sibling temp folder and copy it to Releases. Repeat with `--bundle --public-game "<public game folder>"` to build and test the combined ZIP, rollback and branch switching. Repeat `--keemm4-loader "path/to/version.dll"` for versions 4.1.1 through 4.1.7 to test backup, restoration and rejection of modified copies. Use `--fleet <directory>` to include the test yard's mod profiles. This script never launches Dirt Town.

Compare the installed files and the game separately from the ZIPs. Group affected controls, machines and one save and reload in a single yard visit. A change to a document or an offline checker alone needs no drive. A different game build still needs a compatibility review. The strict release report stays tied to the exact tested ZIP.
