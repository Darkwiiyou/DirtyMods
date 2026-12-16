"""Inspect format-2 machine declarations. Python 3.11+, no game or DLL needed."""

import argparse
import json
import math
import tomllib
from pathlib import Path, PureWindowsPath

MAX_POINTS = 64  # DSIM_MAX_POINTS in dirtysimulation.h


def _require(ok, message):
    if not ok:
        raise ValueError(message)


def _name(value, where):
    _require(isinstance(value, str) and value.strip(), f"{where}: expected a name")
    return value


def _tables(rows, where):
    _require(
        isinstance(rows, list) and all(isinstance(r, dict) for r in rows),
        f"{where}: expected an array of tables",
    )
    return rows


def _index(rows, key, where):
    result = {}
    for i, row in enumerate(_tables(rows, where)):
        name = _name(row.get(key), f"{where}[{i}].{key}")
        _require(name not in result, f"{where}: duplicate {key} {name!r}")
        result[name] = row
    return result


def _ref(value, known, where):
    _name(value, where)
    _require(value in known, f"{where}: unknown reference {value!r}")
    return value


def _finite(v):
    try:
        return type(v) in (int, float) and math.isfinite(v)
    except OverflowError:
        return False


def _xyz(v, where):
    _require(
        isinstance(v, list) and len(v) == 3 and all(map(_finite, v)),
        f"{where}: expected three finite numbers",
    )
    return v


def _check_hull_scope(table, where, *, body=False):
    """Catch misplaced options, including keys following a nested TOML header."""
    _require(
        body or "hull" not in table,
        f"{where}.hull: put hull on the machine's [[body]] table",
    )
    for key, value in table.items():
        if isinstance(value, dict):
            _check_hull_scope(value, f"{where}.{key}")
        elif isinstance(value, list):
            for i, row in enumerate(value):
                if isinstance(row, dict):
                    _check_hull_scope(
                        row, f"{where}.{key}[{i}]", body=where == "machine" and key == "body"
                    )


def _body(name, body, index):
    label = f"body {name!r}"
    mass = body.get("mass")
    _require(_finite(mass) and mass > 0, f"{label}.mass: expected positive kg")
    cut = "cut" in body
    if cut:
        _require(isinstance(body["cut"], dict), f"{label}.cut: expected a table")
    hull = body.get("hull", False)
    _require(type(hull) is bool, f"{label}.hull: expected a boolean")
    if hull:
        _require(not cut, f"{label}.hull: incompatible with a cutter")
        bears = body.get("bears", False)
        _require(type(bears) is bool, f"{label}.bears: expected a boolean")
        _require(not bears, f"{label}.hull: incompatible with bears = true")
        _require("ground" not in body, f"{label}: put ground on each shape")
    ground, grains, probes = [], [], []
    shapes = _tables(body.get("shape", []), f"{label}.shape")
    for i, shape in enumerate(shapes):
        where = f"{label}.shape[{i}]"
        for key, default, active in (
            ("ground", True, ground),
            ("grains", False, grains),
        ):
            flag = shape.get(key, default)
            _require(type(flag) is bool, f"{where}.{key}: expected a boolean")
            if flag:
                active.append(i)
        if "box" not in shape:
            continue
        half = _xyz(shape["box"], f"{where}.box")
        _require(min(half) > 0, f"{where}: expected positive box half extents")
        x, y, z = _xyz(shape.get("at", [0, 0, 0]), f"{where}.at")
        rotation = _xyz(shape.get("rot_deg", [0, 0, 0]), f"{where}.rot_deg")
        # Unknown shape modifiers may define a rotation or a different datum.
        if (
            cut
            or not shape.get("ground", True)
            or any(rotation)
            or shape.keys() - {"box", "at", "rot_deg", "ground", "grains"}
        ):
            continue
        for point, offset in (("center", 0), ("front", half[2]), ("rear", -half[2])):
            at = _xyz([x, y - half[1], z + offset], f"{where}.{point}")
            probes.append({"shape": i, "point": point, "at": at})
    if hull:
        _require(
            shapes and len(ground) == len(shapes),
            f"{label}.hull: requires shapes with ground enabled throughout",
        )
    _require(
        cut or len(ground) in (0, len(shapes)),
        f"{label}: ordinary shapes disagree on ground contact",
    )
    return {
        "name": name,
        "index": index,
        "mass_kg": mass,
        "shape_count": len(shapes),
        "hull": hull,
        "cut": cut,
        "ground_shapes": ground,
        "grain_shapes": grains,
        "probes": probes,
    }


