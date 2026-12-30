# DirtyTools

Standalone native mod for Dirt Town on Windows x64. Supports Steam public 27535554 and staging5 27700264. See [installation instructions](../../README.md#install). Based on veilednet/DirtTownTrainer v1.2 (MIT). Dear ImGui and the native loader sources are included.

## On foot

In **F6 → Move → On foot**, adjust **Vehicle push strength** from 1× to 10× on solo sites. **Attribute Preset** applies to all visible sliders. Normal resets to 1×, Super sets 3×, and Max uses each slider’s upper limit. Custom combinations leave the preset buttons unselected.

## Build and test

Press F6 to open DirtyTools. Earthworks is the first tab, to the left of Money. It contains the terrain brushes without the loose material volume calculator. The Shop page provides live shop controls and the catalogue selector for the next startup. See the [27700264 verification record](tests/staging-27700264.md) and [build instructions](../../BUILDING.md).

For a source build, generate the three shop profiles with `python tools/prepare_shop.py "<game>/data.pack" build/catalogues`. Install the catalogues directory beside the mod DLL. The release package includes these profiles. Catalogue generation checks both the game's shop and shipment files. Existing offers and paint settings are preserved.

Install Visual Studio 2022 with Desktop development with C++. From this directory run:

```powershell
.\build.bat
.\modloader\build.bat
.\tests\run.bat
```

With the game closed, place `build/DirtyTools.dll` under `mods/DirtyTools/` in the game directory. The bundled loader builds to `modloader/build/version.dll` and belongs beside `dirttown.exe`. If the matching loader is already installed, only the mod DLL needs updating. Start through Steam and press F6.

## Flight and terrain restoration



Press F3 on foot to fly. WASD accelerates smoothly, and the avatar turns toward horizontal travel. Looking up or down while pressing forward changes altitude. Space and Ctrl also control altitude. Let go to ease into a hover. Seated machines retain their Q/E heading controls.



Open Earthworks and select Restore. Scroll to resize, pause over the ground to preview, then click or drag. Green rises, amber lowers and blue changes layers. The faint white surface shows the old height. Keep the pointer over the terrain while pending blocks finish after release. Leaving the terrain, switching sites or losing focus cancels the queue.

**Last save** uses the active solo slot, including numbered saves. A save or autosave replaces the brush target. The brush reads at most 1 MiB per frame while selected and keeps up to 64 decoded blocks. A slot without a save and blocks omitted from a save use the site-start snapshot. If a required snapshot is missing or the save cannot be verified, the affected area stays unchanged. Multiplayer retains **Loaded base**, the game's mutable backing terrain.

The read-only decoder supports DIGSAVEG 38–41 with DIGOVRLY 36, up to 256 MiB with the ground header in the first MiB. It checks the grid and matches material names to the active site before applying terrain. It uses Mark Adler's [puff from zlib 1.3.1](https://github.com/madler/zlib/tree/v1.3.1/contrib/puff) with its [original notice](third_party/puff/puff.h). No save data is written or packaged.

**Original site** restores older excavations from a snapshot taken as the site loads, before the game applies saved changes. The snapshot lives in RAM until site exit (about 308 MiB for Valley, capped at 512 MiB or one quarter of available physical memory, whichever is less). The tool shows **Original site (cached)** when available. If the game skips the loading checkpoint or lacks memory, **Original site (slow)** uses the game generator and can pause on each new block. Both modes skip columns covered by upper terrain, preserve unchanged soil profiles and verify changed columns and material totals. Loose grains may settle again after a pass.



## Controls

The tabs are Earthworks, Money, Move, Vehicle, Game and Creative. Game holds Weather, Sky and Blasting. Vehicle holds Machines. Creative merges tree counts and fallen-tree cleanup into Trees, and rock selection and editing into Boulders. Both categories have a Destroy brush for solo players and hosts. See [Creative controls](../../README.md#creative).



| Action | Control |

| --- | --- |

| Open or close DirtyTools | F6 |

| Toggle cursor and freelook | Tilde/backtick |

| Use the other mouse mode until release | Hold right mouse |

| Deselect a tool or close the main menu | Esc |

| Toggle flight on foot or in your vehicle | F3 |

| Fly | WASD to move, Space to rise, Ctrl to descend, Shift for boost |

| Teleport to the ground under the crosshair | F2 |

| Jump forward | F4 |

| Undo the last teleport | Move > Teleport > Back |

| Relocate by map | Move > Teleport |

| Deposit or excavate material | Earthworks tab |



Open **Earthworks**, click a brush button, then choose a material button. Selecting a brush starts its mouse tool. Brush buttons have simple icons and fit their labels. Material buttons use rough material colors. Both rows wrap. All appears as a material for Excavate and as a From material for Replace. A ring follows the cursor over the ground. Scroll to resize the footprint. The main menu and its tool controls stay open. Clicks and drags on the menu do not use the ground tool. Press Esc to deselect the tool. F6 closes the menu. You can move while the menu is open. Text entry and key assignment keep their keys. The freelook hint sits at the bottom of the window. Tilde/backtick toggles the cursor and freelook. Hold right mouse to swap modes until release. Saved key choices carry over. Move > Teleport contains the map in place of Coordinates and Saved spots. Shift-click on the map adds or removes a waypoint. Existing saved spots remain as map markers.



During freelook, the tool cursor stays at its screen point while the camera turns. You can still click, hold or scroll to use the selected tool. Returning to cursor mode restores the pointer to that point. A press or drag that starts on the menu cannot use the tool when you switch modes.

A translucent blue footprint marks the projected ground landing area. Gold guides connect the release height to the footprint edge. The preview follows terrain and shows where the stream is aimed. A machine can intercept the stream and loose grains can roll outside the footprint.



For a blend, enable **Mix two materials** in Rain, pick the second material, and set its percentage by loose volume. The remainder comes from the primary material. The rate and per-hold limit apply to the combined mass. For example, select gravel first, sand second, and 25% for three parts gravel to one part sand.



**Rain** releases loose grains from 1 to 40 metres above the terrain. Hold the left mouse button and move the cursor to sweep the stream. Releasing the button stops emission. Grains already in the air stay in the simulation. The counter shows the mass accepted by the game, in whole grains, using stock bulk densities. The stream stops if the pool refuses a grain. Actual flow also depends on frame rate and the portion of the footprint inside the site. Each site supplies its own list of supported grain materials. DirtyTools now allows 32,768 grain attempts per frame instead of 128. The status names the DirtyTools frame budget or a refused game emission when either stops the requested flow. This raises the mod budget 256 times; it does not change the game's grain pool.



All nine brushes work while the left button stays down, even if the cursor stays still. Pile, Circle, Excavate, Rain, Spread, Flatten and Grade use **Density**, measured as tons/s for the circle at a 1 m radius. Total tons/s equals density times radius squared. For example, density 2.0 gives 2 t/s at 1 m and 8 t/s at 2 m. The slider spans 1/2x to 2x the density at the start of each drag, rounds to one decimal and returns to centre on release. The new density stays set. The small number box also uses one decimal, with - and + on the right. **Optional tons per hold** stays at the bottom of the options, with -1 for no limit. A positive value caps total mass per hold. Restore and Replace have no density or hold-limit controls and apply their full effect while held. Selected buttons use the menu's red underline. Circle has a solid circle icon and Rain has a cloud. Active status tags sit below the page in the footer. **Pick ground** samples exposed terrain without painting; Replace uses it for From material. Paint with a fresh hold after picking.



**Pile** concentrates material near the centre. **Circle** adds a uniform thickness over eligible ground, following the existing contour. **Excavate** removes the selected material where it is exposed, in proportion to its existing depth. The panel reports mass verified from the changed column thicknesses and staging's stock bulk density. For example, 18 t of gravel corresponds to 10 m³. Settlement, compaction and other mods that change density can affect in-game measurements.

**Spread** pushes exposed terrain away from the cursor within the brush circle. Choose one material or **All**. It keeps each material's volume and moves only exposed layers. Density controls the mass moved, counted once. It leaves moving loose grains alone.

**Flatten** holds the ground height at the cursor when you start each hold. It cuts high spots and fills low spots with the selected material. Dragging keeps that height. Release and start another hold to pick a new height.

**Grade** cuts and fills to the game's live road or pad surface for grade sticks. The **Grade sticks** section lists colors with placed sticks. **Closest** follows the color of the nearest stick to the cursor and updates as you move. A selected color without a valid surface makes no edits. Filling uses the chosen material. Spread, Flatten and Grade share the density and optional hold limit. Flatten and Grade count both cut and fill mass. These brushes preserve bedrock and skip blocks with caves or overhangs.



The brush covers 1–16 m in radius. It skips blocks with overhangs and preserves buried layers. Deposits above 256 m in one step stop before editing; the prior bound was 8 m. Excavation stops cutting when it reaches bedrock or a different material. A session or verification failure during an edit can leave a partial stroke; read the reported amount before attempting another. Terrain changes can persist in the site's save.




[Trainer source](https://github.com/veilednet/DirtTownTrainer/tree/fca9fc9a8c37ce532bc04375323e5350a522795b) · [Dear ImGui source](https://github.com/ocornut/imgui/tree/5635ee045a44345c42ab906d341018a3123568a6)

