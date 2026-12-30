# DirtyLib v1 verification

## Current source for public 27535554 and staging5 27700264

The release supports only these two builds. The game image checks cover the panel and row calls, axle assembly, drivetrain and steering fields, Tipper ownership, pose, joint operations and tailgate. The vehicle fixtures exercise copied and expired display rows, four and five axles, independent walking beams, pivot limits, competing carriers, recovery, release and seat ownership. These are offline checks.

Before release, use a disposable solo site on each branch with a mod that registers these services. Verify the display when changing seats, all ten contacts under drive and braking, reverse steering on a slope, pickup, tailgate, truck recovery, release and save/reload. Check a stock vehicle alongside the registered one.

All three installers preserve [Keemm4 4.1.8](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.8) on either supported build. The official player ZIP has SHA-256 `f5e00478b69eac6ad7258dffeaa717f9bebdfe17af80eda69447a209e312ba56`. Its `version.dll` has SHA-256 `f457b26010b018e78f28adaec5754358dc835cce8b1fc2ae4be694bd25ea9303`.

## Historical results

The following notes apply to their original snapshots only.

## Staging5 27700264

Revision d92831bb5c11 changes the session, camera, terrain, machinery and control layouts. The offline test compares both file hashes and the mapped Steam image, checks the service signatures and rejects altered copies. Counted cab records now use stride 0x108 and the definition stores controls at 0xd00. The previous staging5 profile retains its 0xf8 stride.

An isolated 27700264 launch with official Keemm4 4.1.7 loaded DirtyLib and the full DirtyTools runtime. The probe confirmed station offers, price changes, owner rejection and machinery registrations. Solo placement was tested with the PR build of the loader. Two-player replication remains unverified.

## Staging5 27678834

Revision b9b1e6c63227 uses a [separate station profile](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/compatibility-27678834.json). The offline core test checks the paired game files, service selection, code signatures and rejection paths. The session fixtures check the new account, loadout, weather, rain and belt owners, invalid pointers and a counted roster. Both Keemm4 4.1.3 and 4.1.4 logged that native plugins were skipped during isolated launches. Use a disposable solo site before using an existing save. Check ordering, delivery, attachment mounting, seated driving, controls and a save/reload cycle.

The r2 installers support the following official loaders on 27678834, staging4 and public. On 27700264 only 4.1.7 or the bundled loader works. They compare the installed version.dll against the DLL hash.

| Keemm4 | Player ZIP SHA-256 | version.dll SHA-256 |
| --- | --- | --- |
| [4.1.5](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.5) | `305c738939c98122c44f19d287b26d0fa458b70ee064911eb92fc94624dd5d31` | `01bcfcfb88d78cc31d1475c15a22cd53eb5e81f54529a2a7084ea00ee38c3566` |
| [4.1.6](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.6) | `960573fb04ad4a02d652fca26b0c146fdce04ecd5e21128b8f7c77e4824d0908` | `98334f748ca38a4102edb6007fe7d9fcf5e5fb186d70a57c5dd101ed1e802ed9` |
| [4.1.7](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.7) | `d657b3ab307b13b81f8377df8770f6385509606c31dc9e58e806862c1ae46ff8` | `90115d0d75cc6f46056d542453b0d03fa08b2d05c9fc9c0cb5353668b6a1c473` |

## Staging4 27634278

