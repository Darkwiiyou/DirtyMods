# DirtyMods

Two independent mods for the Windows x64 Steam staging branch of Dirt Town. Download either mod on its own or install both in any order. Each ZIP includes its own installer and the shared `version.dll` loader. No separate mod loader download is required.

| Mod | What it adds | Default key | Steam staging builds |
| --- | --- | --- | --- |
| [DirtyTools](DirtyTools/README.md) | Flight, teleport, terrain brushes, Creative placement and shop controls | **Ctrl+F6** | 27267753 and 27236198 |
| [DirtyLib](DirtyLib/README.md) | Shared settings, station listings, vehicle controls and terrain APIs for compatible mods | **F10** with the station closed | 27267753 |

## Install

1. Close Dirt Town. Under **Assets**, download **DirtyTools-27267753.zip** or **DirtyLib-v1-27267753.zip** from [DirtyMods Releases](https://github.com/Darkwiiyou/DirtyMods/releases/latest).
2. Right-click the ZIP, choose **Extract All**, open the extracted folder and double-click **Install.cmd**. The installer finds your Steam library and checks the game build. If you want both mods, extract each ZIP into its own folder and run both installers.
3. Start Dirt Town through Steam and use the key shown above.

If the installer asks for the game folder, right-click Dirt Town in Steam and select **Manage → Browse local files**. Open PowerShell in the extracted mod folder and supply the path Steam opened.

```powershell
.\Install.cmd -GameDirectory "D:\SteamLibrary\steamapps\common\Dirt Town"
```

Both packages use the same `version.dll` beside `dirttown.exe`. If a different loader already occupies that path, the installer stops before copying. Check which existing mods depend on that loader before replacing it.

## Credits

The original Dirt Town Trainer is by keemm4 on Nexus Mods. DirtyTools is based on veilednet’s MIT-licensed v1.2 source. The packages retain the upstream license notices. [Original mod on Nexus Mods](https://www.nexusmods.com/dirttown/mods/66) · [Trainer source used by DirtyTools](https://github.com/veilednet/DirtTownTrainer/tree/fca9fc9a8c37ce532bc04375323e5350a522795b)
