# DirtyTools full runtime on Steam staging 27212622

## Build and verification

This is an installable gameplay test build. All 23 original feature modules are compiled into the DLL and the target selects the original in-game renderer, menu and feature tick path. The exact game executable has SHA-256 8c925a20d58b20dcbc3f771c275141bb1bd112b61261dfa49f98cb25d0f28d42.

| Check | Result |
| --- | --- |
| Real game executable in an isolated install | The native loader loaded DirtyTools.dll. The DLL logged full runtime selection and startup. The test did not reach a playable local site. |
| Build recognition and native entry checks | All 14 required routines matched. The build-specific station membership reader recognized the dynamic-registry interface. The previous staging binary also passed its production check. |
| Session and controls | The production acquisition loop found and released a reconstructed stack session. The camera reader recovered a captured eye, yaw, pitch and 55-degree field of view. The fixture covered walker 20, second-player walker 21 and a transition to dozer 41, as well as missing targets. |
| Scene | All 29 Valley roster slots and both Valley and Flower Hill map bounds passed. |
| Earthworks | The production brush regression passed mixed-rain accounting, material selection across a site change, and a captured Valley terrain block. The restore preview counted 208 changed columns. All 1,024 columns matched the original after restoration in the fixture. |
| Station profiles | All four modes, restoration to stock, another mod supplying a catalogue and an existing custom catalogue passed. |
| Installation | An isolated copy with the installed calculator/shop DLL and the expanded catalogue upgraded successfully. Its previous DLL was backed up byte for byte and its selected catalogue was retained. |

## Build-specific changes

The new profile supplies the scene frame and camera slot, local and controlled player indices, machine and ownership lists, walker pose and tuning, bike tuning, economy, weather, sky, trees, terrain and both material ledgers. Placement now uses the current game's own relocation operation. Independent native callers supply the local walker slot, aligned position, heading and optional final argument. The station uses its initialized list to answer whether an item exists and a separate operation for delivery eligibility.

The current scene layout was compared with the game's captured Valley session. The walker slot and active slot were both 20. The captured camera record held the reported field of view, the material and emission ledgers each held 16 doubles, the crew rates matched the stock table, and the bike record matched the stock mass, wheelbase, and both rider-retention limits. Captures of the other player and of Flower Hill come from different sessions.

## Live checks still open

A local Steam site with this DLL is required to verify the Ctrl+F6 overlay, flight on foot and seated, crosshair and map teleport, a terrain edit and ghost restore, falling mixed grains, vehicle and hydraulic tuning, station purchase and truck dispatch, economy, weather, speed, trees, drill controls, and save/reload. Passing the file, fixture and loader checks establishes no live result for those actions. Use a disposable local site for the first gameplay test.

## Reproduction

From the source directory, run build.bat with the Visual Studio C++ tools installed. Run tests/verify_game.bat and tests/scene_test.bat with the full path to dirttown.exe. Run tests/run.bat with the included tests/valley-ground-32x32.bin. In a loaded local game press Ctrl+F6. The loader writes mods/modloader.log alongside the game and the mod writes DirtyTools.log in the Windows temporary directory.

## Restore update

Restore update for staging 27212622

In World > Earthworks select Restore, then Paint with mouse. Aim at the colored preview. Left-click or tap Enter once. The toolbar keeps the Last stamp result under the brush instructions. A successful height edit reports the largest rise and cut in metres. A layer-only edit can change material with no visible change in height. The reference is the base terrain loaded for the current site.

The brush accepts a physical left-button press even when ImGui missed the press event, supports one-shot keyboard stamping, and skips individual columns that the simulation changed during the stroke. The toolbar and DirtyTools.log record rejected writes and readback failures.

Regression checks covered a colored preview, a physical click without a UI press event, delayed input, Enter, held drag, focus loss, a settling column, a rejected write and retention of the last stamp result. The captured Valley fixture restored 208 changed columns and matched all 1,024 original columns. These tests used copied terrain. The new input and write behavior has not been verified in your running save.

## Forward Station restart regression

The installed loader served the expanded-free shop.toml after restart. In staging build 27212622 the native parser compares the offer price with zero and skips insertion unless the price is positive. In an isolated copy of the game, its parser returned zero rows from both legacy zero-price profiles, 11 from the repaired free stock catalogue, and 21 from both the paid and free expanded catalogues. Applying the production runtime pricing function to each populated result retained the row count, zeroed every price, and restored every original price when disabled.

The installer migrated copies of the old active free and expanded-free catalogues, retained the previous files, preserved a custom active catalogue, and passed a second installation for all three cases. Live station rendering and purchasing with the repaired release still require a playable Steam session.
