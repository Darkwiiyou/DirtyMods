"""Offline checks for sdk/simulation_profile.py. Run as a script with Python 3.11+."""

import importlib.util
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

LIB = Path(__file__).resolve().parents[1]
SDK = LIB / "sdk/simulation_profile.py"
spec = importlib.util.spec_from_file_location("dirty_profile", SDK)
profile = importlib.util.module_from_spec(spec)
spec.loader.exec_module(profile)

BODY = """[[body]]
name = "base"
mass = 4000
shape = [{at=[1,2,3], box=[1,0.5,2]}, {box=[1,1,1], rot_deg=[0,10,0]}]
"""
MOD = """format = 2
id = "lab"
[[item]]
id = "truck"
file = "defs/drive.toml"
"""


def layout():
    return {
        "body": [
            {
                "name": "tool",
                "mass": 80,
                "cut": {"sharpness": 0.1},
                "shape": [
                    {"box": [1, 1, 1], "grains": True},
                    {"box": [1, 1, 1], "ground": False},
                ],
            },
            {"name": "base", "mass": 4000, "shape": [{"box": [1, 1, 1]}]},
        ],
        "joint": [
            {
                "name": "arm",
                "parent": "base",
                "child": "tool",
                "axes": [{"name": "pitch"}],
            }
        ],
        "ram": [{"name": "lift", "joint": "arm.pitch"}],
        "track_pair": [{"name": "pair", "stations": 6}],
    }


class ProfileTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.folder = Path(temp.name)
        (self.folder / "defs").mkdir()
        self.definition = self.folder / "defs/drive.toml"
        self.definition.write_text(BODY, encoding="utf-8-sig")
        self.manifest = self.folder / "mod.toml"
        self.manifest.write_text(MOD, encoding="utf8")

    def test_model_tailgate_frame(self):
        spec = layout()
        spec["container"] = [{"name": "bed", "body": "base"}]
        spec["tailgate"] = [{"name": "door", "container": "bed"}]
        spec["model"] = {"frames": [{"body": "base"}, {"tailgate": "door"}]}
        self.assertEqual(profile.inspect_machine(spec)["root"], "base")
        for frame in ({"tailgate": "missing"}, {"body": "base", "tailgate": "door"}, {}):
            with self.subTest(frame=frame), self.assertRaisesRegex(ValueError, "model.frames"):
                spec["model"]["frames"][1] = frame
                profile.inspect_machine(spec)

    def test_multiple_items_and_bottom_points(self):
        self.manifest.write_text(
            MOD + MOD[MOD.index("[[item]]") :].replace("truck", "second"),
            encoding="utf8",
        )
        result = profile.inspect_profile(self.folder)
        self.assertEqual(result, profile.inspect_profile(self.manifest))
        self.assertEqual([r["id"] for r in result["items"]], ["truck", "second"])
        body = result["items"][0]["bodies"][0]
        self.assertEqual(result["items"][0]["hull_bodies"], [])
        self.assertIs(body["hull"], False)
        self.assertEqual(body["ground_shapes"], [0, 1])
        self.assertEqual(body["grain_shapes"], [])
        self.assertEqual(
            [r["at"] for r in body["probes"]], [[1, 1.5, 3], [1, 1.5, 5], [1, 1.5, 1]]
        )
        self.assertEqual({r["shape"] for r in body["probes"]}, {0})

    def test_hull_ownership_and_probe_independence(self):
        machine = layout()
        machine["body"].append(
            {"name": "carrier", "mass": 100, "shape": [{"box": [1, 1, 1], "ground": True}]}
        )
        machine["joint"].append({"name": "yaw", "parent": "base", "child": "carrier"})
        old = profile.inspect_machine(machine)
        machine["body"][0]["hull"] = False  # A cutter stays independent.
        machine["body"][1].update(hull=True, bears=False)
        machine["body"][2]["hull"] = True
        result = profile.inspect_machine(machine)
        self.assertEqual(result["hull_bodies"], ["base", "carrier"])
        self.assertEqual([b["hull"] for b in result["bodies"]], [False, True, True])
        self.assertEqual(list(profile.probe_batches(old)), list(profile.probe_batches(result)))
        machine["body"][1]["hull"] = False
        self.assertEqual(profile.inspect_machine(machine)["hull_bodies"], ["carrier"])

    def test_hull_rejects_incompatible_declarations(self):
        for change, reason in [
            ({"hull": 1}, "expected a boolean"),
            ({"hull": "true"}, "expected a boolean"),
            ({"cut": {"sharpness": 0.2}}, "cutter"),
            ({"bears": True}, "bears"),
            ({"bears": 0}, "expected a boolean"),
            ({"ground": False}, "ground on each shape"),
            ({"shape": []}, "ground enabled"),
            ({"shape": [{"ground": False}]}, "ground enabled"),
            ({"shape": [{"ground": True}, {"ground": False}]}, "ground enabled"),
        ]:
            with self.subTest(change=change):
                machine = layout()
                machine["body"][1]["hull"] = True
                machine["body"][1].update(change)
                with self.assertRaisesRegex(ValueError, reason):
                    profile.inspect_machine(machine)

    def test_hull_scope(self):
        for contents in [
            "hull = true\n" + BODY,
            BODY.replace("box=", "hull=true, box=", 1),
            BODY + "[body.cut]\nhull = true",
            BODY + "[wheels]\nhull = true",
        ]:
            self.definition.write_text(contents, encoding="utf8")
            with self.subTest(contents=contents), self.assertRaisesRegex(ValueError, "put hull"):
                profile.inspect_profile(self.folder)
        self.definition.write_text(BODY, encoding="utf8")
        self.manifest.write_text(MOD + "hull = true", encoding="utf8")
        with self.assertRaisesRegex(ValueError, "put hull"):
            profile.inspect_profile(self.folder)

    def test_attachment_and_owner_resolution(self):
        machine = layout()
        machine["recovery"] = [{"body": "tool", "at": [1, 0.5, 0]}]
        result = profile.inspect_machine(machine)
        self.assertEqual(result["attachments"][0]["body_index"], 0)
        self.assertEqual(result["track_pairs"][0]["body_index"], 1)
        self.assertTrue(result["track_pairs"][0]["inferred_owner"])
        self.assertFalse(result["bodies"][0]["probes"])
        machine["body"][1]["shape"][0]["ground"] = False
        machine["track_pair"][0]["body"] = "base"
        result = profile.inspect_machine(machine)
        self.assertFalse(result["track_pairs"][0]["inferred_owner"])
        self.assertFalse(result["bodies"][1]["probes"])

    def test_batch_limit(self):
        machine = layout()
        machine["body"][1]["shape"] *= 22
        batches = list(profile.probe_batches(profile.inspect_machine(machine)))
        self.assertEqual([len(batch) for batch in batches], [64, 2])
        self.assertEqual(
            batches[1][0], {"body": 1, "shape": 21, "point": "front", "at": [0, -1, 1]}
        )

    def test_invalid_input(self):
        for change, reason in [
            (lambda s: s["body"][0].pop("cut"), "disagree on ground"),
            (
                lambda s: s.update(axle=[{"body": "tool", "name": "drive"}]),
                "cannot own wheels",
            ),
            (lambda s: s["body"].append(s["body"][0]), "duplicate"),
            (lambda s: s["joint"][0].update(child="other"), "unknown reference"),
            (lambda s: s["joint"][0].update(child="base"), "self-reference"),
            (lambda s: s["ram"][0].update(joint="arm.typo"), "unknown reference"),
            (lambda s: s["track_pair"][0].update(body="none"), "unknown reference"),
            (lambda s: s.update(hitch=[{"body": "none"}]), "unknown reference"),
            (
                lambda s: s.update(bogie=[{"name": "bogie", "axles": ["a"]}]),
                "unknown reference",
            ),
            (lambda s: s["track_pair"][0].update(stations=True), "invalid stations"),
            (lambda s: s["body"][1]["shape"][0].update(ground=0), "expected a boolean"),
            (
                lambda s: s["body"][1]["shape"][0].update(box=[1, float("nan"), 1]),
                "finite",
            ),
        ]:
            with self.subTest(reason=reason):
                example = layout()
                change(example)
                with self.assertRaisesRegex(ValueError, reason):
                    profile.inspect_machine(example)

    def test_manifest_constraints(self):
        for contents in [
            MOD.replace("2", "1"),
            MOD + MOD[MOD.index("[[item]]") :],
            MOD.replace("defs/drive.toml", "../other.toml"),
            MOD.replace("defs/drive.toml", "C:/other.toml"),
        ]:
            self.manifest.write_text(contents, encoding="utf8")
            with self.assertRaises(ValueError):
                profile.inspect_profile(self.folder)

    def test_cli(self):
        self.definition.write_text(BODY + "hull = true\n", encoding="utf8")
        result = subprocess.run(
            [sys.executable, str(SDK), "--machine", str(self.definition)],
            cwd=self.folder,
            capture_output=True,
            text=True,
            check=True,
        )
        machine = json.loads(result.stdout)
        self.assertEqual(machine["root"], "base")
        self.assertEqual(machine["hull_bodies"], ["base"])
        self.assertEqual(machine["bodies"][0]["ground_shapes"], [0, 1])
        invalid = BODY.replace("box=", "hull=true, box=", 1)
        self.definition.write_text(invalid, encoding="utf8")
        failure = subprocess.run(
            [sys.executable, str(SDK), str(self.folder)],
            check=False, cwd=self.folder, capture_output=True, text=True,
        )
        self.assertEqual(failure.returncode, 1)
        self.assertIn("shape[0].hull", failure.stderr)
        self.assertFalse(failure.stdout)
        self.definition.write_text("[[body]]", encoding="utf8")
        failure = subprocess.run(
            [sys.executable, str(SDK), str(self.folder)],
            check=False,
            cwd=self.folder,
            capture_output=True,
            text=True,
        )
        self.assertEqual(failure.returncode, 1)
        self.assertIn("truck", failure.stderr)
        self.assertFalse(failure.stdout)


