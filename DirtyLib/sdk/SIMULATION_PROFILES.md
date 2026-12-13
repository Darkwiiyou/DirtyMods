# Inspect a format-2 machine before registration

Use [simulation_profile.py](simulation_profile.py) with Python 3.11 or later. It reads local TOML files and emits JSON on standard output. It runs without the game, DirtyLib.dll or third-party packages. Errors go to standard error with a nonzero exit code. No input is modified.

## Quick check

From the project root with the relevant profiles available, run any of these commands.

~~~powershell
python DirtyLib/sdk/simulation_profile.py MJDT10/build/package-27314317/vehicle/MJDT10
python DirtyLib/sdk/simulation_profile.py XLLoader/build/package-27314317/vehicle/XLLoader/mod.toml
python DirtyLib/sdk/simulation_profile.py --machine LVSR/build/road/lvsr_road_r2/vehicle/machine.toml
python DirtyLib/tests/simulation_profile.py -v
~~~

Pass a profile folder or its `mod.toml` to inspect all declared items. Each file must resolve within that folder. The `--machine` option accepts a single definition, including files named for their item. It omits the manifest identity. To use the tool from Python, put the SDK directory on the module search path and call `inspect_profile(path)` or `inspect_machine(decoded_toml)`. Both raise `ValueError` on a structural error.

## Chassis collision and soil contact

On Steam staging2 27314317, set **`hull = true`** in each `[[body]]` that should bear against terrain like a stock chassis. The game reads the option from the format-2 machine file named by `[[item]].file`. Omission and `hull = false` keep ordinary contact. DirtyLib checks the declaration offline. The game registers the body when it constructs the machine and applies its native terrain response in the site. No client DLL, extra solver or manual terrain edits are needed for this behavior.

For an existing vehicle, add only the `hull` line to the selected body in its source or generator. Keep the actual geometry, mass and part name. This example shows where the option belongs.

~~~toml
[[body]]
name = "frame"
part = "frame"
mass = 4000
center_of_mass = [0, 0, 0]
hull = true
shape = [{ at = [0, 0, 0], box = [1.0, 0.30, 3.0], ground = true, grains = false }]
~~~

- **Select physical owners.** The flag covers every shape on that body, including rotated boxes. It does not propagate across joints. For the LVSR, select `frame`, `front` and `rear` and leave the cradle, leg and jib alone. On an articulated loader, inspect both chassis halves separately. A body named `frame` may instead be a blade linkage. Avoid blanket rules based on the name, root, axle ownership or probe count.
- **Retain ground support.** Keep `ground` true on every shape, or omit it for the default true. Disabling it can remove support against a post. A hull cannot be a cutter or use `bears = true`. Keep blades, buckets, drums and other working tools on their designed contact paths. Shape-level `grains` and wheel or track soil settings have separate jobs. Preserve their calibration.
- **Check the delivery route.** A dedicated native family already chooses its own chassis. Editing its format-2 shop preview does not change the delivered family's physics. Use the [simulation SDK](SIMULATION.md) to identify the route. Hull selection needs no `DirtySimFeature` request.
- **Verify the shipped file and the drive.** Rebuild the profile and inspect the actual installer payload. Check `hull_bodies` against your intended owners. Relaunch after replacing a startup profile, or publish a new [drop revision](DROPS.md) for a live update. Test a new delivery over loose and packed ridges, a fixed obstacle and another machine. Exercise the working tool under load and reopen the save.

In isolated LVSR tests the selected bodies let the truck cross loose ridges while the chassis displaced soil. Vehicle collision and fixed-post support remained present. Concrete terrain stayed undeformed but the impact changed. The option acts on terrain across materials. A rigid obstacle embedded in terrain can still carry load at the same time.

## Read the result

The manifest result contains `format`, the profile `id` and an ordered `items` list. Each item has its own `id`, `file` and the following machine data.

| Field | Interpretation |
|---|---|
| `root`, `bodies` | Root name and bodies in declaration order. Each body has a zero-based index, mass in kg, shape count, Boolean `hull` and `cut` flags, shape indexes for ground and loose-grain participation, and probe candidates. |
| `hull_bodies` | Names of bodies with `hull = true`, in declaration order. An empty list means no explicit hulls. |
| `joints` | Named parent and child connections, including named articulation axes. |
| `axles`, `track_pairs` | Names and supporting body names and indexes. Track stations are per side. With no explicit track body, `inferred_owner` marks the root assumption. |
| `drives` | Axle groups, bogies and drive references to engines and track pairs. |
| `attachments`, `seats`, `controls` | Hitch and recovery points, seat owners and declared input names. |

An item can be the station preview for a native family. Confirm the delivered instance and backend with the [simulation API](dirtysimulation.h) before using any body index. A wheel owner inferred from a declaration may differ from an instance after an adapter changes its running gear.

## Ground samples

For a ground-enabled box centered at `[x, y, z]` with half extents `[w, h, d]`, the bottom center is `[x, y-h, z]`. The lower front and rear edge midpoints use `z+d` and `z-d`. All are in body-local metres. The inspector omits cutter bodies, disabled ground shapes, non-boxes, nonzero rotations and unrecognized shape modifiers. It does not approximate rotated corners or the swept contact area.

~~~python
from simulation_profile import inspect_profile, probe_batches

profile = inspect_profile("LVSR/build/road/lvsr_road_r2/vehicle")
item = next(row for row in profile["items"] if row["id"] == "lvsr_road_r2")
for batch in probe_batches(item):
    for probe in batch:
        print(probe["body"], probe["shape"], probe["point"], probe["at"])
~~~

For the calibrated R3 front carrier, body 1 and shape 0 give a front lower midpoint at `[0, 0.605, 2.895]`. The complete R3 inspection returns 66 probes in two batches. Each batch respects `DSIM_MAX_POINTS`. Copy `body` and `at` to each `DirtySimPoint` and keep `shape` and `point` for reporting. For one comparison, use the same inspected tick on all calls to `surface`. Discard a partial comparison if any call fails or the instance changes. A small clearance is a candidate for contact. An impulse or material transfer requires separate evidence.

## Validation scope

The tool checks named ownership links, duplicate declarations within a category, one reachable body graph, finite box data and contact rules on build 27314317. It rejects misplaced or non-Boolean `hull` keys. For an enabled hull it requires at least one shape, ground support on all shapes and no `cut` table or enabled `bears`. Ordinary shapes sharing a body must agree on ground participation. A wheel axle cannot belong to a cutting body. Cutter shapes may have different ground flags, as on the DT10 blade. Grain participation is tracked separately.

This is a static layout check. It does not run the importer, validate every script, expression, mesh or drive setting, decide which family to publish, or establish movement, contact or attachment compatibility. The tests include portable synthetic cases and three optional project profiles. Missing fleet fixtures are reported as skips.
