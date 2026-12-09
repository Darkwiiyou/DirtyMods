# DirtyLib for Dirt Town

DirtyLib v1 gives compatible Dirt Town mods shared settings, Forward Station listings, vehicle controls and terrain editing APIs. It runs independently on Windows x64 with Steam staging build **27267753**. Install it when a vehicle or other mod lists DirtyLib as a requirement.

## Install on Windows

1. Close Dirt Town. Download **DirtyLib-v1-27267753.zip** under **Assets** on the [DirtyMods Releases page](https://github.com/Darkwiiyou/DirtyMods/releases/latest).
2. Right-click the ZIP and choose **Extract All**. Open the extracted folder and double-click **Install.cmd**. The installer finds Dirt Town in your Steam libraries and checks the executable.
3. Start Dirt Town through Steam.

The ZIP includes the shared `version.dll` loader. No separate mod loader download is required. DirtyTools and DirtyLib can be installed in either order. If the installer finds a different loader, it stops before copying. Keep the shared loader in place while another installed mod uses it.

For a custom game path, use **Manage → Browse local files** in Steam. Open PowerShell in the extracted folder and supply that path.

```powershell
.\Install.cmd -GameDirectory "D:\SteamLibrary\steamapps\common\Dirt Town"
```

## In game

Close the Forward Station and press **F10** to open the shared menu. Installed clients register their actions and settings. After changing a vehicle price, reopen the station to see it. Install vehicle packs separately to add machines to the game.

## Update or uninstall

Close the game and run the new installer to update. It keeps `mods/DirtyLib/DirtyLib.ini` and creates adjacent backups of replaced library files. To remove DirtyLib, first remove any clients that depend on it, then move `mods/DirtyLib` outside the game with the game closed.

[Runtime settings and station price example](RUNTIME.md)

## Build from source

Install Visual Studio with Desktop development with C++ and Python 3. From this component’s folder, copy `version.dll` and `src/dt10_rig.inc` from the matching DirtyLib release ZIP to the same relative paths. The latter is the generated DT10 track geometry table. Run the following commands.

```powershell
.\Build.cmd
python package_release.py
```

The build runs adapter, grade, track, vehicle and terrain checks. Packaging writes the installable ZIP under `Releases/`. [SDK guide](DEVELOPING.md) · [Vehicle SDK](sdk/VEHICLES.md) · [Terrain SDK](sdk/TERRAIN.md)

## Credits

The original Dirt Town Trainer is by keemm4 on Nexus Mods. This project uses MIT-licensed code from veilednet’s trainer source and includes the applicable license notices. [Original mod on Nexus Mods](https://www.nexusmods.com/dirttown/mods/66) · [Upstream trainer source](https://github.com/veilednet/DirtTownTrainer/tree/fca9fc9a8c37ce532bc04375323e5350a522795b)