class FleetTest(unittest.TestCase):
    def item(self, location):
        folder = LIB.parent / location
        fleet = os.environ.get("DIRTY_TEST_FLEET")
        if location.startswith("LVSR/") and os.environ.get("DIRTY_TEST_LVSR"):
            folder = Path(os.environ["DIRTY_TEST_LVSR"])
        if fleet and location.startswith(("MJDT10/", "XLLoader/")):
            folder = Path(fleet) / location.split("/")[0]
        if not (folder / "mod.toml").exists():
            self.skipTest(f"optional local fixture {location} unavailable")
        return profile.inspect_profile(folder)["items"][0]

    def test_lvsr(self):
        item = self.item("LVSR/build/road/lvsr_road_r2/vehicle")
        self.assertEqual(
            [a["body"] for a in item["axles"]], ["front", "front", "rear", "rear"]
        )
        self.assertEqual(len(item["attachments"]), 5)
        self.assertAlmostEqual(item["bodies"][1]["probes"][1]["at"][1], 0.605)

    def test_dt10(self):
        item = self.item("MJDT10/vehicle/MJDT10")
        self.assertEqual(item["track_pairs"][0]["stations"], 8)
        blade = next(b for b in item["bodies"] if b["name"] == "blade")
        self.assertTrue(blade["cut"])
        self.assertLess(len(blade["ground_shapes"]), blade["shape_count"])

    def test_loader(self):
        item = self.item("XLLoader/vehicle/XLLoader")
        self.assertEqual([a["body"] for a in item["axles"]], ["chassis", "front"])
        self.assertEqual(item["joints"][0]["axes"], ["yaw", "roll"])
        self.assertEqual([b["name"] for b in item["bodies"] if b["cut"]], ["bucket"])


if __name__ == "__main__":
    unittest.main()
