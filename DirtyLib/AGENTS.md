# Dirt Town mod development

This root file combines the project workflow with the machinery instructions also distributed in component source packages. For an asset-only phase, review the editable model and its posed geometry before starting a playable implementation.

Work in the existing component under `Dirt-Town-Modding-Project`. Run `git status --short --branch` and inspect the component diff before editing. Other chats may own nearby changes. The usual deliverable is a working mod in the same project folder, installable with the player's existing command. Use the shared filesystem, terminal and isolated test copies for routine development.

## Find the owner

| Task | Entry point |
| --- | --- |
| Steam update, asset ID, config change or mod conflict | [Analyzer quick start](UpdateAnalyzer/QUICKSTART.md) and [reference, rebuild and regression instructions](UpdateAnalyzer/README.md). One read-only handoff covers the game and DirtyTools. Generic indexing also works without DirtyTools. |
| Shared shop, menu, settings or vehicle control | [DirtyLib SDK header](DirtyLib/sdk/dirtylib.h), [client lifecycle and examples](DirtyLib/DEVELOPING.md), [compatibility manifest](DirtyLib/compatibility.json) and [verification record](DirtyLib/VERIFICATION.md). Put reusable build-specific code in DirtyLib where the SDK supports the feature. Keep each mod's assets, behavior and registration in its own folder. |
| DirtyTools player features | [DirtyTools](DirtyTools/README.txt). Feature code lives in `DirtyTools/source/src/features/`. DirtyTools owns Creative, Restore and its own UI. TraxSite has [its own installer, controls and runtime](TraxSite/README.md) and should work on its own or alongside DirtyTools. |
| Vehicles, rollers or materials | [MJ DT10](MJDT10/README.md), [Native Asphalt](NativeAsphalt/README.md) and [MJ Walce](walce-work/README.md). Their current editions use DirtyLib. Check each installer for game-side DLLs and profile-side vehicle files. |
| New geometry, attachments or older archive profiles | [Asset Studio](AssetStudio/README.md) for editable assets. [Construction Suite release notes](ConstructionMods/RELEASE.md) describe an earlier build and profiles that replace stock equipment. Check the relevant component's `AGENTS.md` and the machinery section below for design work. |

## Build or port a mod

1. **Identify the player's job.** Define one observable result, such as buying a separate DT10, receiving it with the correct blade, then pushing a small pile with either wing. For a donor mod, inventory the supplied IDs, meshes, materials, configs and scripts before filling gaps. Record which parts are new, reused from stock, or missing. Tex's asphalt reference deliberately uses a hooklift and tipper. Preserve those choices and the mod's separate paving-truck identity. Keep the DT10 and stock dozer separately purchasable and playable in one save.
2. **Trace a real path on the target build.** Run the analyzer handoff after an update or against the unchanged game while developing. Read the EXE and pack fingerprints, warnings and next checks. Search the index in both directions. For DT10, trace offer → shipment → vehicle → model and blade. For asphalt, trace screener recipe → output → loose and packed settings → machine references. Record the provider, file and field for each link. A shared ID is a candidate until the consuming code or data confirms it. Use historical notes only for their exact fingerprint pair. Keep load order unknown unless verified. Promote a reference only after accepting that build. Regenerate changed mod inputs and rerun the handoff. Rebuild the analyzer for parser, indexing or embedded inventory changes.
3. **Choose the smallest end-to-end change.** Exercise one listing, delivery and working behavior before multiplying variants. Use the actual SDK contract. DirtyLib v1 can update a registered price with the station closed and show it when the station reopens in the same session. Its shared popup is a separate UI. Replacing DLLs, vehicle definitions, models or startup overrides requires a relaunch. Keep DirtyTools optional for clients that only need DirtyLib. On a Steam patch, review the shared adapter and manifest first, then check clients with their own hooks, scripts or overrides.
4. **Test the reported failure through the player's entry point.** Compare project payload and installed hashes when a fix is invisible. For a spawn crash, record the exact variant, build, logs or available dump, and whether failure occurred at listing, purchase, delivery or first physics tick. Reproduce on a disposable site where possible. A matching F8 capture describes that session. Missing optional evidence should leave the static handoff usable.
5. **Update the existing installer in place.** Build, refresh the payload it actually copies, and rebuild the release ZIP when the component ships one. For DirtyTools, run these from the root in order:

   ```powershell
   .\DirtyTools\source\build.bat
   .\DirtyTools\source\tests\run.bat
   python DirtyTools/package_release.py
   .\DirtyTools\Install.cmd -GameDirectory "<disposable copy of the matching game>"
   ```

   Run each step after the previous one succeeds. Start the upgrade test with the previously shipped payload, rerun the installer, and compare the installed DLL or assets with the new package. For profile-based clients, also use a disposable profile and check its vehicle files. Preserve existing purchases, settings and recognized upgrade backups. Give the player the existing installer path.

## Choose a check that would catch the bug

