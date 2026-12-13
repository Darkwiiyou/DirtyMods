# DirtyLib v1 verification

## 27314317 Native Simulation SDK

The [SDK](sdk/SIMULATION.md) is an optional ABI-1 extension. The existing native post-springs service stays unavailable on this build. Build.cmd checks route selection, conflicts, price preservation, simultaneous owners, wrong builds, stale handles, wheel storage, body transforms, all-or-nothing terrain reads, independent controls and the compiled example. The Python profile tests cover both invalid configurations rejected by the game and optional LVSR, DT10 and XL Loader fixtures.

On 12 December 2026 the isolated scripted soil bench used the new publish API on revision 4b79ec0bbdee. Five courses produced eight drives. The two station orders used the same six-wheel profile inputs. The hooklift-family order lowered a 738 mm loose crest by 119.62 mm and a packed crest by 24.88 mm. The format-2 order left the four crest cells unchanged. The LVSR still stopped. All eight drives reproduced the earlier traces within the regression tolerances. Rebuild and run `python MachineryTestSite/soil/investigation/shared/sdk_regression.py` from the project root. The bench verifies the private reader, station application and the underlying hub reader in a temporary instrumented copy. Public handles, surface batches and controller lifecycle were checked in fixtures. A player-driven solo site, cargo, coexistence after save/reload and the exact small-ridge contact remain open.

## 27314317 live import candidate

For fleet revision 2, run `python DirtyLib/tests/fleet_installer.py "<game folder>"` for disabled drops, invalid content, competing owners, pack checks, repeat install and newer runtime handling. Run `python DirtyLib/tests/live_drop.py "<game folder>" --xl` to require a restart during live installation, then check the upgraded startup item with both old inbox and accepted files. The legacy ID needs a board row for spawn and a shipment, with only R2 offered. Scripted driving and physical controls require separate checks.

Use `python DirtyLib/tests/station_27314317.py "<game folder>" --six-clients` for a partial upgrade and coexistence test with DirtyTools, excluding DL50 and DA45S. Full release verification still requires the complete fleet candidate.

The isolated [two-revision run](tests/live_drop.py) started with no Yard IDs or resources. Each imported revision acquired exactly one native item, board row, offer and shipment. The first machine retained its definition after the second arrived. The native factory ordered A, B and A and restored both placement keys separately. A malformed package and a rival owner left no rows. The relaunch used the retained packages with the inbox removed. The second revision drove 12.52 m forward and 12.54 m in reverse on the native test floor and passed lift, hold, dump, curl, lowering, braking and steering. These checks use the game factory and a test world. Paid purchases and actual site save files were outside this test.

Build.cmd also runs station allocation, replacement, late import, native family ownership and staging API fixtures. See [service scope](sdk/CAPABILITIES.md) for the distinction between native and synthetic evidence. The current fleet gate needs a fresh full-fleet test, including the MJ DL50 and DA45S inputs and the outstanding solo site passes. Earlier fleet results below apply to their original packages.

## Steam staging2 27314317 (4b79ec0bbdee)

Build with `Build.cmd`, then run `python DirtyLib/package_release.py --station-27345207` from the repository root for the current staging executable. Use `--station-27314317` for the prior staging package. The 27345207 station edition enables native dozer/hauler/compactor/hooklift readers and drops in [the build manifest](compatibility-27345207.json); running gear and large-loader bucket helpers remain pending on that build.

The combined [station fixture](tests/station_27314317.py) installs the fleet into a disposable copy and launches the game three times. It checks 15 offers, their shipments, native resources, a saved empty paving truck, the K1M specification readers, and two independent instances each of the DT10, DA-612C and XL Front Loader. The loader test checks four wheel contacts, lift, hold, dump, curl, lowering and driving. The native yard bench exercises the eight contacts, forward drive, service brake, reverse and steering. The two relaunches add the drop-in profile and then the free catalogue. The hooklift unit test separately checks the initial tipper and restoration with and without an existing body.

The installer checks include upgrades from 27267753 and 27290801, backups, package hashes and retained profile and INI data. The [fleet record](../docs/fleet-compatibility-27314317.md) lists the limits of these checks. Paid purchase, physical delivery, seat input, material work and saving and reloading a site remain unverified.

