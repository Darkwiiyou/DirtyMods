# Format 2 steering and road wheels

On public 27535554 and staging5 27700264, use [dirtyroad.h](dirtyroad.h) to steer individual contacts from pivot bodies or add a fifth driven axle on a solo site. The vehicle supplies the model, collision shapes, controls and drive tuning. Use the separate [Tipper API](TIPPER.md) for cradles and tailgates.

## Register before delivery or load

Run on a startup worker after build selection, outside DllMain. Query [capabilities](CAPABILITIES.md) for DIRTY_SERVICE_ROAD_WHEELS. The service accepts registration in REGISTER or READY. Check each return value. The provider installs on first registration. Restart to change a registration or to apply a new wheel layout to existing machines.

~~~cpp
#include <windows.h>
#include "dirtyroad.h"

bool registerTruck(const DirtyRoadSpec& wheels) {
    HMODULE mod = GetModuleHandleW(L"DirtyLib.dll");
    if (!mod) return false;
    auto get = reinterpret_cast<DirtyGetRoadApi>(GetProcAddress(mod, "DirtyLib_GetRoadAPI"));
    auto api = get ? get(1) : nullptr;
    if (!api || api->version != 1 || api->size < sizeof(*api)) return false;
    return api->registerWheels("MyFleet", &wheels) == 1;
}
~~~

Zero-initialize the spec and set size to sizeof the spec. DirtyLib copies up to 64 specs and accepts one owner per vehicle class.

| Result | Meaning |
| --- | --- |
| 1 | Registered or identical repeat |
| 0 | Unsupported build, service unavailable or registry full |
| -1 | Invalid owner or spec |
| -2 | Conflicting owner, changed spec or provider installation failed |

Set target.vehicleClass to the imported item ID, modId to the profile mod ID, rootName to the first body name and bodyCount to the full count. Body references use zero-based indices and exact names from the imported definition. Use unique names. The library also checks the live geometry before applying changes. A mismatched definition keeps the game defaults. Registration success alone cannot confirm a match.

## Road wheels

Start with a four-axle Format 2 road drive and eight frame-mounted contacts. Use registerWheels for this road path. The older registerGear uses a different wheel assembly path.

- List axleZ in the same order as the four imported axle pairs. All pairs share halfTrack. Use metres. The first contact of each pair has negative X and the second positive X.
- Use the axle positions at rest. When a walking beam pitches, DirtyLib checks the two mounts on each side together. Their distance and their midpoint along the frame must stay fixed. The extra axle must stay at its registered position.
- Set pivots in contact order. Each steering wheel needs its own body. Leave a pivot zeroed for a fixed wheel. Set steeringDegrees to the maximum angle below 90 degrees. The mod moves the pivots. DirtyLib measures their yaw relative to the frame and clamps it to that limit.
- Use axleCount 4 for eight contacts. For ten, set axleCount 5 and put the extra axle position in axleZ[4]. It copies the last pair, stays straight and can sit between other axles. The game drives and brakes the pair and runs its automatic gearbox.
- For five axles, supply ten road wheel bindings in the rig and their ten expected mesh node indices in nodes. The last two bindings can use wheel indices 0 and 1 for the eight-wheel importer. DirtyLib validates the full list before assigning indices 8 and 9. Keep all four original pairs in order.

The drive reads a five-axle copy during the tick. The imported definition still has four axles. Use the vehicle and wheel diagnostics to check all ten contacts after delivery.
