# DirtyLib for Dirt Town

This source targets **[public 27535554](compatibility-27535554.json)** and **[staging5 27700264](compatibility-27700264.json)** only. Each game build needs its matching DirtyLib DLL. Older versions remain in [GitHub Releases](https://github.com/Darkwiiyou/DirtyMods/releases).

## Install

Close Dirt Town. Extract the matching ZIP and run `Install.cmd`. Repeat after switching Steam branches. Use Keemm4 4.1.8, 4.1.7 or the bundled loader on staging5. Public also accepts recognized 4.1.1 through 4.1.6 loaders. Back up saves and keep the revisions and saved-revisions folders for sites that use imported vehicles.

## Develop a mod

Start with the [SDK guide](DEVELOPING.md) and [capability checks](sdk/CAPABILITIES.md). DirtyLib works independently of DirtyTools. Goodgui's vehicle services are opt-in and require a local solo site.

- [Vehicle panel](sdk/VEHICLE_PANEL.md) adds custom rows under the stock display.
- [Road wheels](sdk/ROAD.md) support pivot steering, walking beams and a fifth driven axle.
- [Tipper cradles](sdk/TIPPER.md) secure a stock bin, recover it with the carrier and operate its tailgate.
- [Vehicles](sdk/VEHICLES.md), [controller input and rumble](sdk/CONTROLLERS.md), [terrain](sdk/TERRAIN.md) and [materials](sdk/MATERIALS.md) cover the other shared services.

## Build and test

Install the Visual Studio x64 C++ tools. Run `Build.cmd` for staging5 or set `DIRTYLIB_STAGING_BUILD=27535554` first for public. Use `Build.cmd --check-core "<game folder>"` for read-only checks of the selected executable and pack. See [verification](VERIFICATION.md) for coverage and outstanding gameplay tests.

From the repository root, run `python DirtyLib/package_release.py --station-27700264 --game "<staging5 game folder>"` or `python DirtyLib/package_release.py --station-27535554 --game "<public game folder>" --output-dir DirtyLib/build/public`. Supply the reviewed loader with `--loader` if needed.