def _joints(rows, bodies):
    children = set()
    successors = {b: set() for b in bodies}
    joints, channels = [], set()
    for name, row in rows.items():
        parent = _ref(row.get("parent"), bodies, f"joint {name}.parent")
        child = _ref(row.get("child"), bodies, f"joint {name}.child")
        _require(child != parent, f"joint {name}: self-reference")
        children.add(child)
        successors[parent].add(child)
        axes = _index(row.get("axes", []), "name", f"joint {name}.axes")
        for channel in [name, *(f"{name}.{axis}" for axis in axes)]:
            _require(channel not in channels, f"duplicate joint channel {channel!r}")
            channels.add(channel)
        joints.append(
            {"name": name, "parent": parent, "child": child, "axes": list(axes)}
        )
    roots = set(bodies) - children
    _require(len(roots) == 1, "expected one root body in the joint graph")
    root = roots.pop()
    pending, seen = [root], set()
    while pending:
        node = pending.pop()
        if node not in seen:
            seen.add(node)
            pending.extend(successors[node])
    _require(len(seen) == len(bodies), "disconnected joint graph")
    return root, joints, channels


def inspect_machine(spec):
    """Inspect one decoded machine TOML. Indexes are zero-based declaration order."""
    _require(isinstance(spec, dict), "expected a machine table")
    _check_hull_scope(spec, "machine")

    def named(key):
        return _index(spec.get(key, []), "name", key)

    body_defs = named("body")
    bodies = {n: _body(n, b, i) for i, (n, b) in enumerate(body_defs.items())}
    root, joints, channels = _joints(named("joint"), bodies)

    def owner(row, where, default=None):
        name = _ref(row.get("body", default), bodies, f"{where}.body")
        return {"body": name, "body_index": bodies[name]["index"]}

    axles, pairs = named("axle"), named("track_pair")
    axle_rows, pair_rows = [], []
    for name, row in axles.items():
        ref = owner(row, f"axle {name}")
        _require(
            not bodies[ref["body"]]["cut"],
            f"axle {name}: a cutting body cannot own wheels",
        )
        axle_rows.append({"name": name, **ref})
    for name, row in pairs.items():
        count = row.get("stations")
        _require(
            type(count) is int and count > 0, f"track_pair {name}: invalid stations"
        )
        pair_rows.append(
            {
                "name": name,
                **owner(row, f"track_pair {name}", root),
                "inferred_owner": "body" not in row,
                "stations": count,
            }
        )

    drives = []
    engines, pumps, seats = named("engine"), named("pump"), named("seat")
    for key in ("bogie", "road_drive", "wheel_drive", "hydrostatic_drive"):
        for name, row in named(key).items():
            label = f"{key} {name}"
            item = {"kind": key, "name": name}
            if key != "bogie":
                item["engine"] = _ref(row.get("engine"), engines, f"{label}.engine")
            if key == "hydrostatic_drive":
                item["tracks"] = _ref(row.get("tracks"), pairs, f"{label}.tracks")
            else:
                refs = row.get("axles")
                _require(
                    isinstance(refs, list) and refs, f"{label}.axles: missing axles"
                )
                for ref in refs:
                    _ref(ref, axles, f"{label}.axles")
                _require(
                    len(refs) == len(set(refs)), f"{label}: duplicate axle reference"
                )
                item["axles"] = refs
            drives.append(item)

    for key, rows in (
        ("engine", engines),
        ("pump", pumps),
        ("ram", named("ram")),
        ("steer", named("steer")),
        ("roll_spring", named("roll_spring")),
    ):
        for name, row in rows.items():
            where = f"{key} {name}"
            for field, known in (
                ("seat", seats),
                ("engine", engines),
                ("pump", pumps),
                ("joint", channels),
                ("axle", axles),
                ("body", bodies),
            ):
                if field in row:
                    _ref(row[field], known, f"{where}.{field}")
    model = spec.get("model", {})
    _require(isinstance(model, dict), "expected a model table")
    tailgates = named("tailgate")
    for i, frame in enumerate(_tables(model.get("frames", []), "model.frames")):
        where = f"model.frames[{i}]"
        if "tailgate" in frame:
            _require("body" not in frame, f"{where}: choose a body or a tailgate")
            _ref(frame["tailgate"], tailgates, f"{where}.tailgate")
        else:
            owner(frame, where)

    attachments = []
    for kind in ("hitch", "recovery"):
        names = set()
        for i, row in enumerate(_tables(spec.get(kind, []), kind)):
            where = f"{kind}[{i}]"
            entry = {"kind": kind, **owner(row, where)}
            if "name" in row:
                name = _name(row["name"], where)
                _require(name not in names, f"{where}: duplicate name {name!r}")
                names.add(name)
                entry["name"] = name
            if "at" in row:
                entry["at"] = _xyz(row["at"], f"{where}.at")
            attachments.append(entry)
    return {
        "root": root,
        "hull_bodies": [name for name, body in bodies.items() if body["hull"]],
        "bodies": list(bodies.values()),
        "joints": joints,
        "axles": axle_rows,
        "track_pairs": pair_rows,
        "drives": drives,
        "attachments": attachments,
        "controls": list(named("control")),
        "seats": [{"name": n, **owner(s, f"seat {n}")} for n, s in seats.items()],
    }


