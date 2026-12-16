"""Verify trusted local staging packages without starting Dirt Town or changing Steam."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parent
RELEASES = ROOT / "Releases"
TEMP = ROOT.parent / "temp"
LIB = ROOT / "DirtyLib"
LOADER = "daa42c92a4122c9667e5117c0fef137f86ee0aa7651a2917e5440ff536992baa"


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def run(folder, *command):
    subprocess.run(command, cwd=folder, stdin=subprocess.DEVNULL, check=True)


def inspect_zip(archive, name, folder):
    with ZipFile(archive) as z:
        require(len(set(z.namelist())) == len(z.namelist()), "Duplicate ZIP member")
        require(z.testzip() is None, f"Bad ZIP {archive}")
        manifest = json.loads(z.read("release.json"))
        require(manifest.get("version.dll") == LOADER, "Unexpected loader")
        require(f"mods/{name}/{name}.dll" in manifest, f"Missing {name} DLL")
        for path, expected in manifest.items():
            require((folder / path).resolve().is_relative_to(folder), path)
            require(hashlib.sha256(z.read(path)).hexdigest() == expected, path)
        z.extractall(folder)
    return manifest


def compare(current, previous):
    def files(report):
        return {path: value for group in report["runtime"].values() for path, value in group.items()}

    old, new = files(previous), files(current)
    changes = {path for path in old.keys() | new.keys() if old.get(path) != new.get(path)}
    game = [k for k, value in current["game"].items() if previous["game"].get(k) != value]
    if not changes and not game:
        return "Same game and installed files. No repeat drive needed for packaging or SDK changes alone."
    lines = ["Changed files: " + ", ".join(sorted(changes | set(game)))]
    if game or "version.dll" in changes:
        lines.append("Run the native build checks. Review the analyzer changes before choosing any drives.")
    if any(path.startswith("mods/DirtyLib/") for path in changes):
        lines.append("DirtyLib changed. Combine affected station, equipment and save checks in one yard.")
    if "mods/DirtyTools/DirtyTools.dll" in changes:
        lines.append("DirtyTools changed. Check affected controls in that same yard.")
    if any("/catalogues/" in path for path in changes):
        lines.append("Check the affected shop listings and prices. Catalogue changes alone need no driving.")
    return "\n".join(lines)


def verify(game, build, work):
    profile = json.loads((LIB / f"compatibility-{build}.json").read_bytes())
    files = {"dirttown.exe": profile["exe_sha256"], "data.pack": profile["pack_sha256"]}
    require(profile["build"] == build, "Wrong build in source profile")
    for name, expected in files.items():
        require(digest(game / name) == expected, f"Wrong game file for {build}: {name}")

    packages = {"DirtyLib": RELEASES / f"DirtyLib-v1-{build}.zip",
                "DirtyTools": RELEASES / f"DirtyTools-{build}.zip"}
    manifests = {name: inspect_zip(path, name, work / name) for name, path in packages.items()}
    require(json.loads((work / "DirtyLib/mods/DirtyLib/compatibility.json").read_bytes()) == profile,
            "Packaged profile differs from source")
    for name in packages:
        installer = f"Install-{name}.ps1"
        require((work / name / installer).read_bytes().replace(b"\r\n", b"\n") ==
                (ROOT / name / installer).read_bytes().replace(b"\r\n", b"\n"),
                f"Installer differs from local source: {installer}")

    for order in (list(packages), list(reversed(packages))):
        stage = work / ("first-" + order[0])
        stage.mkdir()
        for name in files:
            shutil.copyfile(game / name, stage / name)
        for name in order:
            run(work / name, "powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass",
                "-File", f".\\Install-{name}.ps1", "-GameDirectory", str(stage))
        for manifest in manifests.values():
            for name, expected in manifest.items():
                require(digest(stage / name) == expected, f"Installed file mismatch: {name}")
        print("PASS install", " then ".join(order), flush=True)
    return {"build": build, "game": files, "runtime": manifests,
            "zip_sha256": {name: digest(path) for name, path in packages.items()}}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("build", type=int)
    parser.add_argument("--previous", type=Path, help="Earlier successful package report")
    parser.add_argument("--examples", type=Path, default=ROOT.parent / "dirt-town-official-format2/examples")
    parser.add_argument("--fleet", type=Path, help="Directory of installed Format 2 mod profiles")
    args = parser.parse_args()
    build = str(args.build)
    TEMP.mkdir(exist_ok=True)
    prior = json.loads(args.previous.read_bytes()) if args.previous else None
    with tempfile.TemporaryDirectory(dir=TEMP, prefix="dirty-update-") as scratch:
        work = Path(scratch).resolve()
        for key in ("TEMP", "TMP", "TMPDIR", "APPDATA", "LOCALAPPDATA", "USERPROFILE", "HOME"):
            os.environ[key] = str(work)
        tempfile.tempdir = str(work)
        if args.fleet:
            os.environ["DIRTY_TEST_FLEET"] = str(args.fleet.resolve())
        run(LIB, sys.executable, "-B", "tests/simulation_profile.py")
        run(LIB, sys.executable, "-B", "tests/test_quiet_game.py")
        examples = sorted(args.examples.glob("*/mod.toml"))
        require(examples, f"No Format 2 examples in {args.examples}")
        for manifest in examples:
            subprocess.run([sys.executable, "-B", LIB / "sdk/simulation_profile.py", manifest],
                           stdout=subprocess.DEVNULL, check=True)
        print(f"PASS {len(examples)} official profiles", flush=True)
        if args.fleet:
            mods = sorted(args.fleet.glob("*/mod.toml"))
            require(mods, f"No mod profiles in {args.fleet}")
            for manifest in mods:
                subprocess.run([sys.executable, "-B", LIB / "sdk/simulation_profile.py", manifest],
                               stdout=subprocess.DEVNULL, check=True)
            print(f"PASS {len(mods)} fleet profiles", flush=True)
        result = verify(args.game.resolve(), build, work)
    if prior:
        print(compare(result, prior))
    report = TEMP / f"verified-packages-{build}.json"
    report.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print("Package report", report)


if __name__ == "__main__":
    main()
