# Physics diagnostics on 27267753

Resolve `DirtyLib_GetDiagnosticsAPI(1)` using `dirtydiagnostics.h`. This optional
`physics-diagnostics-v1` table leaves every existing ABI unchanged. Check version,
table size and return values. Wheel queries require the solo simulation thread
and a current vehicle handle; timing queries are thread-safe. Returns are 1 for
a reading, 0 for unavailable and -1 for an invalid output size or timing phase.

`wheelMotion` returns the native contact flag/load, spring and damper settings,
wheel hub, owner body, and wheel rotation relative to that body. Hub height is
relative to the body origin; it is **not suspension compression** without a known
rest datum. The native reader uses the same build-specific spans as the verified
wheel factory. It does not change wheel, body or input state.

`src/wheel_sample.h` supplies an optional rolling estimate: project hub travel
onto the owner body's forward axis and compare it with unwrapped roll times
authored radius. It rejects first, repeated, skipped, airborne and changed-body
samples. This is a **kinematic slip estimate**, not native tire force/slip telemetry.
The DA-612C uses its authored 0.69 m radius. Turning, tire deformation and pose
sampling phase can bias it; compare straight steady motion first. Engine RPM,
engine torque and available tire traction are not exposed or guessed.

Timing records include lifetime call count, total and maximum microseconds, plus
p50/p95 over the last 256 calls. The five scopes are machine step, payload update,
material snapshot, GPU synchronization and material consume. Machine step includes
payload; snapshot includes GPU wait; consume includes the client's prepare
callback. Do not add overlapping scopes. These are CPU wall times, not GPU kernel
timestamps or frame rate. Locking/allocation inside the game calls remains visible.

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
