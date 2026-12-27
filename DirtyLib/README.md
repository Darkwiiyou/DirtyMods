# DirtyLib v1 for Dirt Town

[Controller input and rumble](sdk/CONTROLLERS.md) exposes four XInput slots, raw and normalized controls and timed two-motor pulses. The optional example turns wheel-load changes into feedback. Existing clients keep their current ABI.

**[Staging5 27700264 test build](compatibility-27700264.json)**

Staging5 27700264 supports the official Keemm4 4.1.7 loader and the bundled loader. Close Dirt Town and run Install.cmd. If you use Keemm4 4.1.1 through 4.1.6, update to 4.1.7 first or use the combined Install.cmd -UseBundledLoader to back up version.dll and switch. Keemm4 features are unavailable while switched. After returning to public 27535554, use the same combined installer with -RestoreKeemm4.

Use a disposable site. See [verification](VERIFICATION.md) for outstanding play tests.

**[Staging5 27678834 prerelease](compatibility-27678834.json)**

I haven't tested this update in-game yet. Use a new solo site and back up your saves.

On staging5 build 27678834, this installer keeps Keemm4 4.1.5 through 4.1.7 in place. Close Dirt Town and run Install.cmd normally. If you have Keemm4 4.1.1 through 4.1.4, install the 4.1.6 player ZIP from https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.6 first. Extract it into the game folder beside dirttown.exe.

With no existing loader, Install.cmd supplies the bundled loader. To switch from an older Keemm4 on staging5, the combined Install.cmd -UseBundledLoader backs up version.dll and disables Keemm4 features. Keep the backup. After switching back to public 27535554 in Steam, the combined Install.cmd -RestoreKeemm4 restores the backup if the bundled loader is still active.

**Staging4 27634278 preview.** Use the [matching profile](compatibility-27634278.json) and a disposable solo site. Close the game before running Install.cmd. Use the combined bundle to switch between preview and public. The separate DirtyLib DLLs each require their own game build.

The installer keeps the official Keemm4 4.1.3 through 4.1.7 loaders on public and staging4. Upgrade older Keemm4 versions before installing on 27634278. Public still accepts the tested 4.1.1 and 4.1.2 builds. Without a loader the installer supplies the bundled version.dll.

**Public 27535554.** Close Dirt Town, extract DirtyLib-v1-27535554-416.zip and run Install.cmd. The [manifest](compatibility-27535554.json) and [capability table](sdk/CAPABILITIES.md) cover the station, vehicle families, simulation, terrain, materials and live imports. The DLL verifies both game files and checks each native layout before use. Keep the revisions and saved-revisions folders with any save that uses live imports. Delivery, driving and reload passed on a disposable Valley site. Back up your saves before updating. See [verification](VERIFICATION.md) for test coverage. The older packages below require their original game builds.

**Staging3 27427751, test build.** DirtyLib checks the game and data pack against [the build manifest](compatibility-27427751.json). It supports station offers, native vehicle families, running gear, live imports and solo simulation. See [service limits](sdk/CAPABILITIES.md) and [test results](VERIFICATION.md) before using this build.

Close Dirt Town, extract all of `DirtyLib-v1-27427751.zip` and run `Install.cmd`. The installer checks the game, data pack and loader before it writes files. It backs up each file it replaces and keeps your settings and vehicle revisions. Use a separate test site. Use the matching DirtyTools 27427751 package if you want both mods.

