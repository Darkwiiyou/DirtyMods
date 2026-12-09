# DirtyTools staging compatibility

Compared Steam builds 27184849 and 27212622 on disk. The installed target executable has SHA-256 `8C925A20D58B20DCBC3F771C275141BB1BD112B61261DFA49F98CB25D0F28D42`.

The comparison used the executable's x64 unwind directory to delimit each previously identified function. Two complete instruction ranges appeared byte-for-byte exactly once at a function boundary in the new image.

| Game operation | Previous RVA | Current RVA |
| --- | --- | --- |
| Read terrain column | 0x750230 | 0x7B8E30 |
| Insert shop tree entry | 0x1B36440 | 0x1B09040 |

Seven operations each had one candidate with the same length and first 16 bytes, but different bytes later in the function. These were spawn, truck departure, ship list, snow application, terrain column write, season change, and grain discharge. These candidates require independent identification.

Six operations had no match by either criterion. These were relocation, ground height, spawn eligibility, catalogue, item kind lookup, and tree removal. A changed function length or prefix can result from compiler or linker changes alone.

The two exact matches identify code locations only. The comparison does not establish the surrounding session, player, vehicle, material ledger, or terrain layouts and does not qualify a build for installation.

## Follow-up instruction comparison

Compared disassemblies of the complete unwind ranges. External branch targets and RIP-relative symbol displacements were normalized, so equal normalized instructions do not prove equal callees or globals.

| Original operation | Instructions, old / current | Result |
| --- | --- | --- |
| Ship list | 257 / 257 | All normalized instructions match |
| Terrain write | 309 / 309 | All normalized instructions match |
| Spawn | 170 / 170 | Six instructions access different field offsets |
| Snow application | 47 / 47 | Six instructions access different field offsets |
| Season change | 308 / 308 | One instruction accesses a different field offset |
| Grain discharge | 76 / 76 | Seven instructions access different field offsets |
| Truck departure | 1968 / 1968 | 54 normalized instructions differ, including local branch displacements |

Ground height (95 instructions), catalogue (116), and tree removal (57) each had a candidate with the complete instruction sequence preserved after also normalizing field displacements. Relocation grew from 935 to 1011 instructions in the leading candidate. Its identity and calling contract remain provisional. The spawn eligibility candidate retains the distinctive forward-station name comparison, but its item check changed. The previous caller extracted an integer index, tested for minus one, then read flags. The current caller tests a byte-sized Boolean result. Binding that callee as the previous shop index lookup would give incorrect results.

The terrain reader takes a ground object. Matching its body does not establish the location of the ground object inside a live session. The simulation fields examined moved by different amounts, even within one feature. No live write, save/reload, or in-game acceptance test has passed on this build.

## Station board membership

DirtyTools' shop uses the old index only to test whether a name exists. The current spawn predicate searches the board rows by name and then tests flag bits on the matched row. A recognized name can fail that second test. Substituting the predicate for membership would hide valid offers.

In the installed 27212622 executable, the registry initializer copies 35 initial records, each 32 bytes, and subsequently processes additional records. The initial records name 16 of the 17 DirtyTools offers. Tractor is the one omitted from the initial set. Its absence there does not establish its absence from the initialized list. A faithful shop implementation must query membership across the initialized list, including entries supplied by compatible mods.

Parsed TOML values from the installed 27212622 archive match the previous extracted staging baseline for `shop.toml`, `ship.toml`, `materials/materials.toml`, and `grains.toml`. This checks the resource data independently of the native runtime.

## Valley capture and offline replay

The Windows full-memory dump taken at 16:14:07 Central on December 7 came from the same process as the 16:12:48 F8 capture. The executable image size, PE timestamp and embedded build ID identify staging 27212622. Comparing the captures established the following results.

| Component | Observation |
| --- | --- |
| Station | 35 initialized rows and capacity for 35. The production membership reader recognized 16 of DirtyTools' 17 offers in a replay of these rows. Tractor was absent in this session. |
| Machines | 27 occupied entries in 29 slots. The slot and name of every occupied entry agreed with the F8 machine list, including the walker at slot 20. |
| Materials | 16 named runtime entries in Valley. Clay and moraine were absent from this site's list. |
| Ground | 2720 by 3712 base columns at 0.25 m spacing. Computed surface heights at the four F8 ground probes agreed to within 0.0003 m. The sparse CPU cell override table was empty in this snapshot. |

