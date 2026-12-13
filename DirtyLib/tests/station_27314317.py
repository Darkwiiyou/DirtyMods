"""Install the fleet ZIP into a disposable upgrade, then exercise the native station."""
import argparse
import hashlib
import json
import os
import runpy
from pathlib import Path
import shutil
import subprocess
import tempfile
from zipfile import ZipFile
from station_27290801 import ROOT, exercise


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def check(game, prior, candidate=None, six_clients=False):
    with tempfile.TemporaryDirectory(prefix="fleet-27314317-") as tmp:
        work = Path(tmp)
        stage, release = work/"game", work/"release"
        profile = stage/"profile"
        profile.mkdir(parents=True)
        roaming, local = work/"AppData/Roaming", work/"AppData/Local"
        for folder in (roaming/"Dirt Town", local):
            folder.mkdir(parents=True)
        env = dict(os.environ, USERPROFILE=str(work), APPDATA=str(roaming), LOCALAPPDATA=str(local),
                   TMP=str(work), TEMP=str(work))
        for key in list(env):
            if key.lower() in {"steamappid", "steamgameid", "steamoverlaygameid", "psmodulepath"}:
                del env[key]
        for name in ("dirttown.exe", "data.pack", "steam_api64.dll"):
            shutil.copy2(game/name, stage/name)
        shutil.copytree(game/"shaders", stage/"shaders")
        if six_clients:
            # The two donor-dependent packages must still pass the full test before release.
            installer = runpy.run_path(str(ROOT/"Install-All.py"))
            core, mods, _ = installer["release_packages"]("27314317")
            mods = [row for row in mods if row[0] not in {"MJ DL50", "MJ DA45S"}]
            assert len(mods) == 6
            installer["verify_fleet_clients"](ROOT/core[0][1], ((n, ROOT/p) for n,p,_ in mods))
            for name, archive, entry in (*core, *mods):
                with ZipFile(ROOT/archive) as package:
                    package.extractall(release/name)
        else:
            with ZipFile(candidate or ROOT/"Releases/Dirt-Town-Fleet-27314317.zip") as package:
                package.extractall(release)
        previous = {}
        for name in ("DirtyLib-v1", "DirtyTools"):
            with ZipFile(ROOT/f"Releases/{name}-{prior}.zip") as package:
                for path, sha in json.loads(package.read("release.json")).items():
                    previous[path] = sha
                    package.extract(path, stage)
        clients = [
            ("MJWalce", f"Releases/MJWalce-0.7.1-DirtyLib-{prior}.zip"),
            ("K1MLabs", f"Releases/K1MLabs-test3-DirtyLib-{prior}.zip"),
            ("MJDT10", f"Releases/MJDT10-0.5.2-DirtyTools-{prior}-DirtyLib.zip"),
            ("NativeAsphalt", "Releases/NativeAsphalt-PavingTruck-27267753-DirtyLib.zip"),
            ("DirtyAsphalt", "DirtyAsphalt/DirtyAsphalt-" + ("Yard-" if prior=="27290801" else "") + prior + ".zip"),
        ]
        if prior=="27290801":
            clients.append(("XLLoader", "Releases/XLLoader-1.0-DirtyLib-27290801.zip"))
        for mod, archive in clients:
            with ZipFile(ROOT/archive) as package:
                for name in package.namelist():
                    if name.endswith("/") or not name.startswith(tuple(f"{side}/{mod}/" for side in ("game","profile","mods","vehicle"))):
                        continue
                    side, relative = name.split("/", 1)
                    # The previous fleet could leave only the tracked shop profiles.
                    if mod == "MJWalce" and prior == "27290801" and side == "game":
                        continue
                    dest = (stage if side in ("game","mods") else profile)/"mods"/relative
                    dest.parent.mkdir(parents=True, exist_ok=True)
                    dest.write_bytes(package.read(name))
                    if mod in ("XLLoader", "MJWalce"):
                        previous[dest.relative_to(stage).as_posix()] = digest(dest)
                if mod=="DirtyAsphalt":
                    receipt = json.loads(package.read("release.json"))
                    for group, root in (("game", stage), ("vehicle", profile)):
                        (root/"mods/DirtyAsphalt/DirtyAsphalt-installed.json").write_text(json.dumps(
                            {"owner":mod, "group":group, "files":receipt[group]}))
        settings = stage/"mods/DirtyLib/DirtyLib.ini"
        settings.write_bytes(b"[DirtyLib]\r\nMenuVK=121\r\n")
        marker = profile/"save-marker"
        marker.write_bytes(b"existing profile")
        for _ in range(2):
            if six_clients:
                for name, archive, entry in (*core, *mods):
                    command = "Install-NativeAsphalt.cmd" if name == "Native Asphalt" else "Install.cmd"
                    args = ["-ProfileDirectory", profile] if (name,archive,entry) in mods else []
                    subprocess.run(["cmd", "/d", "/c", ".\\"+command, "-GameDirectory", stage, *args],
                                   cwd=release/name, env=env, check=True, stdin=subprocess.DEVNULL)
                continue
            subprocess.run(["cmd", "/d", "/c", r".\Install-All.cmd", "-GameDirectory", stage,
                            "-ProfileDirectory", profile], cwd=release, env=env, check=True)
            for mod in ("MJDL50", "MJDA45S"):
                assert (stage/"mods"/mod/f"{mod}.dll").is_file(), f"Install-All skipped {mod} DLL"
                assert (profile/"mods"/mod/"mod.toml").is_file(), f"Install-All skipped {mod} profile"
        assert settings.read_bytes() == b"[DirtyLib]\r\nMenuVK=121\r\n"
        assert marker.read_bytes() == b"existing profile"
        assert (stage/"mods/MJWalce/MJWalce.dll").is_file(), "Walce shop tracks lack a native compactor client"
        archives = [ROOT/r[1] for r in (*core,*mods)] if six_clients else release.rglob("*.zip")
        for path in archives:
            with ZipFile(path) as package:
                for name in package.namelist():
                    if name.endswith("/"):
                        continue
                    if name.startswith("mods/") or name=="version.dll":
                        dest = stage/name
                    elif name.startswith("drops/"):
                        # Frozen XL submissions are migration references, not new live installs.
                        assert not (stage/"mods/DirtyLib"/name).exists(), name
                        continue
                    elif name.startswith("vehicle/"):
                        dest = profile/"mods"/name.removeprefix("vehicle/")
                    elif name.startswith(("profile/", "game/")) and name.split("/")[1] in (
                            "K1MLabs", "MJWalce", "MJDL50", "MJDA45S"):
                        side, relative = name.split("/", 1)
                        dest = (stage if side=="game" else profile)/"mods"/relative
                    else:
                        continue
                    assert digest(dest) == hashlib.sha256(package.read(name)).hexdigest(), name
                    key = dest.relative_to(stage).as_posix()
                    if key in previous and previous[key]!=digest(dest):
                        backups = list(dest.parent.glob(dest.name+".*.bak"))
                        assert len(backups)==1 and digest(backups[0])==previous[key], name
        print("Six clients" if six_clients else "Full fleet",
              "verified upgrade, repeat install, payload hashes, backups, profile and INI.", flush=True)
        assert (profile/"mods/XLLoader_R2/mod.toml").is_file()
        (stage/"station-xl-r2.fixture").touch()
        if not six_clients:
            (stage/"station-mj.fixture").touch()
        exercise(stage, work, game, env, settings, "27314317")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("--prior", choices=("27267753","27290801"), default="27290801")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--candidate", type=Path, help="Use a test fleet archive before release approval")
    group.add_argument("--six-clients", action="store_true", help="Test individual packages excluding DL50 and DA45S")
    args = parser.parse_args()
    check(args.game.resolve(), args.prior, args.candidate, args.six_clients)