For new vehicles on 27427751, 27397682 or 27314317, start with the [Native Simulation SDK](sdk/SIMULATION.md). Choose a whole native family or a custom format-2 profile, validate the layout and publish an additional machine. For custom chassis collision, see [per-body `hull = true` and ground support](sdk/SIMULATION_PROFILES.md#chassis-collision-and-soil-contact). Existing station clients can keep their current registration.

**Staging2 27345207 candidate.** Close the game, extract DirtyLib-v1-27345207.zip and run Install.cmd. The prior 27314317 station package remains installable for that executable. DirtyTools is optional. Install the XL Front Loader and LVSR while the game is closed so Dirt Town registers the cab controls. Fleet revision 2 keeps legacy shipment and spawn IDs while offering the latest startup vehicles for new purchases. [Live drops](sdk/DROPS.md) are experimental and miss startup binding registration. Running gear and large-loader bucket helpers are not remapped on 27345207 yet.

[Capability reporting](sdk/CAPABILITIES.md) covers live registration, the station, native vehicle families, observed lifecycle events, solo vehicle and body queries, selected cab axes, terrain edits, material properties and bounded discharge. Native physics phase callbacks, loose-grain intake, general pose rendering and grade remain unavailable on this staging.

The 27314317 edition also supports the [MJ DL50](../MJDL50/README.md) large loader and [MJ DA45S](../MJDA45S/README.md) tractor and trailers. Use the matching K1M Labs release so both haulers share one reader.

On 27314317, DirtyLib now keeps the mod item ID on new K1M vehicles, MJ DL50s, MJ DA45S trucks, Walce rollers and Native Asphalt paving trucks. Keep the vehicle mods installed when you reopen the site. If a vehicle already reverted to stock, spawn a replacement after updating DirtyLib. Check that the replacement survives a save and reload before removing the old vehicle.

**Steam staging 27290801.** Extract `DirtyLib-v1-27290801.zip` and run `Install.cmd` with the game closed. This edition supplies the resource loader and the station offer, price and shipment APIs. Its compatibility manifest also advertises native dozer, hauler and compactor families and eight-contact running gear. General simulation events, model poses and terrain editing are pending. The [verification record](VERIFICATION.md) describes the in-process station test and its limits.

### Full runtime for Steam staging 27267753

Extract DirtyLib-v1-27267753.zip and run Install.cmd with Dirt Town closed. Then install the DirtyLib editions of MJ DT10 and Native Asphalt as desired. DirtyLib installs the shared version.dll loader, mods/DirtyLib/DirtyLib.dll and a compatibility manifest for client installers. The loader can also run DirtyTools.

## Add a vehicle to the Forward Station

On 27397682, install the format 2 mod in your profile. Dirt Town handles ownership, delivery fees and attachments. DirtyLib only changes the catalogue when a client requests an offer or price. It ignores automatic INI prices on this build. Keep the same mod ID and item ID for saved vehicles.

### Automatic prices on older builds

Place the vehicle mod folder under `%APPDATA%\Dirt Town\<player ID>\mods` and relaunch the game. A Dirt Town format-2 package declares its `[[item]]` ID and definition file in `mod.toml`. DirtyLib uses the game's active profile, including the separate profile in local runs. Once the game imports the definition and lists its ID on the native board, DirtyLib adds a matching offer and shipment without a station client DLL. Keep the entire vehicle package together so the game can load its models, scripts and other dependencies.

Edit `mods\DirtyLib\DirtyLib.ini` beside the library with the game closed. Prices are whole currency units. An ID in `[StationPrices]` supplies its automatic offer price, with `DefaultStationPrice` as the fallback. The default is 100,000. An explicit client or existing shop offer takes precedence. An existing shipment must already contain the same single vehicle for automatic listing. The DirtyTools free shop profile takes precedence over DirtyLib's prices.

```ini
[DirtyLib]
DefaultStationPrice=100000
[StationPrices]
my_vehicle_id=175000
[MJDT10]
StationPrice=980000
[NativeAsphalt]
StationPrice=150000
```

Client-specific settings such as `StationPrice` and `FreeOffer` retain their existing meanings. Registered client actions can also be used through a compatible DirtyTools action list. DirtyLib's F10 popup has been removed.

## Installing, updating and removing the runtime

From a built project checkout, double-click `DirtyLib\Install.cmd`. It uses the verified files in `DirtyLib\build\package`. To prepare those files in a fresh checkout, run `Build.cmd` and then `python package_release.py` from the DirtyLib folder.

1. Close Dirt Town. Extract the entire DirtyLib-v1-27267753.zip to a temporary folder outside the game. Run Install.cmd there. For a custom Steam library, run the following in PowerShell from the extracted folder.

   ```powershell
   .\Install-DirtyLib.ps1 -GameDirectory 'D:\SteamLibrary\steamapps\common\Dirt Town'
   ```

2. Extract each desired matching client ZIP separately. Run MJDT10's Install.cmd or Native Asphalt's Install-NativeAsphalt.cmd. By default the clients install the vehicle into every numeric profile under %APPDATA%\Dirt Town. Both PowerShell installers accept -GameDirectory and -ProfileDirectory to target a specific game and profile. DirtyTools is optional and has its own Install.cmd.
3. To update, close the game and run the new DirtyLib installer first, followed by any changed clients. It verifies staged hashes, skips matching files, keeps uniquely named backups of replaced library files, and preserves matching Keemm4 loaders by SHA-256 (4.1.3 on either branch, 4.1.1 and 4.1.2 on public). With no version.dll it installs the bundled loader. An unknown loader stops installation. DirtyLib.ini is preserved. A newer executable requires a reviewed adapter and manifest.
4. To uninstall, close the game. Move each unwanted client folder (MJDT10 or NativeAsphalt) out of both <game>\mods and the targeted player profile's mods folder. Preserve any separately edited content. Once all clients requiring DirtyLib are removed, move <game>\mods\DirtyLib outside mods. This also takes its INI and log out of service. Keep the root version.dll if any other mod uses it. For a full loader removal, confirm it matches the version.dll hash in this release's release.json and that all its consumers have been removed, then move it outside the game. Keep original saves backed up when removing vehicles already bought or placed.
5. To roll back an upgrade, restore the previous matching library and client packages together with the game closed. DirtyLib's replaced files have adjacent .bak copies. MJDT10 keeps per-file backups and Native Asphalt reports its backup directories. Use a save made with compatible vehicles.

### Building from this private source repository

Build DirtyLib/Build.cmd using the Visual Studio x64 C++ toolchain. The DLL is written to DirtyLib/build/DirtyLib.dll. For an installable release, supply the matching loader at DirtyTools/version.dll (SHA-256 daa42c92a4122c9667e5117c0fef137f86ee0aa7651a2917e5440ff536992baa) and run `python DirtyLib/package_release.py` at the project root. The installer consumes the extracted release's payload and release.json. The source checkout alone has no installed runtime or game assets.

### Using the SDK

The [developer guide](DEVELOPING.md) lists every v1 signature, thread and lifetime requirements, the update procedure and native adapter limitations.


Include sdk/client.hpp from a 64-bit Windows mod and call dirtyLib() on a worker after DLL initialization. The helper finds the shared library relative to the game executable, including when the loader discovers your client first. C callers can resolve DirtyLib_GetAPI and use sdk/dirtylib.h directly. Request API version 1 and check the returned size. Registration functions return 1 on success and 0 on invalid arguments or conflicting ownership. Client DLLs remain loaded for the session. Do not unload a DLL with registered callbacks.

```cpp
void setWorkingRange(int checked) {
    dirtyLib()->axis("MyGrader","my_grader","range_limit",checked ? 0.5f : 1.0f);
}
void registerGrader() {
    auto api=dirtyLib();
    if(!api || !api->offer("MyGrader","my_grader","Six-wheel grader",175000,1)) return;
    if(api->menu("MyGrader","WorkingRange","Working range",1,setWorkingRange))
        setWorkingRange(api->setting("MyGrader","WorkingRange",1));
}
```

Supply my_grader through a game vehicle package. Declare range_limit as a control in that vehicle and read it in the vehicle's controller. DirtyLib scopes axis values by vehicle class and named control. A second owner cannot replace an existing binding. Mods can register actions, persistent checkboxes, settings or listings independently. Menu callbacks run on the game window thread and should return promptly. Call price() while the station is closed to queue a live change. offerState() reports absent, queued or applied. An offer waits for a matching native board ID. Delivery=1 also needs an empty slot or compatible existing single-vehicle shipment. Incompatible deliveries stay queued. See DirtyLib.log alongside the DLL for adapter and registration results.

### Compatibility and testing

The 27267753, 27290801 and 27314317 adapters verify the full executable SHA-256 and native entry signatures before touching station state. On unknown executables, the INI and action registration APIs remain available. Grade and generic vehicle axis input share one control slot on 27267753. If another mod already owns it, DirtyLib logs the unavailable capability. Install conventional profile mods and native DLLs before launch.

Build with Build.cmd (Visual Studio x64 C++ tools). From the project root, run `python DirtyLib/package_release.py --station-27700264 --game "<staging5 game folder>"` for staging5 or use `--station-27535554` with the public game folder for public. Packaging rebuilds from a clean source snapshot and checks DLL exports. The source build runs adapter and DT10 grade regressions. Run python tests/installed_clients.py "<game folder>" from DirtyLib in the project after packaging all three releases. It installs them twice in a fresh temporary folder and runs the two shipping companions in both loading orders, with DirtyTools absent. After a Steam update run the project UpdateAnalyzer handoff, review its board/shop/vehicle evidence, and port the native adapter in src before enabling a new fingerprint. Review each client contract in compatibility.json against the new build, including the paver’s stock configuration overrides. Keep only reviewed contracts in the new release. Existing clients can keep their binaries when the ABI and their game assets remain compatible. A changed vehicle definition, controller contract or asset format can still require a client update.