The fixture requires `Install-All.cmd` to install the MJ DL50 and DA45S DLLs and profiles. It checks their file hashes, the five station offers and shipments, the trailer category for all three trailers and the DA45S mesh alongside the K1M TA 240.

### New vehicle IDs and loader buckets

On 27314317 the save writer copies the first string from the head vehicle's placement. It skips the variant field at offset `0x150`. DirtyLib now restores the mod ID on the head after the stock factory finishes. It leaves old stock records alone.

The [spawn test](tests/spawn_identity_27314317.hpp) calls the station delivery routine and reads the field the game saves. Before the fix, an MJ DL50 returned `large_loader`. In the isolated game run, two rebuilds from that field kept all nine mod IDs and five stock IDs. The test orders two DL50s. Each rebuild starts without a bucket, then uses the game's attachment ID and name routines, factory and pin joint. The game rejected the internal ID `bucket` on its own. DirtyLib now requests `large_bucket` for that step and supplies the matching loader's spec. All four rebuilt buckets used the right 3,197 kg spec and had no separate save key. The stock loader kept its 1,670 kg spec.

The [hooklift test](tests/hooklift.cpp) also checks that rebuilding a paving truck from its ID alone skips the starting tipper. The native test calls the factory directly. It does not write or reopen a site file. For a full check, order a mod vehicle and its stock peer, save, quit, reopen the site twice and check both machines and their attachments.

### MJ DL50 bucket delivery

The [native delivery test](tests/loader_27314317.hpp) starts a disposable physics world and calls the station delivery routine. The prior 27314317 package created one roster entry and left the DL50 empty. With the fix, each order created a loader and a bucket. Both machines referenced the same DL50 spec. The game linked each bucket to its own loader in both directions.

The fleet test passed three launches. Two DL50s each used a 3,197 kg bucket with a load half-width of 1.8983 m. The stock loader kept its 1,670 kg setting. The first DL50 took both stock replacement buckets and then its own again. The second loader kept its bucket. The fixture calls the pin routine directly for swaps. It skips payment, the player menu, site placement, soil and save/reload.

### MJ DL50 before the merge

Checked the station, factory, loader specification and resource reader entry points against the installed executable. The standalone adapter fixture passed. The two installers passed an offline upgrade from DirtyLib 27290801, repeat installs and installation to separate player profiles. The package checks matched MJ's model and the loader and bucket walking hulls with the donor archive. Purchase, delivery with the bucket, cab operation and save/reload need an in-game check.

## Steam staging 27290801 (5c25db8fe242)

### Automatic station listings

The native station fixture runs the same disposable game before a vehicle-only mod is installed, after copying it into the active profile and relaunching, and with the DirtyTools free startup catalogue. The new IDs came from the format-2 `mod.toml` declarations and loaded definitions. The game rejected a second package with a missing definition. Its ID and an undeclared TOML file produced neither an offer nor a shipment. The fixture verified the active data home and redirected Windows roaming and local folders to the temporary directory.

The station contained one offer and one same-ID shipment for each eligible new ID. A per-vehicle INI value set one price to 24,680. An invalid value used the configured 145,000 fallback. A native `shop.toml` offer at 65,432 and its two-item `ship.toml` mapping were preserved, and a conflicting `ship.toml` mapping blocked automatic listing for its ID. A late ABI v1 client took over one automatic row at 76,543 with its own description. The eight installed client offers passed with their normal prices and again at zero. The automatic and late-client prices also became zero in the free run. The F10 message passed through after calling the legacy `openMenu()` slot in every run.

The fixture exercised the native registry, catalogue and shipment tables. Confirm buying and receiving a newly listed vehicle, then driving and reloading it in a Steam-launched site. The full source build also checks duplicate profile and board IDs, v1 registration and action dispatch.

### Importer and factory

The isolated native test in `tests/station_27290801.py` uses a temporary game and profile, the released loader and the shipped DA-612C definition. The new importer accepted 26 body rows at a 400-byte stride. The 32 control rows start at definition offset 0x690 with a 176-byte stride. The previous adapter expects 304-byte body rows and controls at 0x520.