The brush replay used a copy of a 32-by-32 base block from Valley. The test deposited 0.18 metric tonnes with the fixture's gravel definition, previewed all 208 affected columns, and applied restore. All 1024 columns matched the captured bytes and the material ledger returned to its initial value. The game did not execute a terrain write during this replay. Flight, teleport, vehicle controls, grain emission, live terrain edits and save/reload still require gameplay validation.

### Material rain

The emission code in the installed executable increments the selected material's ledger only after the grain pool accepts an emission. The increment is 0.0012500000884756446 cubic metres, the same value used by the existing brush. Valley's captured emission ledger contained 16 zero balances.

The mixed-rain regression uses the captured material ordering and ledger length with a fixture that accepts emitted grains. A 25% rusty ore 2 and 75% sand mix resolved to site IDs 15 and 0, stayed under the 0.1 tonne limit, and tracked the requested proportions to within half a grain. A second run with the ledger shortened to one material rejected the unavailable secondary material. This exercises selection, rate accounting, and material IDs. It does not exercise the game's grain pool or falling-grain physics.

### Valley to Flower Hill

The 16:42:42 and 16:43:06 Central F8 marks came from a new run (PID 8744) of the same staging revision. The earlier Windows memory dump belongs to PID 17212. Use the two new marks as observations across a site change.

| Site and tick | Machine slots occupied | Local avatar | Active material |
| --- | ---: | --- | --- |
| Valley, 374595 | 27 | On foot, walker 20 | Zero grains |
| Flower Hill, 379104 | 14 | On foot, walker 6 | One moving dirt grain outside a container, speed 5.64 in grains.csv |

The Flower Hill overlay includes clay and moraine. Dirt occupies index 12, compared with 10 in Valley. The two Valley-specific ore variants are absent. The brush regression models a site change while a stroke is held, checks that the pending action is cleared, tries the old ore selection, and checks that a fresh dirt action uses the new site's ID. The Flower Hill mark documents native grain motion. DirtyTools' emission and in-game terrain writes remain untested on this build.

### Production scene accessors

The partial 27212622 profile now carries the captured map rectangle, cell scale, ground and machine roster fields. The production map and roster readers pass an offline replay that selects the profile using the installed executable, rebases the Valley fixture into test storage, and checks all 29 roster slots, including its two empty slots. Valley's world bounds in metres are X [-224, 456) and Z [-648, 280). Replacing the grid in the same fixture with Flower Hill's reported dimensions gives X [0, 128) and Z [-96, 168). Run `tests\scene_test.bat "path to dirttown.exe"` to repeat.

The current-build profile still has no live session acquisition or relocation binding. In the full runtime, a site change now invalidates the map height cache and cancels flight before a cached machine can be landed in another site. Teleportation to ground requires a successful height query. These paths still need a live target-build test.

The read-only terrain column routine is bound in the partial profile. The complete 315-byte function in both staging executables has SHA-256 `013d87bdaac3f94b53594f9cc39bbea86dfabad5bc492a2ef0e9657b06709303`. The scene test resolves its entry on a non-executable mapping of the installed game and checks that the terrain-write and relocation entries remain unavailable.

### Observed seat transition and base terrain

Valley marks 52178 and 52339 are from the same game process and site version on staging 27212622. World and network records both identify player 1 in a two-player session with hosting disabled. At the first mark, walker 21 (`walker_2`) is active. At the second mark the same walker is stowed and dozer 41 (`dozer_3`) is seated, drivable and owned by player 1. The exported avatar field `riding` is -1 in both. The seated avatar position matches the stored walker position and differs from the dozer position. These exports provide expected results for independent player/control/pose reads. The available Windows snapshot belongs to an earlier run.

In that earlier snapshot, the baseline machine-name record layout agrees with all 27 occupied slots, including holes in the 29-slot roster. The ground-probe log for tick 334590 reports four direct block-centre elevations. Replaying the base columns in those four unedited blocks agrees within 0.0003 m. The comparison covers ordinary ground and leaves edited layers, overhangs and restore behavior open.
