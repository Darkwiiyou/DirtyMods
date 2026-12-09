# DirtyTools

Standalone native mod for Dirt Town on Windows x64, Steam staging. The current package supports 27267753 and 27236198. Based on veilednet/DirtTownTrainer v1.2 (MIT). Dear ImGui and the native loader sources are included.

## Build and test

Press Ctrl+F6 to open DirtyTools. World > Earthworks includes the brushes and loose-volume calculator. The Shop page provides live shop controls and the catalogue selector for the next startup. See the [27267753 verification record](tests/staging-27267753.md) for the checks and gameplay coverage.

For a source build, generate the three shop profiles with `python tools/prepare_shop.py "<game>/data.pack" build/catalogues`. Install the catalogues directory beside the mod DLL. The release package includes these profiles. Catalogue generation checks both the game's shop and shipment files. Existing offers and paint settings are preserved.

Install Visual Studio 2022 with Desktop development with C++. From this directory run:

```powershell
.\build.bat
.\modloader\build.bat
.\tests\run.bat
```

With the game closed, place `build/DirtyTools.dll` under `mods/DirtyTools/` in the game directory. The bundled loader builds to `modloader/build/version.dll` and belongs beside `dirttown.exe`. If the matching loader is already installed, only the mod DLL needs updating. Start through Steam and press Ctrl+F6.

## Flight and terrain restoration



Press F3 on foot to fly. WASD accelerates smoothly, and the avatar turns toward horizontal travel. Looking up or down while pressing forward changes altitude. Space and Ctrl also control altitude. Let go to ease into a hover. Seated machines retain their Q/E heading controls.



Open World > Earthworks > Restore and select Paint with mouse. Hold the left button and sweep across the affected ground. The wheel changes radius. Before clicking, aim at the terrain to see a translucent preview of each changed column at its restored height. Green rises, amber lowers, and blue marks a layer or column change at essentially the same height. The faint white overlay shows the current surface where the height will change. The toolbar counts affected columns. Restore copies the loaded site's underlying base columns, including elevation and material layers, into edited surface columns. It skips blocks containing caves or overhangs. A site whose base already incorporates changes can only be restored to that loaded base. Loose grains still in motion may settle again after a pass.



## Controls



| Action | Control |

| --- | --- |

| Open or close DirtyTools | Ctrl+F6 |

| Toggle flight on foot or in your vehicle | F3 |

| Fly | WASD to move, Space to rise, Ctrl to descend, Shift for boost |

| Teleport to the ground under the crosshair | F2 |

| Jump forward | F4 |

| Save a position or return | Move → Teleport |

| Relocate by map | World → Map |

| Deposit or excavate material | World tab, Earthworks page |



Open **World > Earthworks**, choose your brush and material, then click **Paint with mouse**. A ring follows the cursor over the ground. Scroll to resize the footprint. Right-click or choose **Back to settings** to change tools. Ctrl+F6 returns control to the game.



A translucent blue footprint marks the projected ground landing area. Gold guides connect the release height to the footprint edge. The preview follows terrain and shows where the stream is aimed. A machine can intercept the stream and loose grains can roll outside the footprint.



For a blend, enable **Mix two materials** in Rain, pick the second material, and set its percentage by loose volume. The remainder comes from the primary material. The rate and per-hold limit apply to the combined mass. For example, select gravel first, sand second, and 25% for three parts gravel to one part sand.



**Rain** releases loose grains from 1 to 40 metres above the terrain. Hold the left mouse button and move the cursor to sweep the stream. Set the rate in metric tonnes per second and the maximum tonnes per hold. Releasing the button stops emission. Grains already in the air stay in the simulation. The counter shows the mass accepted by the game, in whole grains, using stock bulk densities. The stream stops if the pool refuses a grain. Actual flow also depends on frame rate and the portion of the footprint inside the site. Each site supplies its own list of supported grain materials.



For **Pile**, **Spread**, or **Excavate**, click to stamp the selected tonnes once. Drag to stamp again once your cursor has moved at least one brush radius. The original **Pick ground under crosshair** and **Apply brush once** controls are also available for these three tools.



**Pile** concentrates material near the centre. **Spread** adds a uniform thickness over eligible ground, following the existing contour. **Excavate** removes the selected material where it is exposed, in proportion to its existing depth. The panel reports mass verified from the changed column thicknesses and staging's stock bulk density. For example, 18 t of gravel corresponds to 10 m³. Settlement, compaction and other mods that change density can affect in-game measurements.



The brush covers 1–16 m in radius. It skips blocks with overhangs and preserves buried layers. Oversized deposits and excavation requests that exceed the exposed supply stop before editing. A session or verification failure during an edit can leave a partial stroke; read the reported amount before attempting another. Terrain changes can persist in the site's save.




[Trainer source](https://github.com/veilednet/DirtTownTrainer/tree/fca9fc9a8c37ce532bc04375323e5350a522795b) · [Dear ImGui source](https://github.com/ocornut/imgui/tree/5635ee045a44345c42ab906d341018a3123568a6)

