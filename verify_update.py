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
KEEMM4_411 = "3ad0bb31947b55f476c6eabcd5f6602eff4c67bf9755de553e7d7df5ffc9a6e2"
KEEMM4_413 = "8644110b2c2bf70017ff7fbdc14aa35725b72333f4fe1a57089bb5d1ddf0a838"
KEEMM4_414 = "654b66434c0940d0836647f8587c039e4a313e0e0385ac08ba9a03b46e0df013"
KEEMM4_415 = "01bcfcfb88d78cc31d1475c15a22cd53eb5e81f54529a2a7084ea00ee38c3566"
KEEMM4_416 = "98334f748ca38a4102edb6007fe7d9fcf5e5fb186d70a57c5dd101ed1e802ed9"
KEEMM4_417 = "90115d0d75cc6f46056d542453b0d03fa08b2d05c9fc9c0cb5353668b6a1c473"
STAGING5_LOADERS = (KEEMM4_415, KEEMM4_416, KEEMM4_417)
STAGING4_LOADERS = (KEEMM4_413, KEEMM4_414, *STAGING5_LOADERS)
KEEMM4_NEW = {
    KEEMM4_417: "4.1.7 release",
    KEEMM4_416: "4.1.6 release",
    KEEMM4_415: "4.1.5 release",
    KEEMM4_414: "4.1.4 release",
    KEEMM4_413: "4.1.3 release",
    "6a347e93665b48f16bfae26ba46e0cfb2f7f35e6eaa847acc364a769122e3f79": "4.1.2 release",
    "62f6c7e598644d4ec80fc8b1bbc006fee50a61df194917f8f6a9968bcab6863b": "4.1.2 local",
}
OTHER_BUILDS = ("27535554", "27634278")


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


def check_library(build, work, pinned=None):
    """Check the new installer separately from each previous release used for upgrades."""
    suffix = "416" if pinned is not None else "417"
    archive = RELEASES / f"DirtyLib-v1-{build}-{suffix}.zip"
    folder = work / f"library-{build}"
    payload = inspect_zip(archive, "DirtyLib", folder)
    profile = json.loads((LIB / f"compatibility-{build}.json").read_bytes())
    if pinned is not None:
        require(digest(archive) == pinned["sha256"] and payload == pinned["runtime"],
                f"Previous release package differs for {build}")
    else:
        require((folder/"Install-DirtyLib.ps1").read_text() == (LIB/"Install-DirtyLib.ps1").read_text(),
                f"Unexpected DirtyLib installer for {build}")
    require(json.loads((folder/"mods/DirtyLib/compatibility.json").read_bytes()) == profile,
            f"Wrong profile for {build}")
    old = json.loads((RELEASES / f"verified-packages-{build}.json").read_bytes())
    require(old["game"] == {"dirttown.exe": profile["exe_sha256"], "data.pack": profile["pack_sha256"]},
            f"Game hashes changed for {build}")
    return {"sha256": digest(archive), "runtime": payload}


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
            run(work / name, "cmd.exe", "/d", "/c", r".\Install.cmd", "-GameDirectory", str(stage))
        for manifest in manifests.values():
            for name, expected in manifest.items():
                require(digest(stage / name) == expected, f"Installed file mismatch: {name}")
        print("PASS install", " then ".join(order), flush=True)
    report = {"build": build, "game": files, "runtime": manifests,
              "zip_sha256": {name: digest(path) for name, path in packages.items()}}
    if build in ("27678834", "27700264"):
        # The 4.1.7 installer refresh must preserve the previously shipped runtimes.
        pins = json.loads((RELEASES / "verified-packages-27678834.json").read_bytes())["other_libraries"]
        libraries = report["other_libraries"] = {}
        for key in OTHER_BUILDS:
            libraries[key] = check_library(key, work, pins[key] if build == "27678834" else None)
            require(libraries[key]["runtime"] == pins[key]["runtime"], f"Changed DirtyLib runtime for {key}")
    return report


