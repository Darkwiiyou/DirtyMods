# Vehicle panel and drum packing

These two optional services target solo sites on Steam staging3 builds 27489676 and 27427751. Both use the local game thread. They leave the vehicle's chassis, controls, suspension, wheels and tools alone. Each service checks its own game routines when a mod first uses it. Query the [capability table](CAPABILITIES.md) for `DIRTY_SERVICE_VEHICLE_PANEL` and `DIRTY_SERVICE_PACKING`. Try the first request on `REGISTER`. Stop on `CONFLICT` or `UNSUPPORTED`.

## Vehicle information panel

Resolve `DirtyLib_GetVehiclePanelAPI(1)` with [dirtyvehiclepanel.h](dirtyvehiclepanel.h). Call `publish` on each simulation tick for the seated vehicle. Each owner replaces its own rows. DirtyLib copies the text and supplies it to the game's row helper for both measurement and drawing. The panel supports eight custom rows in total. Each needs a nonempty single line of UTF-8 text for both fields. Set `active` to 1 for emphasis.

```cpp
DirtyVehiclePanelRow range{"RANGE", "Low", 1};
panel->publish("MyMod", seat, &range, 1, 0);
```

Set the last argument to 1 to include the latest Vibration and Ground readings. DirtyLib shows one pair even if two owners ask. With no completed reading it omits the pair. Pass `nullptr, 0, 0` to clear your rows. Stock rows remain in place.

## Format 2 roller

Resolve `DirtyLib_GetPackingAPI(1)` with [dirtypacking.h](dirtypacking.h). Use the vehicle handle from a focused `DIRTY_RUNTIME_TICK` callback and check the vehicle class first. Request the two tables independently. Check for missing exports, version 1 and a large enough table before use. Each call returns 1 on success or 0 when unavailable. Negative codes indicate invalid input or a conflict as listed in each header.

This example uses the DGE-240X v6 roller. The vehicle mod must replace its old six-tick terrain edits when it opts in. Running both would pack the same cells twice. The mod can keep its shaker controls, audio and the rest of its chassis code.

```cpp
// The caller has matched the seat to dge_240x.
void rollerTick(DirtyVehicle seat, const DirtyMachineryApi* machinery,
                const DirtyPackingApi* packing, const DirtyVehiclePanelApi* panel,
                bool smoothAsphalt) {
    int32_t vibrating = 0;
    if (!machinery || !packing || machinery->cabToggle(seat, "vibrate", &vibrating) != 1)
        return;
    DirtyPackingCommand drum{sizeof(drum), 2, "roller", 4,
        {{1.2f, .74f, .12f}, {1.2f, .70f, .12f},
         {1.2f, .57f, .10f}, {1.2f, .37f, .08f}},
        .74f, .2f, .3f, vibrating, int32_t(smoothAsphalt)};
    if (packing->submit("DGE240X", seat, &drum) != 1) return;
    if (panel) panel->publish("DGE240X", seat, nullptr, 0, 1);
}
```

Use a ground-bearing hull with its body origin on the drum axis and local X across the drum. List the distinct half sizes of the working boxes in metres. The four sizes above cover seven drum boxes. Give skids and supports different sizes. DirtyLib cannot tell identical boxes on the same body apart. It checks the registered definition, body name, full live physics ID and the game's shape contact lists. It ignores ambiguous cells, duplicate contacts, and cells without positive load. It limits one pass to 128 distinct drum cells.

Submit once per tick, including when vibration is off. One owner controls the seated drum. Use `clear(owner, seat)` to release it. Commands, readings and panel rows expire after the following tick so the game can run the body pass on either side of the callback. DirtyLib rejects stale handles and drops the command when the seat, focus or live body check fails in the body pass.

## What changes the ground

The game runs its usual pressure calculation once per body cell. On eligible vibrating contacts DirtyLib supplies `packSeconds` to that same call. The game chooses the packing gain, moisture response, depth change and caps. Hard surfaces keep the game's hard-surface rules.

DirtyLib levels adjacent exposed cells of the same material when vibration is on and `levelSeconds` is positive. This is DirtyLib's leveling algorithm. It follows the drum tilt, limits changes to 10 mm per cell per pass, preserves lower layers and packing, and moves equal volumes between cells. It skips blocked regions, stacked terrain and hard surfaces. Set `smoothAsphalt = 1` to include exposed asphalt only among hard surfaces. The Ground row still says **hard surface**. Zero `levelSeconds` disables all leveling. The example uses the stock compactor's 0.2 s packing and 0.3 s leveling settings.

Call `status(seat, &reading)` with `DirtyPackingStatus reading{sizeof(reading)}` for the last completed pass. The first call may have no reading. DirtyLib uses the most common exposed material and averages packing and wetness across the loaded drum cells. It applies the game's thresholds to that contact set. The stock roller samples two wheel stations. The readings can differ. The states cover no ground, hard surface, packing, needs vibration, too wet and done. A percent of -1 hides the number. `leveling` reports zero for no edit or a [terrain result](dirtyterrain.h). `movedM3` reports the volume transferred by the last successful edit in that pass. A failed rollback blocks further edits until site reload.