The yard-edition DirtyAsphalt client registered the DA-612C against the native board. Seven other current-edition client offers and shipments also passed. The factory built two 26-body DA-612Cs and two four-body DT10s with distinct body IDs. All eight contacts per paver matched their frame, steering knuckle or receiver caster. The catalogue contained one matching offer at 790,000, then one at 12,345 after a price change. The shipment table contained one matching vehicle. The game read the packaged crusher override and all three feeder overrides byte for byte. The simulation API reported unsupported. Purchase through the station UI, physical delivery, seat controls, soil work and save/reload remain unverified on this build.

## Steam staging 27267753 (48a77946f76f)

### December 10: DA-612C testable release candidate

The paver now uses native longitudinal/lateral tire factors 2.2/0.8, a 0.45 yard
range and recalibrated working bank trim. Its full native drive suite passes
flat/+5%/+10%/-10% empty/full starts and braking, transport steering release,
working turns, payload and three-instance factory checks. All grades are default
release gates. No shared physics ABI or solver change was needed. Both native
paver reports now bind their evidence to the exact DirtyLib DLL hash; packaging
rejects reports from a different library binary.

Capture output uses distinct runs in LocalAppData with completion metadata,
stop reason and seat/focus flags. The host regression checks duplicate ticks,
partial wheel failure, epoch/tick rewind, duration limit and file output.
Interactive menu/capture, purchase, soil, stock-hauler intake, paving/compaction,
duplicate purchased machines and paired save/journal reload remain open. The
[operator card](../DirtyAsphalt/GAMEPLAY.md) defines the Steam solo-site pass.

The rebuilt paver and library packages passed preceding-release upgrade and
repeat installation with the range recorder in disposable game/profile copies.
The final master bundle installed all 12 components twice and passed all 10
native fleet listings, prices and shipments with normal and free pricing.
Package CRCs, payload hashes and nested component identities passed. The analyzer
confirmed the unchanged supported EXE/pack pair, 147 unchanged source references,
three unresolved and one unused, with no matching live capture. The native
importer again exited before opening a gameplay profile (exit 1).

### December 10: physics diagnostics and independent experiments (preceding tuning)

`physics-diagnostics-v1` adds guarded wheel-motion reads and bounded CPU timing
statistics. Host tests cover percentiles, angle wrap, contact loss, duplicate and
missing ticks, body replacement, invalid reads and the exported ABI. The paver's
bounded capture records one selected instance and writes only when requested.
Its interactive menu/capture still needs a loaded-site pass.

The expanded native fixture reads eight real wheel poses and owner bodies,
rotates and reads back a smooth rigid ramp, and runs empty/full starts and braking
on flat, +5%, +10% and -10% grades. Flat and +5% pass. The report explicitly records
three `GRADE_LIMIT` cases at 10%; `--require-grades` remains a failing acceptance
target. Lower-range and empty-apron experiments do not remove those limits.
Existing native cab, load, turn, tool and instance checks remain release gates.

The isolated DirtyLib discharge prototype passes host failure/conservation tests
and calls the real native pending-queue append with bounded preallocated storage.
Two-of-four and zero-of-four acceptance preserve the accounted quantities. It is
not exposed to normal paving; a durable outgoing journal, GPU submission timing
and save/reload remain unverified. Independent AVX2 host experiments compare
grain-tail scanning, scratch reuse and flag packing. No global optimization or
replacement wheel solver is enabled. See [the complete findings](../DirtyAsphalt/PHYSICS.md).

The extracted DirtyLib source builds and runs its tests independently. Disposable
preceding-release upgrade and repeat-install checks expose `PHYSICS_DIAGNOSTICS 1`
with the DA-612C offer/shipment. The rebuilt full bundle installs all 12 components
twice and passes all 10 fleet listings/shipments under both pricing modes. Older
clients pass both DLL load orders. The analyzer still reports 147 unchanged,
three unresolved and one unused reference, with no matching live capture. The
native importer exits before a playable profile opens; these are not purchase,
soil, live capture or save/reload gameplay confirmations.

### December 10: material transfers and journal recovery

`material-transfers-v1` moves loose-grain view, synchronization, source-owner checks, removal and tally adjustment into DirtyLib. The DA-612C uses copied snapshots and calibrated runtime densities, with no nominal fallback in its integrated shipping path. Native disassembly at RVA `0xe22a30` confirmed that a zero return means no pending work; the adapter checks the pending flag after synchronization instead. Full EXE/pack fingerprints remain those in `compatibility.json`.

