# Format 2 road wheels and Tipper cradle

Steam staging3 builds 27489676 and 27427751 support two independent registrations for solo sites. Use [dirtyroad.h](dirtyroad.h) from a code mod. The vehicle supplies its own model, collision shapes, controls, hydraulic motion and drive tuning. DirtyLib supplies the wheel and attachment behavior. Both services start inactive.

## Register before delivery or load

Run on a startup worker after build selection, outside DllMain. Query [capabilities](CAPABILITIES.md) for DIRTY_SERVICE_ROAD_WHEELS and DIRTY_SERVICE_TIPPER_CRADLE. Each accepts registration in REGISTER or READY. Check each return value. Providers install on first registration. Restart to change a registration or to apply a new wheel layout to existing machines.

~~~cpp
#include <windows.h>
#include "dirtyroad.h"

bool registerTruck(const DirtyRoadSpec& wheels, const DirtyTipperSpec& cradle) {
    HMODULE mod = GetModuleHandleW(L"DirtyLib.dll");
    if (!mod) return false;
    auto get = reinterpret_cast<DirtyGetRoadApi>(GetProcAddress(mod, "DirtyLib_GetRoadAPI"));
    auto api = get ? get(1) : nullptr;
    if (!api || api->version != 1 || api->size < sizeof(*api)) return false;
    int road = api->registerWheels("MyFleet", &wheels);
    int bed = api->registerCradle("MyFleet", &cradle);
    return road == 1 && bed == 1;
}
~~~

Zero-initialize each spec and set size to sizeof the spec. Each service copies up to 64 specs and accepts one owner per vehicle class. Repeating the same request returns 1. A successful registration remains active if the other call fails.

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

## Tipper cradle

Set cradle, arm and jib to three distinct moving bodies. The arm and jib must point in the cradle's forward direction when folded. The open hook stays under driver control.

- seat gives the stock Tipper origin in the cradle's local frame in metres. tolerance gives the allowed error on each axis, greater than zero and at most 0.25 m.
- foldedDegrees sets the allowed error for each arm's forward axis from 0.05 to 5 degrees. Set it low enough for arm extension to release the joint before the hook pushes against the bar.
- alignmentDegrees sets the allowed error for each Tipper axis from 0.05 to 10 degrees.

An unowned stock Tipper must sit inside those limits before DirtyLib creates a fixed joint. The Tipper moves with the cradle during travel, tipping and truck recovery. Extending the arm past the limit or removing either machine releases it. The vehicle API reports the Tipper's parent and the truck's first attached child.

The joint belongs to the live session. Test pickup and set-down with the mod's hook geometry. Automatic tailgate control, material transfer, other container types, multiplayer and persistence across saves are outside this contract.
