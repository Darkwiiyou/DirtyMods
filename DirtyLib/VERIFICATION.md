# DirtyLib v1 verification

## Steam staging 27267753 (48a77946f76f)

The release adapter recognized the isolated Steam executable and attached the named machine control and DT10 draw callbacks. Its board contained both the stock dozer and the format-2 MJ DT10. The game decoded all four bodies at 60,856, 3,400, 2,800 and 3,200 kg. Its draw routine returned all 362 mesh primitive groups in each of seven passes. With synthetic drive speeds and body poses the renderer moved 116 nodes with both tracks running, 58 with one track running, and returned every node to its rest pose when the motion was reversed.

The x64 build passed catalogue, price, delivery, menu and named-lever tests. The grade, twin-instance vehicle and terrain fixtures passed, including transactional rollback and save rewind. Driving, grade hold and terrain edits in a loaded player site remain unverified.

The extracted DirtyLib source package built independently, and the released installers passed fresh and repeat installation and both real vehicle-client DLL load orders. The shared family service also loaded the two K1M specifications alongside MJ Walce. The [fleet record](https://github.com/Darkwiiyou/Dirt-Town-Modding/blob/main/docs/fleet-compatibility-27267753.md) covers shop prices, shipment IDs and gameplay checks.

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

1. In a Steam-launched site, close the Forward Station and open F10. Toggle the DT10 free offer, reopen the shop, then restore its price and repeat with the paver. Check the stock dozer and another offer retain their prices.
2. Buy and order each custom vehicle, then save, reload and order it again. Test with the stock catalogue first, then with DirtyTools free pricing.
3. Sit in the DT10, engage and release grade hold, switch seats and check the lower-left DirtyTools HUD. Open the mod menu from DirtyTools Game > Keys and check F10 rebinding.
4. If an offer stays missing, inspect mods/DirtyLib/DirtyLib.log for its board, delivery or catalogue status. An adapter-ready line only verifies the executable fingerprint and entry signatures.


## December 8 source and synchronization review

The installed Steam executable is now build 27236198 (SHA-256 180d7ec06ff178c2ae2adbf7dee3d6d5cfc2d6e60701e0561c5132ae6148423e). Against the saved 27212622 reference the analyzer found 45 changed, one added and one removed asset. There were zero matching live captures. This release supports 27212622 only.

* Automated on this review: rebuilt the four native DLLs and analyzer. The analyzer's 19 unit tests passed. Its developer acceptance passed in 44.32 s and its original five-capture historical regression passed. The six-package fleet build passed on the saved supported game files. The SDK example compiled with MSVC, the DT10 blade and rig sweeps passed, and the DirtyTools offline native routine/lookup checks passed.
* Controlled fixtures: station ownership, repeat registration after repricing, catalogue and delivery layout, named axes, seat filtering, grade expiry, DirtyTools restore and rocks, and HUD/key tests at three resolutions passed.
* Process integration: the real client DLLs registered queued offers in a non-game host without DirtyTools. A fresh installation, repeat installation and both load orders passed in 5.97 s. This process did not service native purchases.
* Staged game: the supported executable loaded the four rebuilt DLLs and DirtyLib logged the native adapter ready. The process exited before a playable site opened. This review has no new interactive shop, delivery, vehicle or save/reload evidence. The open checks above still apply to the supported build.