The MSVC release build passes existing adapter, vehicle, lifecycle, machinery and terrain tests. The new material-policy fixture covers overlapping boxes, donor exclusion, bounded-page fairness, stale owner/site/tick/full samples, invalid densities, tally shortage, durable-commit failure, reentrancy and refusal to replay partial retirement. The exported-table fixture reads modified asphalt density (2150 then 1600 kg/m³), rejects ambiguous calibration, refreshes on a changed tick and exercises size/version/name and solo-thread gates. Engine calls are substituted in these fixtures.

The real SQLite fixture preserves legacy stock bytes in the migrated database and its backup. It checks transaction rollback, plausible record corruption, unknown schema/identity/record size, twin inventories, successful intake completion, refusal to reopen an unfinished transfer and removal of future credit on an earlier-tick rewind. An integration test runs the production material transfer policy and paver journal together with preparation and retirement failures injected. Intake AABBs cover 133,416 accepted points in twelve turned/pitched receiver poses. Existing conveyor, mass, terrain undo and 150/500 mm placement tests pass.

The native drive/load and tool fixtures, isolated preceding-release upgrade/repeat install, importer/renderer/offer/shipment checks and older client DLL-order checks are recorded with the release. The material table is exposed as `MATERIAL_API 1`; the native process remains a registry fixture with no gameplay profile opened (exit 1). The analyzer reports the identical 27267753 pair, 147 unchanged references, three unresolved and one unused source reference, with no matching live capture.

These checks do not establish live GPU grain intake or game-save atomicity. The journal keeps the original class/slot/name identity and raw stock layout, adding checksums and pending markers at schema version 2. Durable vehicle identity, same-tick game-save reconciliation, live stock-hauler discharge, two purchased DA-612Cs, 95 mm paving/compaction and save/reload remain open. See [journal recovery and limitations](../DirtyAsphalt/JOURNAL.md).

### December 10: shared machinery adapters

The DA-612C now registers wheel and rig specifications through `machinery-physics-v1`. DirtyLib owns the wheel factory and native physics-step hooks, payload mass/inertia updates, checked body contacts and cab-value queries. Existing ABI tables remain unchanged. Specification values, gearing policy and material inventory distribution stay in the paver.

The exported machinery table passed named-channel binding, immutable registration, owner conflict, twin-handle command isolation, caller-input preservation, two-tick expiration, clear, removal/replacement and rewind checks. A terminal physics-call substitute makes the dispatcher assertions observable without a live site. The shared wheel test preserves native vector identity, remaps checked body owners and leaves a foreign profile mod unchanged. Existing lifecycle, vehicle, terrain, grade and track tests also pass.

The native DA-612C drive/load and tool benches passed with the installed shared wheel adapter and the production generic payload implementation. These are controlled physics tests, including three concurrent machines and eight load stages; the full live controller still requires a loaded-site pass. The material-accounting regression passes unchanged. The extracted DirtyLib source builds independently, and the older DT10/Native Asphalt clients pass both DLL load orders without DirtyTools. A disposable upgrade from the preceding lifecycle release preserved recognized backups, repeated cleanly and exposed both new and existing API tables with the DA-612C offer/shipment. The native importer fixture reported no gameplay profile opened (exit 1); purchase, live input timing, focus loss, 95 mm paving/rolling and save/reload are not established by these checks.

Full-bundle validation exposed an intermittent unavailable simulation adapter during startup. Review found that a failed near-relay allocation could skip the rest of a large free region after a competing allocation. The simulation and shared wheel adapters now probe the next allocation unit on failure; a deterministic first-allocation-fails regression passes. Runtime errors now distinguish occupied call sites from allocation/protection failure. The rebuilt bundle subsequently installed all 12 components twice and passed all 10 native fleet listings/shipments with both ordinary and free pricing. This is importer/renderer evidence, not loaded-site gameplay.

### December 10: DA-612C lifecycle milestone

The new `simulation-events-v1` extension and the migrated DA-612C controller built with MSVC x64. The original v1 ABI, catalogue, grade, tracks, twin-vehicle and terrain regressions pass. The extracted DirtyLib ZIP also builds and runs its tests independently.