| Player report | Useful regression |
| --- | --- |
| The dozer gets stuck or misses dirt near the blade wings | Test low-range forward and reverse, starting over a small obstacle, and pushing piles at the center, both wings and just outside the blade. Compare the exported blade and track contacts. The [DT10 push bench](MJDT10/push_regression.py) covers rigid clumps. A loaded-site pass establishes cutting and slip in game soil. |
| A placement ghost points the wrong way | Compare both ghost ends to native object endpoints at several headings and sizes. Check picking, terrain clearance, hold-R rotation, confirm and cancel for new and existing objects. Mesh-local and physics-body axes can differ. |
| Restore drops frames or the HUD covers game controls | Sweep a large circle over intact terrain as well as damaged terrain. Measure hover separately from edit/drain work. Check rebinds, cursor focus and the lower-left tool HUD with the game's own menus open. |
| The shop is empty after restart or the wrong vehicle spawns | Check the board entry, offer and shipment, then purchase and deliver the specific variant alongside its stock peer. Reopen the station after a live change and relaunch for startup overrides. For rollers, continue through driving, vibration and compaction. For asphalt, produce, haul, discharge and compact the material. |

**Handoff.** Name the tested build, installer and checks run. Distinguish static inspection, fixture or physics simulation, an isolated native game run, and player-observed gameplay. State which purchase, seat, soil or save/reload checks remain. A user confirmation covers the action they tried. Keep game files, raw dumps, original donor archives, private save data and generated binaries out of Git. Use the [project input notes](README.md) to locate local prerequisites.

## Dirt Town machinery and attachments

Apply these instructions when creating or revising a vehicle, attachment, or moving construction asset in this project. Deliver editable source, a model that fits the game, and evidence for each operating claim.

### Establish the machine and its scale

1. Identify the machine in the image, its generation, and its attachment. If the request mentions a different model, record which one governs the design and why. State the equipment configuration behind every specification, including shoe width, bucket type, counterweight and ripper.
2. Use the manufacturer's dimensioned drawings and technical specifications for dimensions, operating mass, power, working angles and reach. Use side, front, rear and raised-implement views to locate joints and verify the silhouette. Related generations can explain a mechanism. Mark dimensions inferred from them or from a photograph as estimates. Keep reference links and page numbers with the source.
3. Inspect the installed target game's shop portraits, machine materials, stock mesh, controls and physics configuration. Compare with the closest stock machine and any existing heavy variant. Preserve the game's panel shapes, glazing, paint contrast and distribution of detail. Give the new machine its own resource and vehicle identity.
4. Pick one mechanical coordinate system and document it. In Asset Studio use metres, X across, Y up and +Z forward. Establish a ground plane and a longitudinal datum. Record track gauge, overall width, contact length, cab height and tool width before refining the mesh. Measure both the bare machine and the fitted attachment.
5. Maintain a calibration table with the reference, stock value, modeled value, measurement method and units. Compare like configurations. A body-only mass, an operating mass with fuel, bucket breakout force and track drawbar pull measure different things.

### Build the mechanism before adding detail

For reusable mechanisms, start with the versioned templates in [AssetStudio/mechanical](AssetStudio/mechanical/README.md). The [production cylinder benches](AssetStudio/machinery-tests/README.md) show how the editor, scripted build and native exporter share a calibrated part. Sweep the source and verify exported pin positions when changing its mounts or dimensions.

For a playable machine with independent instances or material edits, consult the DirtyLib [vehicle](DirtyLib/sdk/VEHICLES.md) and [terrain](DirtyLib/sdk/TERRAIN.md) SDKs. The [Machinery Test Range](MachineryTestSite/README.md) records duplicate-machine isolation, supply accounting and sampled compaction in a solo site.

1. Draw the side-view linkage as joint centers and rigid links. Give each joint an ID, axis and two owners. Define where each working load travels, starting at the cutting edge or tooth and ending at the chassis. Model the towers, ears, crossmembers and carrier sockets needed to complete that path.
2. Solve closed linkages using the connection constraints. Keep the chosen assembly branch continuous. Preserve center-to-center distance on each rigid link. Check for toggle points, direction reversal, impossible triangle closure and poor leverage through the intended motion. Use mirrored left and right assemblies when the reference shows them.
3. Place hydraulic barrel and rod eyes on their real mounting bodies. Both pieces retain their physical lengths. The rod slides into the gland with overlap at full extension and clearance at full retraction. Limit motion by available cylinder travel and stroke rate. Record assumed rates, shared flow behavior and leveling assistance. Check that extending the actuator produces the correct direction of tool movement.
4. Give fork plates, single eyes, pin retainers, hoses and structural webs their own lateral lanes. Check where each pin ends in front view. A pin must engage both ears and the supported member. Inspect the bucket pocket from inside so misplaced hardware, collision proxies or a linkage cannot obstruct the load.
5. For a parallel-link rear implement, model both chassis pivots, both carrier pivots, the actuator and the carrier. Trace the tooth-tip arc relative to ground, verify working depth and transport clearance, and keep the shank seated in its socket throughout travel.
6. For tracks, use the real running-gear layout. Locate the sprocket, idler, lower rollers, return rollers and both contact runs. Advance shoes by distance around the loop. Match wheel rotation to the belt on that side. Test forward travel, reverse, a pivot turn and a full wrap. Record pitch or tooth-engagement approximations.
7. Build the visual and collision geometry from the same datums. Preserve working voids such as bucket mouths. Use separate collider pieces where a single filled box would bridge a gap. Recheck colliders, operator position, tool contacts and hitch positions after every scale change.

