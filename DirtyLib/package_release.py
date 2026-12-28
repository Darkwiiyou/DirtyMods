"""Build and test an isolated source snapshot. Package exactly the tested runtime."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
LOADER = "daa42c92a4122c9667e5117c0fef137f86ee0aa7651a2917e5440ff536992baa"
MARKERS = {"27345207": "latestHash", "27314317": "staging14317Hash", "27290801": "stationOnlyHash", None: "expected"}
STAGING3 = ("27397682", "27427751", "27535554", "27601761", "27634278", "27678834", "27700264")
EXPORTS = {"DirtyLib_" + name for name in (
    "GetAPI", "GetControllerAPI", "GetCapabilityAPI", "GetSimulationAPI", "GetVehicleAPI", "GetTerrainAPI", "GetMaterialAPI", "GetMachineryAPI",
    "GetRuntimeAPI", "GetObservedRuntimeAPI", "GetOutletAPI", "GetWheelOwnerV1", "RegisterMachineOfferV1", "GetTipperAPI",
    "RegisterLargeLoaderV1", "RegisterHaulerV1", "RegisterHookliftV1", "RegisterTrailerOfferV1",
    "GetDiagnosticsAPI", "NativeFamilyVariantV1", "RequestDeliveryV1",
    "RegisterNativeFamilyV1", "DropStatusV1", "GetActionAPI", "RegisterModelPose", "ModelPoseOwner",
)}


def validate_target(source, station, support):
    if support["abi"] != 1 or (station and support["build"] != station):
        raise ValueError("Wrong DirtyLib ABI or build")
    if station in STAGING3:
        header = (source/f"shared/staging_{station}.h").read_text()
        if (f'steamBuild = {station};' not in header or f'b.id = "{support["revision"]}";' not in header
                or f'b.branch = "{support["branch"]}";' not in header or support["edition"] != "station"):
            raise ValueError("Staging3 profile and compatibility manifest disagree")
        for key, field in (("exe_sha256", "exeHash"), ("pack_sha256", "packHash")):
            match = re.search(rf"\b{field}\[32\]\s*=\s*\{{([^}}]+)\}};", header)
            if not match or bytes(int(v, 16) for v in match[1].split(",")).hex() != support[key]:
                raise ValueError(f"Staging3 profile and manifest disagree on {key}")
    else:
        marker = "const BYTE " + MARKERS[station] + "[]={"
        native = (source/"src/runtime.h").read_text().split(marker, 1)[1].split("};", 1)[0]
        if bytes(int(v, 16) for v in native.split(",")).hex() != support["exe_sha256"]:
            raise ValueError("Adapter and compatibility manifest disagree")


def package(source, station, loader, game, output_dir=ROOT/"Releases"):
    compatibility = f"compatibility-{station}.json" if station else "compatibility.json"
    files = {}
    for name in ("Build.cmd", "Install.cmd", "Install-DirtyLib.ps1", "Fleet.ps1", "fleet_package.py", "README.md", "DEVELOPING.md",
                 "VERIFICATION.md", compatibility):
        shutil.copyfile(HERE/name, source/name)
        files[name] = source/name
    for folder in ("sdk", "src", "tests", "shared"):
        for path in sorted((HERE/folder).rglob("*")):
            if not path.is_file() or "__pycache__" in path.parts:
                continue
            name = path.relative_to(HERE).as_posix()
            dest = source/name
            dest.parent.mkdir(exist_ok=True, parents=True)
            shutil.copyfile(path, dest)
            files[name] = dest

    support = json.loads(files[compatibility].read_bytes())
    build = support["build"]
    validate_target(source, station, support)
    if hashlib.sha256(loader.read_bytes()).hexdigest() != LOADER:
        raise ValueError("The shared version.dll differs from the reviewed loader")
    command = ["cmd", "/d", "/c", r".\Build.cmd"]
    if station in STAGING3:
        command += ["--check-core", str(game.resolve(strict=True))]
    subprocess.run(command, cwd=source, check=True, env=dict(os.environ, DIRTYLIB_STAGING_BUILD=build))
    report = source/"build/exports.txt"
    exports = {line.split()[-1] for line in report.read_text().splitlines() if line.strip()}
    if EXPORTS - exports:
        raise RuntimeError(f"Missing exports {sorted(EXPORTS - exports)}")
    print(f"Validated {len(EXPORTS)} required DLL exports on clean build")
    files["build-exports.txt"] = report
    files["LICENSE-loader.txt"] = ROOT/"DirtyTools/LICENSE-trainer.txt"
    payload = {"version.dll": loader,
               "mods/DirtyLib/DirtyLib.dll": source/"build/DirtyLib.dll",
               "mods/DirtyLib/compatibility.json": files[compatibility]}
    hashes = {name: hashlib.sha256(path.read_bytes()).hexdigest() for name, path in payload.items()}
    if hashes["version.dll"] != LOADER:
        raise ValueError("The shared version.dll differs from the reviewed loader")
    files.update(payload)
    files["release.json"] = source/"release.json"
    files["release.json"].write_text(json.dumps(hashes, indent=2)+"\n")
    release = output_dir/f"DirtyLib-v1-{build}.zip"
    release.parent.mkdir(exist_ok=True, parents=True)
    stage = HERE/"build"/(f"package-{station}" if station else "package")
    with tempfile.TemporaryDirectory(dir=release.parent) as tmp:
        pending = Path(tmp)/release.name
        with ZipFile(pending, "w", ZIP_DEFLATED) as archive:
            for name, path in sorted(files.items()):
                archive.write(path, name)
        with ZipFile(pending) as archive:
            if archive.testzip() or any(hashlib.sha256(archive.read(n)).hexdigest() != h for n, h in hashes.items()):
                raise RuntimeError("Invalid release contents")
            for name in (*payload, "release.json"):
                archive.extract(name, stage)
        shutil.copyfile(source/"build/DirtyLib.dll", HERE/"build/DirtyLib.dll")
        pending.replace(release)
    print(release)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    targets = parser.add_mutually_exclusive_group()
    parser.add_argument("--game", type=Path, help="Game folder for the staging3 offline checks")
    parser.add_argument("--loader", type=Path, help="Reviewed version.dll, defaults to DirtyTools or the selected game")
    for number in ("27290801", "27314317", "27345207", *STAGING3):
        targets.add_argument("--station-"+number, dest="station", action="store_const", const=number)
    parser.add_argument("--output-dir", type=Path, default=ROOT/"Releases", help="Write a standalone ZIP without replacing pinned release archives")
    args = parser.parse_args()
    if args.station in STAGING3 and not args.game:
        parser.error(f"--station-{args.station} requires --game <folder>")
    loader = args.loader or ROOT/"DirtyTools/version.dll"
    if not args.loader and not loader.is_file() and args.game:
        loader = args.game/"version.dll"
    if not loader.is_file():
        parser.error("Supply the reviewed loader with --loader <path to version.dll>")
    with tempfile.TemporaryDirectory(prefix="DirtyLib-build-") as tmp:
        package(Path(tmp), args.station, loader, args.game, args.output_dir)