`tests/runtime_events.cpp` exercises duplicate phase calls, pause, late subscription, roster replacement, seat and focus events, site changes, reload, rewind, callback ownership, self-unsubscribe, reentrancy, exception quarantine and concurrent unsubscribe. Its native relay check uses allocated fixture memory and verifies preflight refusal, preserved bytes, both relay calls and conflict/repeat refusal. These are controlled fixtures, not a loaded game site.

The installed 27267753 executable accepted the actual native phase adapter in a disposable game copy. The DA-612C registry probe reported `RUNTIME_EXT 1 state 1 active 0`, the $790,000 machine offer and its same-ID shipment. Fresh/repeat installation and an upgrade from both pre-change release ZIPs preserved existing files and recognized backups. The older DT10/Native Asphalt clients passed both DLL load orders without DirtyTools. The native process exited with code 1 before opening a gameplay profile; the explicit registry-only test mode records that limit and still requires the complete native importer/renderer/shop report. It does not waive a wrong-profile assertion when a profile log exists.

The extracted master bundle installed all 12 components twice. Its native importer fixture passed all 10 fleet listings, prices and shipments with ordinary pricing and the DirtyTools free catalogue. Override ownership checks passed for 41 paths, and 42 with the optional free catalogue. The bundle contains byte-identical current DirtyLib and DirtyAsphalt component ZIPs.

The DA-612C native drive and tool fixtures pass, including three concurrent factory instances, wheel ownership, forward/reverse cab travel, loaded working curves, braking, tool contact and cab toggle edges. Mesh comparison covered 11 poses and 2,035 node probes (maximum position error 0.000451 mm). The material fixture passed independent inventories, 54 raw receipts, source ownership, residual conveyor material, starvation, terrain undo and two-copy rewind. The drive fixture's window title was corrected to meet the library's existing SDL window lookup; a failed renderer attachment now has a specific diagnostic.

The analyzer handoff compared identical game/pack fingerprints: 147 unchanged references, three unresolved and one unused in source; no matching live capture. Real purchase/delivery, simulation timing through pause/unpause, focus loss under load, stock-hauler intake, 95 mm paving/rolling, duplicate machines and save/reload remain open in a Steam-launched solo site. Runtime readiness alone is not certification of these operations.

The release adapter recognized the isolated Steam executable and attached the named machine control and DT10 draw callbacks. Its board contained both the stock dozer and the format-2 MJ DT10. The game decoded all four bodies at 60,856, 3,400, 2,800 and 3,200 kg. Its draw routine returned all 362 mesh primitive groups in each of seven passes. With synthetic drive speeds and body poses the renderer moved 116 nodes with both tracks running, 58 with one track running, and returned every node to its rest pose when the motion was reversed.

The x64 build passed catalogue, price, delivery, menu and named-lever tests. The grade, twin-instance vehicle and terrain fixtures passed, including transactional rollback and save rewind. Driving, grade hold and terrain edits in a loaded player site remain unverified.

The extracted DirtyLib source package built independently, and the released installers passed fresh and repeat installation and both real vehicle-client DLL load orders. The shared family service also loaded the two K1M specifications alongside MJ Walce. The [fleet record](../docs/fleet-compatibility-27267753.md) covers shop prices, shipment IDs and gameplay checks.

## Steam staging 27236198 (6567e33bb70c)

The maintainer confirmed the project-folder installer worked in their live installation. In isolated tests, both the project installer and the extracted ZIP installed files matching all three release hashes.

The analyzer compared the saved 27212622 baseline with the installed EXE and pack. It found 45 changed assets, one addition and one removal. Exact hashes are in `compatibility.json`. The native board, catalogue, delivery routines, control slot and session fields were compared against the two images. The DirtyTools verifier mapped the new EXE read-only. Adapter, grade, restore, rocks and HUD tests use fixtures. DT10 blade contact tests covered 16,453 face rays with zero uncovered. Local-site purchase and delivery, DT10 seated grade, paving and compaction, rock editing, restore and save/reload still need a gameplay pass on this build. The rebuilt analyzer passed 19 tests. Installing DirtyLib and both real vehicle clients twice without DirtyTools and exercising both DLL orders took 6.67 seconds. An isolated four-package upgrade from the previous release, including repeat installation and migration of an active expanded-free catalogue, passed in 12.53 seconds. The staged 27236198 game loaded all four DLLs through the file reader at 0x126CD80. DirtyLib logged the adapter ready. The process exited with code 0 before entering a playable site.

