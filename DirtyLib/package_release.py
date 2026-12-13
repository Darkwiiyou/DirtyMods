"""Build and test an isolated source snapshot. Package exactly the tested runtime."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
LOADER = "daa42c92a4122c9667e5117c0fef137f86ee0aa7651a2917e5440ff536992baa"
MARKERS = {"27345207": "latestHash", "27314317": "staging14317Hash", "27290801": "stationOnlyHash", None: "expected"}
EXPORTS = {"DirtyLib_" + name for name in (
    "GetAPI", "GetCapabilityAPI", "GetSimulationAPI", "GetVehicleAPI", "GetTerrainAPI", "GetMaterialAPI", "GetMachineryAPI",
    "GetRuntimeAPI", "GetObservedRuntimeAPI", "GetOutletAPI", "GetWheelOwnerV1", "RegisterMachineOfferV1",
    "RegisterLargeLoaderV1", "RegisterHaulerV1", "RegisterHookliftV1", "RegisterTrailerOfferV1",
    "RegisterNativeFamilyV1", "DropStatusV1", "GetActionAPI", "RegisterModelPose", "ModelPoseOwner",
)}


def package(source, station):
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
    marker = "const BYTE " + MARKERS[station] + "[]={"
    native = files["src/runtime.h"].read_text().split(marker, 1)[1].split("};", 1)[0]
    if bytes(int(v, 16) for v in native.split(",")).hex() != support["exe_sha256"]:
        raise ValueError("Adapter and compatibility manifest disagree")
    subprocess.run(["cmd", "/d", "/c", r".\Build.cmd"], cwd=source, check=True)
    report = source/"build/exports.txt"
    exports = {line.split()[-1] for line in report.read_text().splitlines() if line.strip()}
    if EXPORTS - exports:
        raise RuntimeError(f"Missing exports {sorted(EXPORTS - exports)}")
    print(f"Validated {len(EXPORTS)} required DLL exports on clean build")
    files["build-exports.txt"] = report
    files["LICENSE-loader.txt"] = ROOT/"DirtyTools/LICENSE-trainer.txt"
    files["AGENTS.md"] = ROOT/"AGENTS.md"
    payload = {"version.dll": ROOT/"DirtyTools/version.dll",
               "mods/DirtyLib/DirtyLib.dll": source/"build/DirtyLib.dll",
               "mods/DirtyLib/compatibility.json": files[compatibility]}
    hashes = {name: hashlib.sha256(path.read_bytes()).hexdigest() for name, path in payload.items()}
    if hashes["version.dll"] != LOADER:
        raise ValueError("The shared version.dll differs from the reviewed loader")
    files.update(payload)
    files["release.json"] = source/"release.json"
    files["release.json"].write_text(json.dumps(hashes, indent=2)+"\n")
    release = ROOT/f"Releases/DirtyLib-v1-{build}.zip"
    release.parent.mkdir(exist_ok=True)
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
    for number in ("27290801", "27314317", "27345207"):
        targets.add_argument("--station-"+number, dest="station", action="store_const", const=number)
    with tempfile.TemporaryDirectory(prefix="DirtyLib-build-") as tmp:
        package(Path(tmp), parser.parse_args().station)
