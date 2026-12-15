# Physics diagnostics on 27397682 and 27267753

Resolve `DirtyLib_GetDiagnosticsAPI(1)` with [dirtydiagnostics.h](dirtydiagnostics.h).
Check the table version and size. Set each output's `size` to its size in bytes.
Both calls return 1 for a reading, 0 when unavailable and -1 for a missing or
short output buffer or an invalid timing phase. Failed wheel reads leave the
output unchanged.

## Wheel motion

Check [DIRTY_SERVICE_WHEEL_DIAGNOSTICS](CAPABILITIES.md) on the solo game
thread. Use a current format 2 vehicle handle and a zero-based wheel index.
On 27397682, sample in a [native tick callback](RUNTIME.md) for readings after
the springs pass. Reacquire the handle and reset each wheel's history after
a site change, reload or rewind. Stock machines and tools can lack wheel data.

`wheelMotion` reads the same wheel and body as the vehicle and hub queries.
On 27397682, DirtyLib checks the wheel layout separately at startup. The six
wheel arrays must agree in length. Exactly one body must match the contact's
physics ID. The reader rejects invalid poses and negative or nonfinite loads
or suspension settings. It leaves vehicle state and controls alone.

| Field | Meaning |
| --- | --- |
| `tick`, `body`, `bodyId` | Site tick, vehicle-local body index for `pose`, and native body ID for the current lifetime |
| `hub`, `forward` | World position in metres and the supporting body's forward direction |
| `hubHeight` | Height in metres from the body origin along its up axis. Suspension travel needs a separate rest height. |
| `rollRadians` | Wheel angle relative to the body, wrapped between minus pi and pi |
| `touching`, `normalLoad` | Contact flag and last wheel load in newtons. An airborne wheel can return a valid reading. |
| `springNPerM`, `damperNsPerM` | Spring stiffness in N/m and damping in N s/m |

The optional [rolling estimator](../src/wheel_sample.h) compares forward hub
travel with the change in roll times the authored radius. Use one estimator
per wheel. It skips first, repeated, missed, airborne and changed-body samples.
Turning, tyre flex and sampling phase can bias the estimate. Start with steady
straight travel. The table supplies no direct slip, engine torque or RPM data.

## CPU timing

`timing` works across threads. Each phase reports lifetime calls, total and
maximum microseconds, and p50 and p95 over the latest 256 calls. A zero count
means DirtyLib has seen no calls for that phase. On 27397682 the machine step
counter starts when a client attaches the cab input provider. Reading a wheel
does not attach it. Payload and material transfer phases stay idle while those
services remain unavailable.

Machine step includes payload time. Material snapshot includes the GPU wait.
Material consume includes the client's prepare callback. These durations overlap.
They measure CPU wall time.

## Paver capture on 27267753

The paver adds controller and durable journal-transaction scopes. Its menu can
capture one instance for at most 3,600 simulation ticks, using a bounded memory
buffer. It writes `DA612C-physics.csv` and `DA612C-timing.csv` only on Stop and Save.
Site leave, epoch change, missing instance or unavailable wheel data stops capture;
the captured rows remain available to save. Starting again replaces the buffer.
Timing deltas cover all calls in the module during capture, not just this vehicle;
recent percentiles and lifetime maximum can include calls from before capture.

Run `Build.cmd` for policy/API regressions and the paver's native drive fixture
for actual wheel-span and rotation evidence. Loaded-site capture is still a
separate test. See [the paver investigation](../../DirtyAsphalt/PHYSICS.md).