def probe_batches(machine):
    """Yield body-local bottom probes for one inspected item in SDK-sized batches."""
    batch = []
    for body in machine["bodies"]:
        for probe in body["probes"]:
            batch.append({"body": body["index"], **probe})
            if len(batch) == MAX_POINTS:
                yield batch
                batch = []
    if batch:
        yield batch


def _load(path):
    try:
        return tomllib.loads(path.read_text(encoding="utf-8-sig"))
    except (ValueError, OSError) as exc:
        raise ValueError(f"{path}: {exc}") from exc


def inspect_profile(path):
    """Read a mod.toml file or profile directory and inspect every declared item."""
    path = Path(path)
    if path.is_dir():
        path = path / "mod.toml"
    mod = _load(path)
    _check_hull_scope(mod, "mod")
    _require(
        type(mod.get("format")) is int and mod["format"] == 2,
        f"{path}: expected format 2",
    )
    profile_id = _name(mod.get("id"), "mod.id")
    items = _index(mod.get("item", []), "id", "item")
    _require(items, f"{path}: missing item definitions")
    base = path.parent.resolve()
    entries = []
    for item, row in items.items():
        filename = _name(row.get("file"), f"item {item}.file")
        rel = PureWindowsPath(filename)
        _require(
            not rel.anchor and ".." not in rel.parts and ":" not in filename,
            f"item {item}: file must be relative to the profile",
        )
        source = base.joinpath(*rel.parts).resolve()
        _require(
            source.is_relative_to(base), f"item {item}: file escapes profile directory"
        )
        try:
            machine = inspect_machine(_load(source))
        except ValueError as exc:
            raise ValueError(f"item {item} ({filename}): {exc}") from exc
        entries.append({"id": item, "file": filename, **machine})
    return {"format": 2, "id": profile_id, "items": entries}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path", type=Path, help="Profile directory or mod.toml")
    parser.add_argument(
        "--machine", action="store_true", help="Read one machine definition directly"
    )
    args = parser.parse_args()
    try:
        result = (
            inspect_machine(_load(args.path))
            if args.machine
            else inspect_profile(args.path)
        )
        print(json.dumps(result, allow_nan=False, indent=2))
    except (ValueError, OSError) as exc:
        parser.exit(1, f"{exc}\n")


if __name__ == "__main__":
    main()