### Tune controls and verify the result

- Choose and document a real operator control configuration. Match the direction of each axis, neutral response, hydraulic limits and braking. Map those actions to the game's keyboard and controller conventions. Test simultaneous lift and curl, release to hold, reversal, loaded travel and focus loss.
- Use the correct real power and operating mass as references. Record the game's own caps and the assumptions used for traction and hydraulic response. Check what actually changes when the machine carries a load.
- Run a sweep across the available degrees of freedom. Cover intermediate combinations, transitions, ground-limited commands and both directions of travel. Check pin closure, rigid lengths, rod overlap, actual mesh crossings and collision volumes. Distinguish a designed bearing or weld from an unintended intersection. Document excluded contact pairs.
- Measure the exported or posed geometry. For loading, measure the lowest tooth at the rated dump angle as well as the hinge height. For a ripper, measure the lowest wear tip. For running gear, inspect the bottom run, both returns and the gap under the fenders. Compare each result with the reference using a stated tolerance appropriate to the evidence.
- **When a check fails, capture the pose and part names. Correct the geometry, pivot, control law or collider that caused it. Rebuild and rerun the failing pose and the complete regression sweep.** Keep the case as a regression. Changing the camera or excluding a crossing needs an independent mechanical justification.
- Inspect the actual editor viewport at working scale. Capture the complete machine, the front assembly under load or at full dump, the rear linkage at depth, and the running gear. Use a second angle or a section view for occluded parts. Use the shipping pose solver for the screenshots. Keep full-resolution captures with the release.
- Verify each requested operation through its normal entry point. A controllable preview establishes preview behavior. For a seated vehicle, verify delivery, seat controls, work against the target material, coexistence with stock machines and save/reload in a local site. For radio-controlled equipment such as TraxSite, exercise placement, radio control, parking and reload. Report exactly which operations ran.

### Review a fleet asset at three distances

1. Start from the last shipped editor capture, the intended job, a stock peer and the closest documented real configuration. Name the specific visual or mechanical fault you are trying to correct. Use the same pose, camera direction and scale for the after shot. Include a second view that exposes the least visible working connection. Keep intentional differences between donor machines and purpose-built machines in the notes.
2. At shop-thumbnail size, check silhouette, stance, track or tire contact, cab placement and which end does the work. At operating distance, trace the operator's sightline and the tool, material or towing path. At close range, trace the force into a supported member. Use material changes, panel breaks, recesses and glazing reveals where the reference shows them. Spend the available geometry on features that survive the game's lighting and explain how the machine works.
3. Give functional details two ends. Trace each ram through its pin seats, each hose from a port to its destination with slack at the far pose, each tie-down over the cargo to its two deck anchors, and each belt to its pulleys, bearings and return path. On cabs, model how the operator reaches the door and sees the tool. Model the latch keeper on the opposite side of the opening and connect hinges to both leaves. Record any decorative or approximate motion.
4. For hoppers, buckets, forms and material carriers, inspect the empty opening, the loaded state and the exit direction. Probe the usable interior against the actual exported colliders. Verify the material can reach the receiving opening at the modeled elevation. For material variants, keep a known quantity or footprint and show the physical cues that distinguish fresh, compacted, cured and broken states under the same lighting.
5. Test the equipment with its mating asset using a common ground plane. Measure the signed distance between the lowest dumping tooth and the receiving rail, both drawheads at coupled spacing, or the lip of a transfer chute and the receiving belt as applicable. Check straight and turned configurations where travel changes the fit. State the load, pose, tolerance and tested domain next to the result. Explain differences between reference dimensions and exported contact geometry.
6. After editing a shared part, regenerate every dependent state, attachment, mesh, collider and editor capture. Prove the pose IDs can coexist in one export directory. Give the user one obvious assembled project to open. Inspect the extracted release with its bundled editor, then report the visible defect corrected, the measured result and the remaining physical or gameplay limits. Keep independently authored equipment additive.

### Deliver and hand off

Keep named editable parts, attachment variants, rig source, collision exports, tests and reference notes together in the project. Include units, build compatibility, reproduction instructions and an operator control card. Ship the root AGENTS.md in the source distribution. In the handoff, identify measured results, tuning choices, known physical approximations and the specific live checks still outstanding.
