# Add a vehicle while Dirt Town is running

This experimental service targets the game and pack pairs in the 27397682 and 27314317 manifests. On 27397682 use a lowercase ID starting with a letter and at most 32 characters including the revision suffix. Install DirtyLib once with the game closed. The included version.dll loader and DirtyLib are sufficient. The game imports the format-2 definition, model and optional Luau script. No client DLL, DirtyTools, Python, editor, analyzer or background service is required to play.

On 27397682 DirtyLib asks Dirt Town to refresh cab controls after it adds vehicles, including when it restores accepted revisions at startup. The game applies defaults and any keys you saved for that item ID. Save or discard pending key changes to let the refresh run. Check the new vehicle in Controls before entering it.

## Versioned saves on 27397682

`versioned-save-v1` keeps each accepted drop under its original item ID. Dirt Town writes the site, including the item IDs for station deliveries, machine names, tools and trailer links. DirtyLib does not edit site files, change an existing purchase to a new revision or replace a missing item with a stock one.

Back up both folders under `mods/DirtyLib` with the site.

* `revisions/<id>` holds the working files.
* `saved-revisions/<id>` holds a second copy under `package` and a list of file names and SHA-256 hashes in `sha256.txt`. Allow space for one extra copy per accepted revision. Keep both folders private and use trusted packages.

DirtyLib records the first version it can publish. For an older install it starts with the working files on the first successful replay. Check those files before upgrading. It cannot detect changes that predate that first record.

On restart DirtyLib checks the saved IDs before the inbox. If the working files differ or go missing, DirtyLib loads the verified copy directly. It leaves the changed files in place and logs the recovery. Removing a working folder alone will still let the game load that revision.

Check `DIRTY_SERVICE_VERSIONED_SAVE` after the station starts. Wait for `READY`, then check each required ID with `DirtyLib_DropStatusV1`. Require `DIRTY_DROP_PUBLISHED`, the right owner and the right revision. The service checks the installed library. It cannot list the IDs a particular site needs or block the game's Load button.

If the list is unreadable, neither copy matches or another mod claims the ID, check `DirtyLib.log`. Close the game, restore the original folders from backup and restart before opening the site. Keep the original save. Use a new revision ID to change a vehicle. Retain both revisions to go back to an older site.

## Install XL Front Loader R2

Close Dirt Town and run the XL release's Install.cmd. On 27314317 the game resolves custom cab bindings at startup. A live XL R2 appeared in the station and passed scripted driving checks but all five bindings were unknown. A player could enter and could not exit normally. Use the startup profile for seated vehicles. Leave the inbox and accepted revisions intact when upgrading.

On fleet revision 2, a recognized XL or LVSR startup profile takes precedence over the same drop ID. The station keeps the original board entries and shipments for saved placements. When the current startup profile is present, automatic offers for `xl_loader`, `xl_loader_r1` and `lvsr_test_r1` are omitted in favor of `xl_loader_r2` and `lvsr_road_r2`. A startup-owned item does not receive a live publication receipt. Independent drops keep their own listings.

The examples below test import and placement on disposable sites. On 27314317 avoid entering a live-only machine. Publication alone cannot confirm working cab controls.

## Try the two examples

1. Start Dirt Town on a disposable solo site or at the menu. Keep the Forward Station closed and turn off temporary Free mode.
2. Extract the example ZIP outside the game. Move the complete **yard_r3** folder into **mods/DirtyLib/drops**. Wait for “Published definition, board, offer and shipment” in **mods/DirtyLib/DirtyLib.log**. Reopen the station and look for Yard 3 at 83,000.
3. Close the station. Leave the first machine in place. Move **yard_r4** into the same inbox and look for Yard 4 at 84,000. Both examples use the project XL Front Loader with separate model paths and slightly different chassis masses. They share its driving and bucket controls.
4. Keep **mods/DirtyLib/revisions** with any sites that use these vehicles. This private directory holds the accepted packages across launches. Removing the submitted inbox folder leaves the accepted copy intact. On 27397682 also keep and back up **mods/DirtyLib/saved-revisions**. Restore missing content before reopening a dependent site.

Use only trusted vehicle packages. The game executes their vehicle scripts. The inbox is shared by this game installation. Multiplayer synchronization, changing an occupied or parked machine, and client DLL reloading are unsupported. Set `VehicleDrops=0` under `[DirtyLib]` in DirtyLib.ini before launch to disable import and replay. Keep it enabled when loading a dependent site.

## Author a drop

For chassis collision, set [`hull = true` on the supporting bodies](SIMULATION_PROFILES.md#chassis-collision-and-soil-contact) in the machine file before submitting a new revision. Check the staged `vehicle` directory with `simulation_profile.py`. Keep previously accepted content intact, including older Yard examples.

```text
mods/DirtyLib/drops/yard_r3/
    ready.ini
    vehicle/
        mod.toml
        machine.toml
        yard_r3.mesh
        ... other referenced files
```

Write the folder outside the inbox, then move it in. If copying files individually, copy **ready.ini last**. Remove the folder before adding that marker to cancel. The service checks roughly once a second. Opening a large package can pause the game thread during native import.

```ini
[Vehicle]
Owner=Yard
Title=Yard 3
Revision=3
Price=83000
```

```toml
format = 2
id = "yard_r3"
name = "Yard 3"
version = 1

[[item]]
id = "yard_r3"
file = "machine.toml"
```

Use one seated format-2 machine per folder. Give the item and directory the same unique ID ending in `_r<positive revision>`. Use up to 64 lowercase letters, digits and underscores. Start with a letter or digit. Use a stable owner identifier and printable ASCII title up to 80 characters. Price and revision use at most nine decimal digits. The vehicle folder allows TOML, mesh, coarse, PNG, JPG, WAV and Luau files with lowercase extensions. Keep all resources inside the vehicle folder. The service limits a package to 256 entries, 128 MiB per file and 256 MiB total. Each process admits up to 32 attempts including replay and rejections. Fix a rejected submission offline and restart or submit a fresh revision. Existing IDs always keep their original content. An update uses a new ID and a new listing. An older purchase, order or save still refers to the original ID.

The [receipt API](dirtydrops.h) is exported as `DirtyLib_DropStatusV1`. Supply an item ID and initialize the output size. A zero return means no matching receipt or invalid input. A published receipt confirms the registered item, board, offer and shipment. The actual order, physical delivery, cab and save are separate checks. If a different definition takes over a published ID, the receipt requests a restart. A failed import leaves the previous revision listed. A rejected private copy may be retained under a hidden-name quarantine directory for diagnosis.

## Reproduce from source

From the repository root run `python DirtyLib/tests/live_drop.py "<matching game folder>"`. The runner builds a temporary readout DLL, installs the packaged runtime without DirtyTools, starts an isolated game, drops the two versions, checks native placement and restoration, drives the second version in a native test world, then relaunches without the inbox. It requires the local XLLoader release for the example content. Use `python DirtyLib/tests/live_drop.py --examples Releases/DirtyLib-Yard-Drops-27314317.zip` to regenerate the player examples.

The test world has a rigid floor. A paid shop purchase, Steam site entry, soil interaction, attachment and load retention, and two real save and reopen cycles remain release requirements.
