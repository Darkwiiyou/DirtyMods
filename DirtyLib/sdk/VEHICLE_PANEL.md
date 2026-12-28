# Custom rows in the vehicle panel

On public 27535554 and staging5 27700264, a code mod can add text under the stock rows for the seated vehicle in a local solo site. Include [dirtyvehiclepanel.h](dirtyvehiclepanel.h). Resolve `DirtyLib_GetVehiclePanelAPI(1)` and check the version and size before use.

Call on the game message thread each tick with a current seated vehicle handle and a unique owner name. For example, given a valid API table and handle, publish the drive range with this call.

~~~cpp
DirtyVehiclePanelRow row{"RANGE", "Low", 1};
int result = panel->publish("MyFleet", vehicle, &row, 1, 0);
~~~

DirtyLib copies the text and replaces only that owner's rows. Use single-line UTF-8, up to 47 bytes for the label and 127 for the value. Use 0 or 1 for the active flag. All owners share eight rows. Passing zero rows clears your page. Unrefreshed rows expire after one tick of grace.

A return of 1 means accepted, 0 means unavailable, -1 means invalid input and -2 means insufficient space. Always pass zero for the reserved argument. Mods built against the experimental staging3 header must rebuild with the current [capability IDs](CAPABILITIES.md).