def check_existing_loader(game, report, work, loader, combined, public_game=None):
    expected_loader = digest(loader)
    require(expected_loader == KEEMM4_411 or expected_loader in KEEMM4_NEW, "Expected a verified Keemm4 loader from 4.1.1 through 4.1.7")
    version = KEEMM4_NEW.get(expected_loader, "4.1.1")
    stage = work / f"existing loader {version} {report['build']}"
    stage.mkdir()
    for name in report["game"]:
        shutil.copyfile(game / name, stage / name)
    installed = stage / "version.dll"
    command = ("cmd.exe", "/d", "/c", r".\Install.cmd", "-GameDirectory", str(stage))
    cases = {work / name: [name] for name in report["runtime"]}
    alternate = work / f"library-{report['build']}"
    if alternate.exists():
        cases[alternate] = cases.pop(work / "DirtyLib")
    if combined:
        cases[work / "combined installer"] = list(report["runtime"])
    for installer, mods in cases.items():
        # Same product/version resources, different hash. Never execute this file.
        shutil.copyfile(loader, installed)
        with installed.open("ab") as stream:
            stream.write(b"altered")
        altered = digest(installed)
        rejected = subprocess.run(command, cwd=installer, stdin=subprocess.DEVNULL,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        require(rejected.returncode and b"version.dll" in rejected.stdout and
                digest(installed) == altered and not (stage / "mods").exists(),
                f"{installer.name} failed to reject an unknown loader before writing")

        shutil.copyfile(loader, installed)
        os.utime(installed, (1000000000, 1000000000))
        stamp = installed.stat().st_mtime_ns
        if ((report["build"] == "27700264" and expected_loader != KEEMM4_417) or (report["build"] == "27678834" and expected_loader not in STAGING5_LOADERS) or
                (report["build"] == "27634278" and expected_loader not in STAGING4_LOADERS)):
            blocked = subprocess.run(command, cwd=installer, stdin=subprocess.DEVNULL,
                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            require(blocked.returncode and b"UseBundledLoader" in blocked.stdout and
                    digest(installed) == expected_loader and installed.stat().st_mtime_ns == stamp and
                    not (stage / "mods").exists(), "Unsupported Keemm4 combination was not blocked cleanly")
            print("PASS staging preserved incompatible loader and rejected modified DLL:", installer.name)
            if installer.name != "combined installer":
                continue

            backup = stage / f"version.dll.keemm4-{version.split()[0]}.bak"
            conflict = stage / "mods/DirtyTools/DirtyTools.dll"
            conflict.parent.mkdir(parents=True)
            conflict.write_bytes(b"unknown mod")
            failed = subprocess.run((*command, "-UseBundledLoader"), cwd=installer, stdin=subprocess.DEVNULL,
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            require(failed.returncode and digest(installed) == expected_loader and not backup.exists() and
                    conflict.read_bytes() == b"unknown mod", "Loader rollback failed")
            conflict.unlink()
            run(installer, *command, "-UseBundledLoader")
            require(digest(installed) == LOADER and digest(backup) == expected_loader, "Loader switch failed")
            if public_game:
                for name in report["game"]:
                    shutil.copyfile(public_game / name, stage / name)
                run(installer, *command, "-RestoreKeemm4")
                require(digest(installed) == expected_loader and not backup.exists(), "Public loader restore failed")
                print("PASS Keemm4 rollback, staging switch and public restore")
            continue
        if installer.name == "combined installer":
            switch = "-RestoreKeemm4" if report["build"] == "27535554" else "-UseBundledLoader"
            denied = subprocess.run((*command, switch), cwd=installer, stdin=subprocess.DEVNULL,
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            require(denied.returncode and b"without loader switches" in denied.stdout and
                    digest(installed) == expected_loader and not (stage / "mods").exists(),
                    "A legacy loader switch affected a compatible loader")
        run(installer, *command)
        require(digest(installed) == expected_loader and installed.stat().st_mtime_ns == stamp
                and not list(stage.glob("version.dll.*")), "Existing loader was modified or backed up")
        for mod in mods:
            for path, expected in report["runtime"][mod].items():
                if path != "version.dll":
                    require(digest(stage / path) == expected, f"Missing or changed {path}")
        require((stage / "mods").resolve().is_relative_to(work), "Unexpected test directory")
        shutil.rmtree(stage / "mods")
        print(f"PASS {report['build']} preserved Keemm4 {version} and rejected modified loader:", installer.name)


def bundle(game, report, work):
    """Ship the two verified archives unchanged, then exercise the player entry point."""
    build = report["build"]
    manifest = RELEASES / f"verified-packages-{build}.json"
    require(json.loads(manifest.read_bytes()) == report, "Review and refresh the package report first")
    output = work / f"DirtyMods-{build}.zip"
    installer = work / "combined installer"
    paths = [ROOT / "Install.cmd", RELEASES / "Install-Both.ps1", manifest,
             RELEASES / f"DirtyLib-v1-{build}.zip", RELEASES / f"DirtyTools-{build}.zip"]
    if build in ("27678834", "27700264"):
        suffix = "416" if build == "27678834" else "417"
        for key in OTHER_BUILDS:
            paths.extend([RELEASES / f"verified-packages-{key}.json", RELEASES / f"DirtyLib-v1-{key}-{suffix}.zip"])
    with ZipFile(output, "w") as archive:
        for path in paths:
            archive.write(path, path.relative_to(ROOT))
    with ZipFile(output) as archive:
        archive.extractall(installer)

    stage = work / "combined game"
    stage.mkdir()
    for name in report["game"]:
        shutil.copyfile(game / name, stage / name)
    command = ("cmd.exe", "/d", "/c", r".\Install.cmd", "-GameDirectory", str(stage))
    tools = stage / "mods/DirtyTools/DirtyTools.dll"
    tools.parent.mkdir(parents=True)
    tools.write_bytes(b"unrecognized mod")
    conflict = subprocess.run(command, cwd=installer, stdin=subprocess.DEVNULL,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    require(conflict.returncode and b"Restoring the previous DirtyLib files" in conflict.stdout,
            "Expected DirtyTools to reject an unknown DLL after DirtyLib installed")
    require(tools.read_bytes() == b"unrecognized mod" and
            all(not (stage / path).exists() for path in report["runtime"]["DirtyLib"]),
            "Failed combined install left a partial installation")
    tools.unlink()
    settings = tools.with_suffix(".ini")
    settings.write_bytes(b"keep settings")
    for attempt in ("install", "reinstall"):
        run(installer, *command)
        for group in report["runtime"].values():
            for path, expected in group.items():
                require(digest(stage / path) == expected, f"Combined {attempt} mismatch for {path}")
        require(settings.read_bytes() == b"keep settings", "Existing settings changed")
    destination = RELEASES / output.name
    shutil.copyfile(output, destination)
    print("PASS combined install, rollback and reinstall", destination)


def check_switch(public_game, preview_game, preview, work):
    """Upgrade the released public files in place. Change only the two game files between installs."""
    public = json.loads((RELEASES / "verified-packages-27535554.json").read_bytes())
    stage = work / "branch switch"
    stage.mkdir()
    command = ("cmd.exe", "/d", "/c", r".\Install.cmd", "-GameDirectory", str(stage))
    for name, expected in public["game"].items():
        require(digest(public_game / name) == expected, f"Wrong public file: {name}")
        shutil.copyfile(public_game / name, stage / name)
    for name, filename in (("DirtyLib", "DirtyLib-v1-27535554.zip"), ("DirtyTools", "DirtyTools-27535554.zip")):
        package = RELEASES / filename
        require(digest(package) == public["zip_sha256"][name], f"Wrong public archive: {filename}")
        extracted = work / ("public " + name)
        with ZipFile(package) as archive:
            archive.extractall(extracted)
        run(extracted, *command)
    settings = stage / "mods/DirtyTools/DirtyTools.ini"
    settings.write_bytes(b"keep settings")
    public["runtime"]["DirtyLib"] = preview["other_libraries"]["27535554"]["runtime"]
    for source, target in ((preview_game, preview), (public_game, public)):
        for name in target["game"]:
            shutil.copyfile(source / name, stage / name)
        run(work / "combined installer", *command)
        for group in (target["runtime"]["DirtyLib"], preview["runtime"]["DirtyTools"]):
            for path, expected in group.items():
                require(digest(stage / path) == expected, f"Branch switch mismatch: {path}")
        require(settings.read_bytes() == b"keep settings", "Branch switch lost settings")
    print("PASS released public upgrade to staging5 and return to public")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("build", type=int)
    parser.add_argument("--previous", type=Path, help="Earlier successful package report")
    parser.add_argument("--examples", type=Path, default=ROOT.parent / "dirt-town-official-format2/examples")
    parser.add_argument("--fleet", type=Path, help="Directory of installed Format 2 mod profiles")
    parser.add_argument("--bundle", action="store_true", help="Test and package the root installer for both mods")
    parser.add_argument("--keemm4-loader", type=Path, action="append", default=[], help="Test 4.1.1 through 4.1.7 version.dll, repeat for each build")
    parser.add_argument("--public-game", type=Path, help="Check a public to staging5 to public upgrade with --bundle")
    args = parser.parse_args()
    if args.public_game and (not args.bundle or args.build not in (27678834, 27700264)):
        parser.error("--public-game requires --bundle and staging5 build 27678834 or 27700264")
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
        if args.bundle:
            bundle(args.game.resolve(), result, work)
        if args.public_game:
            check_switch(args.public_game.resolve(), args.game.resolve(), result, work)
        for loader in args.keemm4_loader:
            check_existing_loader(args.game.resolve(), result, work, loader.resolve(), args.bundle, args.public_game)
            if args.public_game:
                public = json.loads((RELEASES / "verified-packages-27535554.json").read_bytes())
                public["runtime"]["DirtyLib"] = result["other_libraries"]["27535554"]["runtime"]
                public["runtime"]["DirtyTools"] = result["runtime"]["DirtyTools"]
                check_existing_loader(args.public_game.resolve(), public, work, loader.resolve(), args.bundle)
    if prior:
        print(compare(result, prior))
    report = TEMP / f"verified-packages-{build}.json"
    report.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print("Package report", report)


if __name__ == "__main__":
    main()