The December 23 profile uses revision 778e4f870e24. See [the paired game hashes](https://github.com/Darkwiiyou/DirtyMods/blob/6c2cefa7cd2523a490524805efe49d8e574171e7/DirtyLib/compatibility-27634278.json). The session fixtures exercise the new pointer owners, account changes, missing accounts and counted rosters. The F8 export still reads wheel load at +0x290. Previous player results apply only to the listed builds.

The official [Keemm4 4.1.3 player ZIP](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.3) has SHA-256 3cebef2497420a968b42e604ee873aac3a937982f2cbe7673efa409f65ede2ab. Its version.dll has SHA-256 8644110b2c2bf70017ff7fbdc14aa35725b72333f4fe1a57089bb5d1ddf0a838.

Isolated startup with 4.1.3 on public 27535554 and staging4 27634278 registered both mods, the controller example, machinery and native family probes. The station applied a dozer offer and a price update and rejected a conflicting owner. Separate disposable installs preserved the loader and rejected modified copies. On 27634278 the combined installer also rolled back a failed switch from each tested 4.1.2 loader and restored each backup on public. The installer also kept 4.1.3, the settings and prior backups intact through a staging4 to public round trip.

### Format 2 Tipper cradles

The December 23 source adds [Tipper cradles](sdk/TIPPER.md) after the packaged preview. The [offline check](https://github.com/Darkwiiyou/DirtyMods/blob/6c2cefa7cd2523a490524805efe49d8e574171e7/DirtyLib/tests/core_27634278.cpp) matched the game and pack for build 27634278. It rejected a separate change to each of 25 code locations and six table entries in a copy of the image. Three checks cover the native tailgate test, lock change and physics read.

The [vehicle test](https://github.com/Darkwiiyou/DirtyMods/blob/6c2cefa7cd2523a490524805efe49d8e574171e7/DirtyLib/tests/tipper_27634278.hpp) uses simulated physics calls. It covers a root body with a switch, a platform with folding and sliding latches, and two folding arms with a switch. None need wheels. It checks latch axes, competing carriers, a trailer ahead of the Tipper in the roster, mod and class conflicts, invalid poses, stale positions, tipping, release, recovery, removal in either order and joint cleanup. The public 27535554 package at that time lacked this service.

On December 23, two isolated solo runs used the same Tipper code with extra logging and test controls. The first run caught a brief release at the start of tipping. The test also placed bins too high on the two-axle trucks. The second run used shorter rails on those trucks, placed the bins closer to the bed and allowed 0.65 degrees of movement on the hooklifts. The folded arms moved up to 0.17 degrees during the manual tip, past the old 0.162 degree limit. Each test vehicle set its own limits.

In the second run, a four-axle hooklift drove, turned, tipped an empty stock Tipper to 55.31 degrees and lowered it twice. It released only when the arm opened and left the bin on the ground. A two-axle platform with one latch drove, released and secured its bin twice. Both trucks kept their bins through recovery. The game, the vehicle links and the Tipper API agreed on every tick through tick 4110.

The player locked a Tipper with a cab switch on a second two-axle platform, drove 20.80 m and unlocked it. The player also picked up a Tipper from the ground with another hooklift, drove 37.58 m, tipped to 55.31 degrees, lowered the bed and set the bin down. Each manual truck recorded one attachment and one release.

A third isolated yard checked a loaded bin, two carriers within reach of one bin, towing with a bin attached, recovery and save reload. The 400 kN·m lift stalled with about 13.2 t of gravel. The 650 kN·m test lift reached 55 degrees with the gate locked. The two manual captures before the tailgate change both showed the gate locked, once with the bin attached and once with it released.

The [tailgate tests](https://github.com/Darkwiiyou/DirtyMods/blob/6c2cefa7cd2523a490524805efe49d8e574171e7/DirtyLib/tests/tipper_27634278.hpp) cover the original v1 record, control name conflicts, lock and unlock, repeated input, seat and owner changes, missing or invalid input, pickup, release and a trailer ahead of the bin. They use a simulated cab and bin.

In the live tailgate test, the manual LVSR recorded a gate press at tick 47461. The driver then extended the arm at ticks 47595 through 47671. At tick 48247 the stock Tipper showed the gate unlocked, the locking lip at -95 degrees and all 13,224 kg still aboard. The cradle had released the bin.

The driver stowed the arm and secured the same bin again. All three follow-up captures showed the manual LVSR in slot 4 carrying `tipper_4` in slot 9. The other three gates stayed locked.

| Tick | Manual Tipper | Gate angle | Load |
| --- | --- | ---: | ---: |
| 64845 | Level and unlocked | 0.77° | 13,224 kg |
| 65482 | Tipping at 54.27° | 47.83° | 1,347 kg |
| 66166 | Lowered and locked after the press at tick 66040 | 0.00° | 209 kg |

The 650 kN·m test truck discharged 13,015 kg (98.4%) and relocked the gate. The tipping capture also showed 7,800 gravel grains outside containers. These captures confirm the live result. The automated check still lacks a locked baseline from before the first press in this run. Removal of a single machine while the site stays open still needs a live check. The Flower Hill results below predate this feature.

### Flower Hill after packaging

The player reported a successful solo test with both mods and Keemm4 4.1.3. The game saved at tick 2723 and restored all 15 machine records. The player resumed in the delivered test hauler, which moved both before and after reload. The vehicle and diagnostics APIs agreed on contact and normal load in all 59 wheel samples. UpdateAnalyzer matched the Ctrl+F8 capture at tick 3175 to 27634278. It showed the player on foot and the delivered hauler in slot 14.

The release ZIPs retain the verification notes written before this session. The analyzer accepted the clean build and vehicle drop tests. Its full SDK checklist still lacks complete evidence for 13 scenarios, including other vehicle families, material transfers, terrain accounting and live vehicle replacement. Physical controller input and rumble remain untested.

## Controller API v1

[Controller tests](tests/controller.cpp) cover raw and filtered input, invalid buffers, mixing, owner isolation, expiry without game ticks, focus loss, disconnects and simulated wheel impacts. The test uses a simulated pad. Isolated launches on public 27535554 and staging4 27601761 with Keemm4 4.1.2 and DirtyTools checked the controller export, XInput backend, slot queries and the example action. No physical pad was connected. Loaded-site feedback remains untested. Use the [hardware checklist](sdk/CONTROLLERS.md#try-the-example) to verify motor response and driving feel.

## Dirt Town Mod Loader 4.1.2

The official player ZIP from [veilednet v4.1.2](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.2) has SHA-256 `c1dc2856711c362a62fe5fdfcf824f064087a3080eb2c8bc862badc7804cc6d3`. Its version.dll has SHA-256 `6a347e93665b48f16bfae26ba46e0cfb2f7f35e6eaa847acc364a769122e3f79`.

A separate local 4.1.2 build has SHA-256 `62f6c7e598644d4ec80fc8b1bbc006fee50a61df194917f8f6a9968bcab6863b`. The installers only preserve these two exact 4.1.2 binaries. Other builds with the same version number require separate verification.

In separate disposable game copies, 4.1.2 loaded the released DirtyLib and DirtyTools DLLs on both 27535554 and 27601761. The station probe confirmed registration, pricing and owner conflict handling. Both games exited normally. This loader check did not exercise F10 or loaded-site play.

## Steam staging4 27601761 (c0b48cb517ec)

Run Build.cmd for the preview, then run Build.cmd --check-core with the matching game folder. Set DIRTYLIB_STAGING_BUILD=27535554 before building for public. Use the matching --station-27601761 or --station-27535554 option and --game when packaging.

The offline suite covers both profiles, including wheel ownership and counted arrays. Staging4 uses terminated class IDs and a terminated site path, a 448-byte wheel contact, a changed attachment parent, revised gear and control offsets and updated native readers. An isolated staging4 game accepted station offer and price changes, rejected a conflicting owner and accepted family, loader, hooklift, rig, pose and gear registrations. The first Yard test confirmed purchase, driving and reload but reported an empty SDK roster. After the class reader fix, Flower Hill reported 13–19 entries as the player added and removed pipes. The test hauler was drivable and retained its identity when the save reloaded into a different slot. Body pose, wheel pose and terrain reads succeeded.

The staging4 game export reads the wheel load from the float array at +0x290 (0x10F8699) and the contact byte from +0x448 (0x10F86D8). The SDK previously sampled +0x128 and recorded zero load. The updated diagnostics, vehicle and simulation fixtures distinguish these fields. The 22 December Flower Hill retest confirmed the corrected load on wheel 0 of the test hauler. The vehicle and diagnostics APIs agreed on contact and load for all 101 samples with the hauler present. At ticks 9470 and 9485 both read 56,137.8 N with ground contact. The game exported 56,138 N at tick 9472, consistent with its whole-newton precision. This comparison covers one wheel and one stopped capture.

The player drove the test hauler, returned it and received another. The roster dropped from 16 to 15 entries on removal and returned to 16 on delivery. The first hauler occupied slot 19 and the new one occupied slot 24. The only zero-load sample occurred at delivery before contact. The game exited normally. These solo checks cover the tested hauler and site. They leave the wider fleet, materials and live replacement scenarios unverified.

## Steam public 27535554 (8bc760ee0dcf)

Run `Build.cmd`, then `python package_release.py --station-27535554 --game "<game folder>"` in DirtyLib. Select an older profile explicitly with DIRTYLIB_STAGING_BUILD when rebuilding it. The [core test](tests/core_27535554.cpp) verifies both hashes, tests altered instructions and exercises counted station, trailer and draw arrays. The [vehicle fixture](tests/vehicle_instances.cpp) covers the 256-byte body, 464-byte body definition, 248-byte cab record, wheel ownership, suspension and independent commands. The [material fixture](tests/material_api.cpp) covers counted grains, the outlet, partial acceptance and recovery. Those tests use local data and test doubles.

In disposable native runs with revision 8bc760ee0dcf, the SDK applied and repriced a stock dozer. The game accepted registrations for dozer, hauler, compactor, loader, hooklift, model poses, cab machinery and running gear. The [release test](tests/release_27397682.py) with the official articulated hauler exercised publication of two revisions, rejection of conflicts, restart without the inbox and fallback to archived originals. This checks definition replay. In the Valley solo test, the player ordered the test hauler, drove it, saved, reopened the site and drove the same vehicle again. The SDK recorded wheel contact and suspension load. Digging, material transfer and concurrent vehicle revisions still need separate checks. Use a new solo site and keep the normal fleet separate.

## Steam staging3 27427751 (a6b08be93651)

Run `Build.cmd` for the native tests and `Build.cmd --check-core "<game folder>"` for the [game file checks](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/tests/core_27427751.cpp). Set `DIRTYLIB_STAGING_BUILD=27397682` only to rebuild the previous profile.

The offline suite passed for the new station, vehicle, terrain, material and save layouts. It checks the game and pack hashes, rejects altered code and tests the 376-byte material rows. Gameplay still needs a local drive, a station delivery, a terrain edit and a save and reload. Results below cover older builds.

## Steam staging3 27397682 (2d4db417ddf2)

Run `Build.cmd --check-core "<game folder>"` from DirtyLib to build the DLL and run the [core test](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/tests/core_27397682.cpp). It maps the game file as read-only data and checks both SHA-256 hashes. Omit the folder to run just the synthetic checks. Neither path starts Dirt Town.

The December 15 UpdateAnalyzer scan matched 52 entries, 67 fields and 19 layout checks. It indexed all five official format 2 examples without conflicts or duplicate IDs. The [station adapter](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/src/station_27397682.inl) checks its routines after the core checks both files. The [site checks](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/src/site_27397682.h) then verify the vehicle, contact, hitch, terrain, material and discharge layouts. Only four shared engine calls can run through `game::Fn` on this profile. They read ground height, read a column, write a column and emit material. The offline test changes each checked site and importer instruction in a copy and checks that DirtyLib rejects it.

The board copies 34 stock rows before appending profile items. It reads the item vector at `+0x30`, advances by 112 bytes and writes 32-byte rows. The profile factory copies the mod and item IDs from the registry at `0xFA27BE`. The catalogue uses 72-byte offers with the price at `+0x40`. Shipment lookup uses the tree at `+0x20`, and the reader allocates 88-byte nodes. The [station tests](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/tests/station_27397682.hpp) check the mapped instructions and reject changes to each checked location.

Local fixtures cover early registration, service states, wrong files, stock prices, updates, duplicate IDs, allocation failure, conflicting shipments, trailer grouping, attachments, profile changes and table replacement. The station fixture also checks 15 fleet IDs and their shipments after separate catalogue and shipment resets. It uses local tables without loading client DLLs. Older station, machine offer, simulation and vehicle instance fixtures also passed.

The [vehicle tests](tests/vehicle_instances.cpp) check per-vehicle cab inputs, duplicate names, toggle rejection, handles, contact, wheel ownership, poses, native trailer links and tick delivery. The [material tests](tests/material_api.cpp) cover the roadmix alias, outlet limits, loose grain transfers and refusal on unsupported builds. These tests use local data.

### Combined yard checks on December 15

UpdateAnalyzer accepted 11 of 15 checks for DirtyLib ZIP SHA-256 `79dae1b2e111ce654804f4fe503e00ab93ab2f9b7bbb5ef5624d375904f488ba` and DLL SHA-256 `63d75e3a9dd6b9b81988cdc6f3b53e6d8bd41243e65473b81bf4ea532f304e07`. These results apply to the versioned save candidate. Its ZIP predates these notes. The earlier step 5 package has a different hash.

- The five previous passes cover the clean build, client compatibility, station, drop inbox and versioned saves.
- Run 18136 started without R1 on the board. The test moved the new vehicle and mesh into the inbox at tick 570. DirtyLib published them by tick 630. The player paid $1,000, ordered delivery for $200, drove over 20 m under load and raised the bed past 55 degrees.
- Two R1 copies moved and tipped separately. The other truck stayed still during overlapping samples. The first truck held its position across three focus changes away and back. The game loaded 26 of 26 records. Both trucks took new handles and DirtyLib rejected a position read using the old handle.
- The recorder compared loads, contacts and wheel owners at six stations per hauler and 16 on the DT10. All 6,524 comparisons agreed. DT10 body 3 touched the ground at 109 of 131 sampled ticks in the first drive.
- The outlet emitted 1,824 asphalt grains (2.28 cubic metres, 3,648 kg). The test took 288 in flight and 480 during discharge. It sent these 768 grains to a pad (0.96 cubic metres, 1,536 kg). All 66 debits matched. The remaining 1,056 grains stayed outside the transfer. Mean pad packing rose from 40.0% to 89.8% as the roller crossed. The compacted surface persisted after reload.
- In run 14448 the logbook already held the LB150. The station sold the DA45S for $450,000 and delivered the tractor and trailer for $450 and $510. The game logged their coupling and saved 29 machines. The player confirmed the purchase, hitch and vehicle tuning. The DA45S used the native hauler in this run.
- Run 40300 loaded all 29 records at ticks 91541 and 98664. The game selected the DA45S and WP25 specs both times. F8 marks at ticks 93498 and 101882 show the DA45S towing the LB150 in slot 28 and the paving truck carrying no body on both visits. This run used the earlier DirtyTools DLL and a seat recorder without the terrain test.
- The WP25 moved 31.91 m from its starting point during the 1,200 ticks before F8 mark 53404 in run 18136. The game reported ground contact at all four points on every tick. The normal loads sometimes fell to zero. These readings come from game history. They do not test the DirtyLib wheel API on native rollers.
- Run 51316 used the revised DirtyTools DLL. DirtyLib returned all 27 service states with reasons on the worker and at the main menu. Roster, seat and terrain calls returned no site data in both cases. The runtime refused a second callback for the same owner and key. The game exited with code 0 and the yard save hash stayed the same.
- The terrain, terrain API, runtime event, family dispatch and vehicle instance tests passed again. Fixtures cover a partial write failure, a clock rewind, network and guest flags and provider conflicts. The strict check still needs live evidence.

### Final yard run on December 15

Run 53208 used the same DirtyLib DLL and the revised DirtyTools DLL. The player confirmed the stock hauler bed, dozer blade, empty hook arm, Left Alt boost and K1M blade. The recorder matched all 300 sampled driver positions to the game. Holding Left Alt twice raised the stock hooklift's torque setting from 2,000 to 6,000 and speed setting from 22 to 66. Releasing the key restored both each time. The brake setting stayed at 9,000.

The player bought the K1M Mining Dozer for $120,000, paid $580 for delivery and drove it before and after reload. The game restored all 30 records at tick 107773. The 22 entries other than walkers kept their names, slots and class IDs. All 22 got new handles. The two loader buckets and the DA45S and LB150 hitch matched in both directions. DirtyLib rejected the previous tractor handle and terrain token.

The terrain test found dirt on top at cells (410, 410) and (411, 410). It rejected a stale revision and a cut on the wrong layer without changing either cell or the dirt tally. Filling 0.03125 cubic metres and cutting 0.0078125 added 0.0234375 cubic metres. Undo restored both revisions and the original tally. DirtyLib rejected a second undo. The test applied the edits again. The game restored depths of 30.25 and 29.625 m.

The recorder flagged a 5 litre difference because it compared the site total just after editing at tick 101920 with the total after 5,853 ticks of play. The save at tick 107773 already contained the change. Its dirt tally matched the first reading on reload to all nine logged decimal places. The difference equals four grains. The logs do not identify the cause. Compare the site tally with the save from the same tick and the cell depths with the original edit.

An offline replay used the packaged [terrain code](src/terrain_batch.h), the measured edits and the starting tally. All 12 forced failures during apply and undo restored both cells and the tally. The code also refused undo after another change to the tally. Only the offline test forced a write to fail midway.

### Local packages for 27397682

The local Releases folder holds the exact ZIPs from the last yard run. [The package report](../Releases/verified-packages-27397682.json) records both game files, both ZIPs and every installed payload hash. Both install orders passed against disposable copies.

The source [profile checker](sdk/simulation_profile.py) now resolves a named tailgate in a model frame. The earlier checker in the tested ZIP expects a body there. The source fix passed all five official examples and eight fleet profiles. The SDK suite passed the DT10 and XL Loader checks. The optional LVSR road R2 input was absent. No installed files changed for this fix.

### Remaining release checks

UpdateAnalyzer accepted the native family and terrain evidence. Its strict check still blocks release on four items.

1. **Service status.** The worker, menu and both solo visits returned reasons for all 27 service states. The tested roster and terrain calls agreed. DirtyLib rejected a rival callback and a conflicting family name. Check an unsupported site and an actual provider conflict in the game.
2. **Simulation.** The runtime sent two enter and leave pairs and allowed a callback to remove itself. Record a backwards tick in the same loaded site. Both visits started separate lifetimes.
3. **Live updates.** Publish B while an A order remains pending, then check that sales of A can stop safely. The station filled the A orders on the same tick. The game rejected bad R3 and kept both earlier offers.
4. **Parked replacement.** This candidate lacks the operation. Implement it and check state transfer, rollback, stale handles and refusal for occupied, moving, loaded or coupled machines.

### Isolated game checks on December 15

A temporary test DLL ran in a separate copy of 27397682 with a separate profile. It used the game's factories, physics world and delivery routines with a test site in memory. The terrain, material table and queue limits came from the test. No player save was involved.

- The official format 2 hauler had three bodies and six wheel contacts. A DirtyLib throttle override moved it 20.29 m over 360 steps including 61 neutral steps. The caller's input stayed at zero. Two initial calls and the 360 steps produced 362 native tick events.
- The DA-612C paver used 26 bodies. All eight wheels matched their requested frame, knuckle or caster. The stock loader kept its 1,670 kg spec. Two DL50s each received their own 3,197 kg spec and pinned bucket.
- The dozer, DA45S, WP12 compactor and paving hooklift kept their custom IDs on delivery. The hooklift started with the tipper. The game coupled and detached MJLB150, MJSD50 and MJPT14 trailers on the DA45S.
- The native terrain reader returned the test column. The outlet mapped roadmix to gravel. A queue with four free slots accepted four of six grains and added 0.005 cubic metres to the emission ledger.
- A separate run with the regular DLL restored two versioned items and imported a third while the game ran. Each gained a board row, offer and shipment.

See the gameplay follow-up below for delivery fees, cab controls and save reloads.

### Package checks on December 15

The staging3 core checks passed against the installed game and data pack. The clean build exported 24 functions. Its DLL matched the regular step 4 DLL byte for byte. The [installer test](tests/release_27397682.py) passed a clean install, repeat install, upgrade from 27314317, rollback when the manifest was locked and backup verification. It preserved settings, accepted content and unrelated mods. It refused a wrong executable, wrong pack, conflicting loader and damaged DLL before writing any payload.

Windows denied the first hooklift run. The retry passed as detailed below. The package checks leave the standalone adapter test out. The Python checks passed for the launch helper, profile rules, DT10 and XL Loader. The optional LVSR fixture was absent. Two isolated launches with this DLL published a hauler on startup and a second revision at runtime. DirtyLib rejected incomplete and rival submissions. It restored both accepted revisions with the inbox removed. These checks do not establish saved-site behavior or full release approval.

### Gameplay follow-up on December 15

These checks used the packaged DLL in a separate copy of staging3 with a fresh solo profile. The game also loaded Workshop pack `pack_attachement` v16. The test ZIP has SHA-256 `85f934951162541c3da14a19631f32cd779d8cc8fd2c39958c756bfe1f3b1928`. The ZIP predates this note.

- The [hooklift test](tests/hooklift.cpp) passed on retry with assertions on and exit code 0. A fresh spawn got its tipper. Restoring the ID added no second body. Empty and flatrack saves kept their state. Stock fallback passed. This was a fixture. The standalone adapter test stayed out.
- The Forward Station delivered the imported sample_r1 hauler and the official wheel_loader with a large bucket. Each delivery cost $200. A second hauler without a tailgate brought the balance to minus $600. The station offered Spawn for owned vehicles, so this run did not test a full purchase price.
- Six game dumps covered the first deliveries, a site reload, three game restarts and the second order. The original hauler kept its tailgate. The second had a distinct name and kept its tailgate off across two restarts. The stock loader remained on site. Dirt Town kept the bucket on the delivered loader.
- A temporary read-only client found the right classes, body 0 poses and wheel 0 data on both delivered haulers and the loader. DirtyLib returned zero for the loader's child and the bucket's parent. The game still reported the bracket link in both directions.
- On separate sites with direct `[[attachment]]` placement, the vehicle API returned names and positions but empty classes for both hauler copies and the official loader. A temporary client got zero from throttle on the imported hauler and loader and from lift on the loader. Neither drove. The drive check did not cover station deliveries.
- The imported hauler rendered in the world, but its station preview was blank. Its cab lacked drive bindings. The range key and F to exit did not work. The same seat problem persisted after a restart with the read-only client. Loading the same official hauler through the game's mod folder under a separate ID gave it a preview, drive keys, working range selection and a working exit key.

Keep this ZIP as a test build. Check the cab bindings, preview, vehicle class and bucket link before retesting driving. The strict analyzer still lacks seven declarations in the package manifest. They cover vehicle-instances-v1, machinery-physics-v1, model-pose-owner-v1, model-pose-v1, physics-diagnostics-v1, material-transfers-v1 and versioned-save-v1. This test did not cover switching saved revisions, towing under load or live terrain edits.

### Versioned save candidate on December 15

Build 27397682 adds [versioned-save-v1](sdk/DROPS.md#versioned-saves-on-27397682). The [core test](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/tests/core_27397682.cpp) checks the profile ID copies, station delivery, save writer, vehicle restore and tool restore at seven sites. It rejects an altered byte at each location. The writer checks whether the game delivered the machine and copies the first placement string from the table at `+0x15258` into the record at `+0x20`. The reader calls the factory separately for the vehicle and tool.

The [offline test](tests/versioned_save_27397682.hpp) checks two IDs across two replay passes, a failed shipment, a changed file before publication, alias conflicts, missing and swapped folders, a renamed model, damage to both copies, a broken hash list and service status. The tests use disposable files and local station callbacks.

The player passed the solo test on the `versions` site. UpdateAnalyzer accepted the versioned-save gameplay evidence for ZIP SHA-256 `79dae1b2e111ce654804f4fe503e00ab93ab2f9b7bbb5ef5624d375904f488ba` and DLL SHA-256 `63d75e3a9dd6b9b81988cdc6f3b53e6d8bd41243e65473b81bf4ea532f304e07`. The ZIP predates this note.

- Run 52292 started with one red `testbed_r1` and one blue `testbed_r2`. The Forward Station delivered one more of each for $200 each. The player left one loader empty, fitted the rock bucket to the other and hitched the Forward Station trailer to the delivered R2. The game skipped the site's loose `trailer` and `bale_trailer` entries on all three runs. The trailer check covers the Forward Station.
- Run 43148 loaded R1 from `saved-revisions` with its working folder absent. Run 44148 used the restored working folder. Both runs used the original R2 working files. The inbox stayed absent.
- Both restarts loaded all 18 save records, at ticks 8287 and 9298. All four haulers kept their names and item IDs. DirtyLib could read each body pose. Their horizontal positions differed by at most 0.1 mm between the last sample before each save and the first after reload. The first loader stayed empty. The rock bucket and Forward Station links matched in both directions at all 47 sampled ticks after restart.
- The two game backups and the final save matched the hashes from the three runs. The versioned-save check passed. The full release still needs separate evidence for other checks on this ZIP.

### Material transfer candidate on December 15

Build 27397682 adds `material-transfers-v1`. The [core test](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/tests/core_27397682.cpp) checks 25 locations in the installed game and rejects a change to each one in a copy. The game uses a 48-byte slot at session offset `0x4fc8` and a pending flag at `0x24398`. The GPU sync, owner lookup and removal calls start at `0xf3fcf0`, `0x1221130` and `0x13f7e00`. The game counts loose grains by material at `0x5714`. Its `injected` field at `0x1d068` tracks signed changes. Removal subtracts about 0.00125 cubic metres per grain. The outlet records `ejected` volume separately at `0x1d098`.

The [API test](tests/material_api.cpp) uses local slots and stand-ins for the three game calls. It covers idle and pending GPU work, changed records, owned grains, malformed storage, low grain counts, zero and negative injected volumes, mixed materials, a failed commit and a removal that failed to clear the slot or lower the count. It checks that a client cannot change the selected grains during commit or replay a prepared batch. The [policy test](tests/materials.cpp) also checks duplicate indices, overlapping boxes, stale batches, repeat calls during commit and partial removal.

In run 53276 the original build stopped after 104 of 1,824 grains. The first intake found 96 grains but returned `DMAT_IO` before calling the client. The F8 capture at tick 17316 showed 4,096.13 cubic metres of asphalt, 0.13 ejected and zero injected. The original test used the starting terrain volume of 4,096 as the injected value, so it missed this failure.

The offline replay now starts with zero injected and makes the outlet grains visible on the next tick. With live counts the replay fed 1,824 grains and moved 768 to the roller patch.

Solo run 1064 used ZIP SHA-256 `2694c7b73caff5870c02e683a93e530da53a3731bcb942709b3f52514defdcac` and DLL SHA-256 `42b38e42094974ed85ef8569ce74b991b769f92320613eb8d9a5111797b6d502` with the separate ZTransfer test client.

The truck outlet emitted 1,824 grains. The client took 288 during loading and 480 during dumping. It sent all 768 to the roller patch and held none at the end. All 111 removals matched the active count, asphalt count and signed volume change. DirtyLib rejected each replay. All 586 outlet receipts matched the expected volume and mass.

The roller crossed 96 cells with asphalt on top. Between ticks 5520 and 12000 their mean packing rose from 0% to 56%. They held 0.96 cubic metres at both checks. The game marks asphalt as hard and the compactor showed "hard surface".

The game wrote a save. The player closed the test before checking the asphalt on reload. A client journal and a game save can still differ after a crash.

### Model pose and ownership candidate on December 15

Build 27397682 adds `model-pose-v1` and `model-pose-owner-v1` for format 2 draws. The [core test](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/tests/core_27397682.cpp) checks the draw slot and 17 instruction sites in the read-only game image. It changes each site in a copy and checks that DirtyLib rejects the change. The adapter checks the live slot before it attaches.

The [pose test](tests/model_pose_27397682.hpp) uses a local draw table and a stand-in for the native renderer. It checks registration, slot and callback conflicts, two machines sharing a mesh, nested callbacks, thread isolation, wheel copies and changes to visible nodes. It also checks that a vector move, hidden parts, other meshes and invalid poses leave unrelated draws intact.

The player reported that all in-game checks passed. Run 42120 used ZIP SHA-256 `fd4e76de127e55b15b6c3b6f95a41515db93bd5e786c6a10c24e63df1ca3de32` and DLL SHA-256 `848ceadd08ceb5303ecaac776c517e1f64698bde58a3328ea4385bcadfe476e5` with the separate ZPose test client.

- DirtyLib accepted the first registration and its repeat, rejected a rival callback and returned zero for the owner outside a draw.
- The client checked 10,952 hauler draws, including 150 draws with a 1.5 m visual lift. It found no owner or write errors. Across 1,826 paired samples, only the selected hauler showed the lift. Each release restored the bed by the next sample. The physical bed angles and rendered angles stayed within 0.31 degrees.
- Both haulers returned all six wheel stations and diagnostic readings in all 3,652 samples. The game restored all 11 save records at tick 4266. The client matched the two new handles to separate owners and repeated the first lift.
- The player confirmed that the dozer blade worked. ZPose skipped 5,476 draws because it compared the blade pivot with the item origin. The pivot sits 2.87 m away, beyond the 2 m matching limit. The corrected calculation placed the 11 logged startup positions within 5 mm of the expected resting point. The run lacks paired blade and contact readings during digging.

Both pose contracts passed on the twin haulers. The revised test client now uses each tool's pivot. It still needs a live blade and contact comparison for the combined machinery check.

### Machinery physics candidate on December 15

Build 27397682 adds the `machinery-physics-v1` contract. The [offline check](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/tests/core_27397682.cpp) checks each of 16 machinery instructions against the game and rejects a changed byte at each location. The adapter also needs the site and suspension checks. Running gear keeps its separate factory checks.

The [vehicle test](tests/vehicle_instances.cpp) covers two rigs of one class, joint cab ownership, control indices, cutting edge queries, expiry, seat and focus changes, stale handles and the solo game thread. It checks two carriers, rotated inertia, repeated loads, unloading, unequal wheel rates and a failed second carrier before any write. It substitutes the final mass setter, material query and native step. The [wheel test](tests/machinery.cpp) covers the eight-wheel remap.

The player reported that all in-game checks passed. Run 2676 used ZIP SHA-256 `a73fd4fa6a8c40f079e4ae94adf63c746a654730541fe0f5dccc6a3712167a4f` and DLL SHA-256 `5aa68de5dc156cc6602f4a05381a09885a7da48dfb9583584a7574e65bd7b6f3` with the separate ZMachinery test client.

- DirtyLib accepted the rig and rejected a second owner. All 5,667 cab, contact and pose samples succeeded across 1,889 sampled ticks at the machinery site. Both haulers returned all six wheels at each sample.
- The player raised each hauler bed and repeated the first test after reload. All three commands raised the bed past 45 degrees. The other hauler kept its position, bed angle and spring rates. Both beds returned to level.
- The client added 2,000 kg to the trailer frame. Spring and damper totals matched 17,500 kg before loading, 19,500 kg under load and 17,500 kg after unloading. The front axle kept its share of the spring rate. Mean wheel load rose by about 19.5 kN in all three runs and returned to baseline. This test used simulated weight and left material transfer untested.
- The dozer reported blade contact while cutting and no contact after lifting. The cab reader saw Float both on and off.
- After reload the hauler handles changed from 7168 and 8193 to 13312 and 14337. DirtyLib rejected both a cab read and a clear request on handle 7168. The timing counters recorded 18,165 machine steps and 598 payload calls across the session.

The `machinery-physics-v1` gameplay check passed for these vehicles. UpdateAnalyzer's combined machinery check still needs both model pose contracts.

### Physics diagnostics candidate on December 15

The 27397682 candidate declares `physics-diagnostics-v1`. The [core test](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/tests/core_27397682.cpp) checks the wheel layout against the read-only game image and rejects a change at each of seven instruction sites. A failed wheel check leaves other site services alone.

The [vehicle fixture](tests/vehicle_instances.cpp) checks the exported diagnostics table with two vehicles, a rotated second body, an airborne wheel, bad data, stale handles and the older 27267753 layout. The [timing fixture](tests/diagnostics.cpp) checks the bounded percentiles and rolling estimate. These tests use local data.

The player reported that all in-game checks passed on ZIP SHA-256 `2f094c7c29e60228f8c2a3601035793c1bfd17e84195f7770fbbd73c89b87aec`. The test copy ran DLL SHA-256 `c4c385d52a1dccfcd81e52853ae4dbc4fd43c575bcbd676947ebef56a4a4e9fc` with the separate read-only ZDiagnostics client.

- Run 43788 recorded all six hauler wheels and all four loader wheels at 932 sampled ticks across two visits to the same site. All 9,320 reads succeeded. The client compared 1,010 of those reads with the contact, hub, owner and body pose APIs at the same tick. All 1,010 agreed.
- Every wheel rolled in both directions. Loads and hub heights changed during the drive. The supporting bodies matched the axle definitions. The ratio of damping to stiffness matched the frequency and damping settings on all five axles.
- After reload, the hauler handle changed from 1024 to 3072 and the loader handle from 2049 to 4097. DirtyLib rejected the old hauler handle. The loader drove forward and in reverse again.
- All five timing queries worked. This read-only test ran no timed provider calls, so the local tests still supply the timing evidence.

The wheel diagnostics gameplay check passed for these two format 2 vehicles. UpdateAnalyzer also requires machinery physics and both model pose contracts for its combined machinery check. That check remains open.

### Vehicle instances candidate on December 15

The new 27397682 manifest declares `vehicle-instances-v1`. This is a separate build from the ZIP above. The [vehicle fixture](tests/vehicle_instances.cpp) tests a blank placement class, duplicate and conflicting registry entries, twin controls, ownership, seat exit, loss of focus, tool links, invalid parents and stale handles. The [core fixture](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/tests/core_27397682.cpp) checks the tool layout against the game and rejects changed instructions.

The player tested ZIP SHA-256 `e2333a3ca7e6d4531457da9038f24c6d9e9690048fefdbaca9f755f99dd25382` with the separate ZInstances test client. UpdateAnalyzer accepted the gameplay evidence for `instances` on this ZIP. The release as a whole remains unverified.

- Two directly placed `control_r1` haulers reported separate handles, matching seats, poses and wheel data. The first two Right Ctrl drives moved them 7.954 m and 8.055 m. Across six drives, including two on the imported hauler, the other copy moved 0.000 m at the logged precision. DirtyLib rejected a rival owner's writes and clears. All six releases succeeded.
- The player confirmed seat changes, release and focus behavior. The log shows focus changes after release. Only the fixture directly checks focus loss with an active override.
- DirtyLib reported both directions of the link between the delivered loader (slot 12) and stock bucket (13). The player used the stock loader (0) and swapped its original bucket (1) for the format 2 bucket (15). DirtyLib reported the new link in both directions. Dirt Town recorded the replacement attached at tick 19215, detached at 19765 and pinned again afterward. The client tracked the delivered pair continuously. It did not sample the stock pair during detachment.
- On `live`, Right Ctrl drove `sample_r1` before and after a site reload. The old handle failed and the seat reported a new one. The player reported that normal driving, range selection and exit still failed. The 25 vehicle files matched the startup hauler byte for byte. Only IDs differed in the manifest. This run used an accepted revision at startup. It did not test importing a new item mid-session or verify its preview.

### Cab controls after import on 27397682

A separate test build now refreshes the game's controls after a batch of imports. A read-only test client checked the game's control list and key assignments at the main menu.

- Before the fix the startup hauler had seven actions and the imported hauler had no entry. After the fix both the restored revision and a new import matched the startup hauler on all seven actions (throttle, steer, brake, park, tip, outlet and attach).
- The test profile kept T/G for throttle on the restored hauler and B for brake on the startup hauler after another import. The loader kept its keys and the player bindings file kept its hash.
- The core test checks that unsaved edits delay the refresh and that one batch triggers one refresh. A player still needs to check driving, range selection and F to exit on the saved site.

### Build and check the staging3 package

From the DirtyLib source folder, run `python package_release.py --station-27397682 --game "<game folder>"`. Supply `--loader "<path to version.dll>"` if the reviewed loader is absent from DirtyTools and the game. The packager checks the loader hash, both profile hashes, a clean `Build.cmd --check-core` build against the game files, 24 exports and the ZIP contents. This target skips the standalone adapter test and the older fixture suite.

Run `python tests/release_27397682.py "<new ZIP>" "<game folder>" --previous "<prior DirtyLib ZIP>"` on trusted local packages. This checks clean and repeat installs, upgrades, backups, rollback and refusal of wrong inputs. Add `--hauler "<official articulated_hauler folder>"` only for three isolated game launches. They check startup, live registration, rejected submissions, replay without the inbox and recovery from missing and edited working files. They do not open a saved site.

## 27314317 Native Simulation SDK

The [SDK](sdk/SIMULATION.md) is an optional ABI-1 extension. The existing native post-springs service stays unavailable on this build. Build.cmd checks route selection, conflicts, price preservation, simultaneous owners, wrong builds, stale handles, wheel storage, body transforms, all-or-nothing terrain reads, independent controls and the compiled example. The Python profile tests cover both invalid configurations rejected by the game and optional LVSR, DT10 and XL Loader fixtures.

On 12 December 2026 the isolated scripted soil bench used the new publish API on revision 4b79ec0bbdee. Five courses produced eight drives. The two station orders used the same six-wheel profile inputs. The hooklift-family order lowered a 738 mm loose crest by 119.62 mm and a packed crest by 24.88 mm. The format-2 order left the four crest cells unchanged. The LVSR still stopped. All eight drives reproduced the earlier traces within the regression tolerances. Rebuild and run `python MachineryTestSite/soil/investigation/shared/sdk_regression.py` from the project root. The bench verifies the private reader, station application and the underlying hub reader in a temporary instrumented copy. Public handles, surface batches and controller lifecycle were checked in fixtures. A player-driven solo site, cargo, coexistence after save/reload and the exact small-ridge contact remain open.

## 27314317 live import candidate

For fleet revision 2, run `python DirtyLib/tests/fleet_installer.py "<game folder>"` for disabled drops, invalid content, competing owners, pack checks, repeat install and newer runtime handling. Run `python DirtyLib/tests/live_drop.py "<game folder>" --xl` to require a restart during live installation, then check the upgraded startup item with both old inbox and accepted files. The legacy ID needs a board row for spawn and a shipment, with only R2 offered. Scripted driving and physical controls require separate checks.

Use `python DirtyLib/tests/station_27314317.py "<game folder>" --six-clients` for a partial upgrade and coexistence test with DirtyTools, excluding DL50 and DA45S. Full release verification still requires the complete fleet candidate.

The isolated [two-revision run](tests/live_drop.py) started with no Yard IDs or resources. Each imported revision acquired exactly one native item, board row, offer and shipment. The first machine retained its definition after the second arrived. The native factory ordered A, B and A and restored both placement keys separately. A malformed package and a rival owner left no rows. The relaunch used the retained packages with the inbox removed. The second revision drove 12.52 m forward and 12.54 m in reverse on the native test floor and passed lift, hold, dump, curl, lowering, braking and steering. These checks use the game factory and a test world. Paid purchases and actual site save files were outside this test.

Build.cmd also runs station allocation, replacement, late import, native family ownership and staging API fixtures. See [service scope](sdk/CAPABILITIES.md) for the distinction between native and synthetic evidence. The current fleet gate needs a fresh full-fleet test, including the MJ DL50 and DA45S inputs and the outstanding solo site passes. Earlier fleet results below apply to their original packages.

## Steam staging2 27314317 (4b79ec0bbdee)

Build with `Build.cmd`, then run `python DirtyLib/package_release.py --station-27345207` from the repository root for staging2 build 27345207. Use `--station-27314317` for the prior staging package. The 27345207 station edition enables native dozer/hauler/compactor/hooklift readers and drops in [the build manifest](https://github.com/Darkwiiyou/DirtyMods/blob/e334daaf4ef8d5de72945a121a69acb9d598fd94/DirtyLib/compatibility-27345207.json); running gear and large-loader bucket helpers remain pending on that build.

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
