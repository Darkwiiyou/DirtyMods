"""Exercise the packaged station adapter and loose resources in a disposable game."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time
from zipfile import ZipFile

from quiet_game import launch_game

ROOT = Path(__file__).resolve().parents[2]


def run_game(stage, env):
    report = stage/"station-result.txt"
    specs_report = stage/"k1m-check.txt"
    for path in (report, specs_report):
        path.unlink(missing_ok=True)
    with launch_game(stage, env) as proc:
        try:
            deadline = time.monotonic()+25
            while time.monotonic()<deadline and proc.poll() is None:
                if (report.exists() and report.read_text().rstrip().endswith("PASS")
                    and specs_report.exists() and specs_report.read_text().rstrip().endswith("DONE")):
                    break
                time.sleep(.1)
        finally:
            if proc.poll() is None:
                proc.terminate()
            proc.wait(timeout=10)
    result = report.read_text() if report.exists() else ""
    specs = specs_report.read_text() if specs_report.exists() else ""
    print(result)
    print(specs)
    if not result.rstrip().endswith("PASS") or not specs.rstrip().endswith("DONE"):
        for path in stage.parent.rglob("*.log"):
            try:
                print(path.name, path.read_text(errors="replace")[-1800:])
            except PermissionError:
                continue
        raise RuntimeError(f"Station fixture failed, exit {proc.returncode}")
    logs = list(stage.glob(f"out/home/*/log/run.*.{proc.pid}.log"))
    assert len(logs) == 1 and any(line.startswith("data home: ") and Path(line[11:]).resolve() == logs[0].parent.parent
                                  for line in logs[0].read_text(errors="replace").splitlines()), "Game did not use the isolated profile"


def add_profile_vehicles(stage, homes, settings):
    for user in homes:
        mods = stage/"out/home"/user/"mods"
        vehicle = mods/"DropInTest"
        shutil.copytree(mods/"MJDT10", vehicle)
        manifest = 'format = 2\nid = "drop_in_test"\nname = "Drop-in fixture"\nversion = 1\n'
        for id in ("dl_profile_scan", "dl_profile_default", "dl_profile_late", "dl_profile_existing", "dl_profile_conflict"):
            manifest += f"\n[[item]]\nid = '{id}' # distinct from the filename\nfile = 'dozer_dt10.toml'\n"
        (vehicle/"mod.toml").write_text(manifest, encoding="utf-8")
        (vehicle/"dl_profile_unlisted.toml").write_bytes((vehicle/"dozer_dt10.toml").read_bytes())
        missing = mods/"MissingTest"
        missing.mkdir()
        (missing/"mod.toml").write_text('format = 2\nid = "missing_test"\nname = "Missing definition"\nversion = 1\n'
                                        '[[item]]\nid = "dl_profile_missing"\nfile = "missing.toml"\n', encoding="utf-8")
    with settings.open("a", encoding="utf-8") as ini:
        ini.write("DefaultStationPrice=145000\n[StationPrices]\ndl_profile_scan=24680\n"
                  "dl_profile_default=bogus\ndl_profile_existing=5\n")
    sys.path.insert(0, str(ROOT/"UpdateAnalyzer/tools/inspector"))
    from packreader import entries, payload_chunks
    override = stage/"mods/StationCheck/override"
    override.mkdir()
    rules = {"shop.toml": b'\n[dl_profile_existing]\nprice = 65432.0\ntagline = "Native override"\n',
             "ship.toml": b'\ndl_profile_existing = ["dozer", "hauler"]\ndl_profile_conflict = ["dozer"]\n'}
    with (stage/"data.pack").open("rb") as pack:
        for name, *entry in entries(pack):
            if name in rules:
                (override/name).write_bytes(b"".join(payload_chunks(pack, *entry)) + rules[name])
    (stage/"station-profile-scan.fixture").touch()
    return override/"shop.toml"


def check(game, dll=None):
    with tempfile.TemporaryDirectory(prefix="station-27290801-") as temp:
        work = Path(temp)
        stage = work / "game"
        stage.mkdir()
        roaming = work/"AppData/Roaming"
        local = work/"AppData/Local"
        for folder in (roaming, local):
            folder.mkdir(parents=True)
        (roaming/"Dirt Town").mkdir()
        env = dict(os.environ, USERPROFILE=str(work), APPDATA=str(roaming), LOCALAPPDATA=str(local))
        for key in list(env):
            if key.lower() in {"steamappid", "steamgameid", "steamoverlaygameid", "psmodulepath"}:
                del env[key]
        for name in ("dirttown.exe", "data.pack", "steam_api64.dll"):
            shutil.copy2(game/name, stage/name)
        shutil.copytree(game/"shaders", stage/"shaders")
        # Steam updates the game while leaving the previous mod payload in place.
        previous = ROOT/"Releases/DirtyLib-v1-27267753.zip"
        with ZipFile(previous) as package:
            old_files = json.loads(package.read("release.json"))
            for name in old_files:
                package.extract(name, stage)
        settings = stage/"mods/DirtyLib/DirtyLib.ini"
        original_settings = b"[DirtyLib]\r\nMenuVK=121\r\n"
        settings.write_bytes(original_settings)
        crusher = "mods/CrusherYield/override/machines/wheeled_crusher.toml"
        with ZipFile(ROOT/"CrusherYield/CrusherYield-27267753.zip") as package:
            package.extract(crusher, stage)
        release = work/"release"
        with ZipFile(ROOT/"Releases/Dirt-Town-Station-and-Overrides-27290801.zip") as package:
            package.extractall(release)
        for _ in range(2):
            subprocess.run(["cmd", "/d", "/c", r".\Install-All.cmd", "-GameDirectory", stage],
                           cwd=release, env=env, check=True)
        with ZipFile(release/"Releases/DirtyLib-v1-27290801.zip") as package:
            manifest = json.loads(package.read("release.json"))
        for name, expected in manifest.items():
            installed = stage/name
            assert hashlib.sha256(installed.read_bytes()).hexdigest() == expected
            if expected != old_files[name]:
                backups = list(installed.parent.glob(installed.name+".*.bak"))
                assert len(backups) == 1 and hashlib.sha256(backups[0].read_bytes()).hexdigest() == old_files[name]
        assert settings.read_bytes() == original_settings
        print("Upgraded 27267753 payload and repeated installation; verified backups and INI.", flush=True)
        if dll:
            shutil.copyfile(dll, stage/"mods/DirtyLib/DirtyLib.dll")
            print(f"Testing rebuilt DirtyLib DLL {hashlib.sha256(dll.read_bytes()).hexdigest()}.", flush=True)
        def install_client(source):
            subprocess.run(["cmd","/d","/c",r".\Install.cmd","-GameDirectory",stage,
                            "-ProfileDirectory",stage/"profile"], cwd=source,env=env,check=True)

        for archive, old in [("DirtyAsphalt-27267753.zip", True), ("DirtyAsphalt-Yard-27290801.zip", False)]:
            with ZipFile(ROOT/"DirtyAsphalt"/archive) as package:
                receipt = json.loads(package.read("release.json"))
                if not old:
                    package.extractall(work/"DirtyAsphalt")
                for group, prefix in [("game","mods/DirtyAsphalt/"), ("vehicle","vehicle/DirtyAsphalt/")]:
                    dest = (stage if group=="game" else stage/"profile")/"mods/DirtyAsphalt"
                    if old:
                        for name in receipt[group]:
                            target = dest/name
                            target.parent.mkdir(parents=True, exist_ok=True)
                            target.write_bytes(package.read(prefix+name))
                        (dest/"DirtyAsphalt-installed.json").write_text(json.dumps(
                            {"owner":"DirtyAsphalt","group":group,"files":receipt[group]}))
            if not old:
                for _ in range(2):
                    install_client(work/"DirtyAsphalt")
                for group in ("game","vehicle"):
                    dest = (stage if group=="game" else stage/"profile")/"mods/DirtyAsphalt"
                    for name, expected in receipt[group].items():
                        assert hashlib.sha256((dest/name).read_bytes()).hexdigest()==expected, name
        with ZipFile(ROOT/"Releases/MJDT10-0.5.2-DirtyTools-27267753-DirtyLib.zip") as old:
            for name in old.namelist():
                if name.startswith(("mods/MJDT10/","vehicle/MJDT10/")) and not name.endswith("/"):
                    dest = stage/name if name.startswith("mods/") else stage/"profile/mods"/name.removeprefix("vehicle/")
                    dest.parent.mkdir(parents=True,exist_ok=True)
                    dest.write_bytes(old.read(name))
        with ZipFile(ROOT/"Releases/MJDT10-0.5.2-DirtyTools-27290801-DirtyLib.zip") as client:
            client.extractall(work/"MJDT10")
        for _ in range(2):
            install_client(work/"MJDT10")
        for rel in ("mods/MJDT10/MJDT10Station.dll","vehicle/MJDT10/grade.luau"):
            dest = stage/rel if rel.startswith("mods/") else stage/"profile/mods"/rel.removeprefix("vehicle/")
            assert dest.read_bytes()==(work/"MJDT10"/rel).read_bytes(),rel
        for mod, stem in (
            ("K1MLabs", "K1MLabs-test3-DirtyLib"),
            ("MJWalce", "MJWalce-0.7.1-DirtyLib"),
        ):
            with ZipFile(ROOT/f"Releases/{stem}-27267753.zip") as old:
                for name in json.loads(old.read("release.json"))["files"]:
                    side, relative = name.split("/",1)
                    dest = (stage if side=="game" else stage/"profile")/"mods"/relative
                    dest.parent.mkdir(parents=True, exist_ok=True)
                    dest.write_bytes(old.read(name))
            with ZipFile(ROOT/f"Releases/{stem}-27290801.zip") as client:
                client.extractall(work/mod)
                files = json.loads(client.read("release.json"))["files"]
            for _ in range(2):
                install_client(work/mod)
            for name, expected in files.items():
                side, relative = name.split("/",1)
                dest = (stage if side=="game" else stage/"profile")/"mods"/relative
                assert hashlib.sha256(dest.read_bytes()).hexdigest()==expected, name
        exercise(stage, work, game, env, settings, "27290801")


def exercise(stage, work, game, env, settings, build):
    (stage/"k1m-test-only").touch()
    k1m_probe = stage/"mods/K1MSpecCheck"
    k1m_probe.mkdir()
    shutil.copy2(ROOT/"K1MLabs/build/specs.dll", k1m_probe/"specs.dll")
    homes = {"0", "local"}
    for users in (game/"out/home", Path(os.environ["APPDATA"])/"Dirt Town",
                  game.parents[2]/"userdata"):
        if users.is_dir():
            homes.update(p.name for p in users.iterdir() if p.is_dir() and p.name.isdecimal())
    for user in homes:
        shutil.copytree(stage/"profile/mods", stage/"out/home"/user/"mods")
    probe = stage/"mods/StationCheck"
    probe.mkdir()
    source = Path(__file__).with_suffix(".cpp")
    (work/"compile.cmd").write_text(
        f'@echo off\ncall "{ROOT / "DirtyTools/source/tools/vsenv.bat"}" || exit /b 1\n'
        f'cl /nologo /std:c++17 /EHsc /MT /O2 /LD "{source}" /Fe:"{probe / "check.dll"}" user32.lib\n')
    subprocess.run(["cmd", "/d", "/c", r".\compile.cmd"], cwd=work, check=True)
    (stage/f"station-{build}.fixture").touch()
    (stage/"steam_appid.txt").write_text("5275590\n")
    run_game(stage, env)
    shop = add_profile_vehicles(stage, homes, settings)
    run_game(stage, env)
    # Match the exact bytes as DirtyTools does for its startup profiles.
    tools = stage/"mods/DirtyTools"
    (tools/"override").mkdir(parents=True, exist_ok=True)
    (tools/"catalogues").mkdir(exist_ok=True)
    (tools/"catalogues/free.toml").write_bytes(shop.read_bytes())
    shop.rename(tools/"override/shop.toml")
    (stage/"station-free.fixture").touch()
    run_game(stage, env)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("--dll", type=Path, help="Use a rebuilt DirtyLib DLL after checking the packaged upgrade")
    args = parser.parse_args()
    check(args.game.resolve(), args.dll.resolve() if args.dll else None)
