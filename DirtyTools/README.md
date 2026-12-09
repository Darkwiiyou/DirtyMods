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

Load a local site and press **Ctrl+F6** to open the menu. **F3** toggles flight on foot. Choose **World → Earthworks** for terrain brushes or **Creative → Shop materials** for placement. Open **Hotkeys** to change a binding. [Full control notes](README.txt)

In **World → Earthworks → Excavate**, set **Remove up to (metric tons per stamp)**. Choose **All materials** to cut through successive layers, or select one material to stop at a different layer. Each click or drag stamp shares one limit across its footprint. If less material is available, the stamp removes that amount and reports the result.

**Esc** closes DirtyTools. While assigning a hotkey, the first Esc cancels the assignment. Hover over **Hotkeys** to see the freelook binding. The default is backtick, which switches between the camera and the menu cursor while flying.

## Update or uninstall

Close the game and run the new installer to update. It backs up recognized older files, keeps custom active catalogues and reports backup paths. To remove DirtyTools, restore the stock catalogue from the Shop page if you enabled an override, close the game, then move `mods/DirtyTools` outside the game. Player settings live under `%LOCALAPPDATA%\DirtyTools`.

## Build from source

Install Visual Studio with Desktop development with C++ and Python 3.11+. From this component’s folder, copy the matching `version.dll` from the DirtyTools release ZIP beside `Install.cmd`. Generate the shop profiles from your own supported game pack, then build and package.

```powershell
python source/tools/prepare_shop.py "D:\SteamLibrary\steamapps\common\Dirt Town\data.pack" mods/DirtyTools/catalogues
.\source\build.bat
python package_release.py
```

The ZIP is written under `Releases/`. Run `source\tests\run.bat` with the local Valley rock fixtures in `source/tests/`. Pass a ground fixture path to include the captured block replay. [Source guide](source/README.md)

## Credits

The original Dirt Town Trainer is by keemm4 on Nexus Mods. This project uses MIT-licensed code from veilednet’s trainer source and includes the applicable license notices. [Original mod on Nexus Mods](https://www.nexusmods.com/dirttown/mods/66) · [Upstream trainer source](https://github.com/veilednet/DirtTownTrainer/tree/fca9fc9a8c37ce532bc04375323e5350a522795b)
