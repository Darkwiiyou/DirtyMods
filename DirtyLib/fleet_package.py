"""Embed one verified DirtyLib installer in a 27314317 fleet client."""
import hashlib
import json
from pathlib import Path
from zipfile import ZipFile

HERE = Path(__file__).resolve().parent
BUILD = "27314317"
RUNTIME = HERE.parent / f"Releases/DirtyLib-v1-{BUILD}.zip"
PAYLOAD = ("version.dll", "mods/DirtyLib/DirtyLib.dll", "mods/DirtyLib/compatibility.json")
INSTALLER = ("Fleet.ps1", "Install-DirtyLib.ps1", "Install.cmd", "LICENSE-loader.txt", "release.json")


def bundle_runtime(archive):
    """Only the installer, loader, manifest and library are needed to play."""
    with ZipFile(RUNTIME) as package:
        support = json.loads(package.read(PAYLOAD[-1]))
        expected = json.loads((HERE / f"compatibility-{BUILD}.json").read_bytes())
        if support != expected or support.get("fleet_revision", 0) < 1:
            raise ValueError("Rebuild the 27314317 DirtyLib fleet runtime first")
        hashes = json.loads(package.read("release.json"))
        if set(hashes) != set(PAYLOAD) or any(
            hashlib.sha256(package.read(name)).hexdigest() != hashes[name] for name in PAYLOAD
        ):
            raise ValueError("Damaged DirtyLib runtime")
        for name in ("Fleet.ps1", "Install-DirtyLib.ps1"):
            if package.read(name) != (HERE / name).read_bytes():
                raise ValueError(f"Rebuild DirtyLib after changing {name}")
        for name in (*INSTALLER, *PAYLOAD):
            archive.writestr("DirtyLib/" + name, package.read(name))