### Machinery extensions

On December 9 the exported vehicle table passed the twin-instance regression for slot identity, seat, attachment direction, pose indexing, wheel contact/load, velocity, exclusive controls, class fallback, removal, replacement and save rewind. The test invokes the production C API and control lookup with native-shaped data and substitutes the registry and body-pose engine calls. The terrain suite passed measured material writes, transactional rollback, revision checks, solo-site restrictions and retained receipt limits. The package rebuilt from an extracted ZIP without an adjacent source checkout. Fresh and repeat installs alongside the existing DT10 and Native Asphalt clients passed in both DLL load orders. Operating two purchased machines under player control still requires a signed-in gameplay session.

## Historical verification for 27212622


| Check | Observed result |
| --- | --- |
| MSVC x64 release build | DirtyLib, DirtyTools and both vehicle clients built. The adapter and DT10 grade test executables passed. |
| Catalogue and shipment fixtures | Separate stock and DT10 IDs, one shipment per key, rejection of an incompatible shipment, price edits in the same buffer and free-profile precedence passed. |
| Vehicle and menu fixtures | Vehicle/control lookup matched the requested axis and rejected the wrong axis and machine. Checkbox callbacks persisted settings. DT10 manual/hold, local-seat filtering, expired state and single-use toggle passed. |
| Clean install without DirtyTools | Extracted the three release ZIPs into a fresh temporary directory, ran each installer twice and loaded both real vehicle DLLs with DirtyLib first and client first. Passed in 5.84 s, including the game-file copy. |
| Installed upgrade with DirtyTools | The staged previous vehicle editions upgraded. The real 27212622 loader recorded DirtyLib, DirtyTools and both clients. DirtyLib logged a matching native adapter. The isolated process exited before a playable site opened. |
| Update Analyzer | 19 unit tests passed. The packaged EXE's developer acceptance took 41.74 s, including real vehicle/recipe traces, missing optional inputs, a conflict, no DirtyTools, an unknown build and execution outside the project. The historical 27184849 to 27212622 acceptance took 93.73 s, including five F8 captures, 27 occupied slots and four terrain probes in the paired dump. |

## In-game acceptance still open

1. Install a vehicle with a unique profile ID and relaunch. Open the Forward Station and verify the vehicle's price, purchase and delivery. Repeat with DirtyTools free pricing.
2. Try the installed clients alongside their stock counterparts. Save, reload and order each custom vehicle again.
3. In a build with the DirtyTools action list, close the Forward Station and apply a client price change, then reopen the shop. On 27267753, sit in the DT10, engage and release grade hold, switch seats and check the lower-left DirtyTools HUD.
4. If an offer stays missing, inspect mods/DirtyLib/DirtyLib.log for its board, delivery or catalogue status. An adapter-ready line only verifies the executable fingerprint and entry signatures.


## December 8 source and synchronization review

The installed Steam executable is now build 27236198 (SHA-256 180d7ec06ff178c2ae2adbf7dee3d6d5cfc2d6e60701e0561c5132ae6148423e). Against the saved 27212622 reference the analyzer found 45 changed, one added and one removed asset. There were zero matching live captures. This release supports 27212622 only.

* Automated on this review: rebuilt the four native DLLs and analyzer. The analyzer's 19 unit tests passed. Its developer acceptance passed in 44.32 s and its original five-capture historical regression passed. The six-package fleet build passed on the saved supported game files. The SDK example compiled with MSVC, the DT10 blade and rig sweeps passed, and the DirtyTools offline native routine/lookup checks passed.
* Controlled fixtures: station ownership, repeat registration after repricing, catalogue and delivery layout, named axes, seat filtering, grade expiry, DirtyTools restore and rocks, and HUD/key tests at three resolutions passed.
* Process integration: the real client DLLs registered queued offers in a non-game host without DirtyTools. A fresh installation, repeat installation and both load orders passed in 5.97 s. This process did not service native purchases.
* Staged game: the supported executable loaded the four rebuilt DLLs and DirtyLib logged the native adapter ready. The process exited before a playable site opened. This review has no new interactive shop, delivery, vehicle or save/reload evidence. The open checks above still apply to the supported build.
