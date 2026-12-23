# Controller input and rumble

Use the optional `controller-v1` extension to read up to four Windows XInput pads and drive their two vibration motors. The extension leaves driving and bindings to the game. It sends no vibration until a mod requests it.

## Quick start

Include [controller_client.hpp](controller_client.hpp) in a Win64 C++17 client. Resolve the API on a startup worker, outside DllMain. Cache it and keep previous button state per pad. A C client can resolve `DirtyLib_GetControllerAPI(1)` with [dirtycontroller.h](dirtycontroller.h) and check the table size and version. Older DirtyLib DLLs can lack this export.

```cpp
#include "controller_client.hpp"

void onFrame(const DirtyControllerApi* pad) {
    static uint32_t previous = 0;
    static bool connected = false;
    DirtyControllerState s{sizeof(s)};
    if (!pad || pad->read(0, &s) != 1) {
        connected = false;
        return;
    }
    if (connected && (s.buttons & ~previous & DIRTY_PAD_A))
        pad->rumble("MyMod", 0, 0.30f, 0.12f, 90);
    previous = s.buttons;
    connected = true;
}
// Get the table once with auto pad = dirtyController().
```

- `DIRTY_SERVICE_CONTROLLER` in the capability table reports XInput backend availability. Check `read` on the desired slot for a connected device while the game has focus. Slots 0–3 are independent of seats, vehicles and Steam player IDs. Avoid polling empty slots every frame. Retry discovery periodically.
- `read(slot, &state)` returns 1 on success, 0 with a neutral state if unavailable and -1 for an invalid slot, pointer or size. Use equality with 1. Button flags are levels. The packet number is the device packet counter, not a simulation tick.
- Sticks use a circular dead zone of 7849 on the left and 8689 on the right. Remaining travel scales to unit magnitude. Right and up are positive. Triggers through 30 read as zero, then scale to 1 at 255. Raw signed stick and unsigned trigger fields allow custom filtering.
- `rumble(owner, slot, low, high, ms)` replaces that owner's current pulse on a slot. Both strengths must be finite in [0, 1]. Low drives the left motor and high drives the right. Duration is 1–1000 ms of real time. Use short pulses and refresh sustained effects. Timing depends on Windows scheduling.
- `stop(owner, slot)` releases only that owner's contribution. Both strengths zero also stop a valid request. Use an ASCII owner ID of 1–80 letters, digits, dots, dashes or underscores. Up to 16 owners per slot share each motor by maximum strength. Output calls return 1 on success, 0 if unavailable, -1 for invalid arguments and -2 when the owner table is full.
- Output expires independently of game ticks. Loss of focus, detected disconnect and game quit clear pending effects. Explicitly stop on seat exit, site changes and disabling a mod. A different app or the game's own vibration can overwrite hardware output. DirtyLib only combines requests made through this API.

## Try the example

Run `Build.cmd` from DirtyLib to compile [controller_example.cpp](controller_example.cpp). With the game closed, install the matching DirtyLib package using its `Install.cmd`. Copy `build/ControllerExample.dll` into a new `mods/ControllerExample` folder in Dirt Town. The example is optional. Remove that folder with the game closed to uninstall it.

1. Connect an XInput pad in slot 0. Launch the game and use DirtyTools → Game → Keys → **Test controller rumble** to request one 180 ms pulse. DirtyTools supplies the action menu. Wheel feedback works independently of it.
2. Drive a supported wheeled hauler in a solo site. The example responds to a sharp increase in wheel 0 load with a 70 ms pulse. Try a bump, smooth ground and a stop. The threshold is an example for a heavy vehicle. Some machines do not expose wheel readings.
3. Change seats, pause, switch away from the window and reconnect the pad. Check that an old pulse never sticks or restarts. Resume driving to generate a fresh effect.

The example uses [simulation events](RUNTIME.md) and [wheel contact](dirtyvehicles.h). It resets its baseline on seat changes and ignores discontinuous ticks. It does not measure steering torque, simulate wheel resistance or drive adaptive triggers. Hardware must expose an XInput pad to Windows. See [Microsoft's XInput guide](https://learn.microsoft.com/en-us/windows/win32/xinput/getting-started-with-xinput).
