# DirtyLib v1 for Dirt Town

Extract DirtyLib-v1-27267753.zip and run Install.cmd with Dirt Town closed. Then install the DirtyLib editions of MJ DT10 and Native Asphalt as desired. DirtyLib installs the shared version.dll loader, mods/DirtyLib/DirtyLib.dll and a compatibility manifest for client installers. The loader can also run DirtyTools.

**In game**, close the Forward Station, press **F10**, and choose a mod action. Each vehicle has a free-price checkbox. Reopen the station to see its new price. To set a particular price, edit the INI below and choose **Apply station price** with the checkbox cleared. The DirtyTools free catalogue takes precedence. Normal shop purchases still use the game's ownership and delivery rules.

Settings live beside the DLL in mods/DirtyLib/DirtyLib.ini. Checkbox selections persist. Prices are whole currency units. Choose **Mod menu key** in the popup to rebind it immediately. For another key, edit MenuVK using its Windows virtual-key number before launch.

```ini
[DirtyLib]
MenuVK=121
[MJDT10]
StationPrice=980000
[NativeAsphalt]
StationPrice=150000
```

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

The 27267753 adapter verifies the full executable SHA-256 and native entry signatures before touching station or vehicle state. Unknown executables retain the settings and mod menu when the Dirt Town SDL window is recognized. The native adapter stays disabled. Grade and generic vehicle axis input share one control slot. If another mod already owns it, DirtyLib logs the unavailable capability. Menu entries use DirtyLib's own popup. Native settings-page insertion, replacement of loaded meshes or physics bodies, and reloading client DLLs require additional game support. Install new vehicle packages before launch.
