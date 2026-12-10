"""Test a public DirtyLib upgrade and native station registration using a supplied DA-612C test vehicle."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]


def check(game, previous, release, vehicle):
    with tempfile.TemporaryDirectory(prefix="station-27290801-") as temp:
        work = Path(temp)
        stage = work / "game"
        stage.mkdir()
        env = dict(os.environ, APPDATA=str(work/"roaming"), LOCALAPPDATA=str(work/"local"))
        for key in list(env):
            if key.lower() in {"steamappid", "steamgameid", "steamoverlaygameid", "psmodulepath"}:
                del env[key]
        for name in ("dirttown.exe", "data.pack", "steam_api64.dll"):
            shutil.copy2(game/name, stage/name)
        shutil.copytree(game/"shaders", stage/"shaders")
        # Steam updates the game while leaving the previous mod payload in place.
        with ZipFile(previous) as package:
            old_files = json.loads(package.read("release.json"))
            for name in old_files:
                package.extract(name, stage)
        settings = stage/"mods/DirtyLib/DirtyLib.ini"
        original_settings = b"[DirtyLib]\r\nMenuVK=121\r\n"
        settings.write_bytes(original_settings)
        unpacked = work/"release"
        with ZipFile(release) as package:
            package.extractall(unpacked)
            manifest = json.loads(package.read("release.json"))
        for _ in range(2):
            subprocess.run(["cmd", "/d", "/c", r".\Install.cmd", "-GameDirectory", stage],
                           cwd=unpacked, env=env, check=True)
        for name, expected in manifest.items():
            installed = stage/name
            assert hashlib.sha256(installed.read_bytes()).hexdigest() == expected
            if expected != old_files[name]:
                backups = list(installed.parent.glob(installed.name+".*.bak"))
                assert len(backups) == 1 and hashlib.sha256(backups[0].read_bytes()).hexdigest() == old_files[name]
        assert settings.read_bytes() == original_settings
        print("Upgraded 27267753 payload and repeated installation; verified backups and INI.", flush=True)
        with ZipFile(vehicle) as package:
            for name in package.namelist():
                if name.startswith("vehicle/"):
                    path = stage/"profile/mods"/name.removeprefix("vehicle/")
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(package.read(name))
        homes = {"0"}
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
        (stage/"station-27290801.fixture").touch()
        (stage/"steam_appid.txt").write_text("5275590\n")
        report = stage/"station-result.txt"
        with subprocess.Popen([stage/"dirttown.exe"], cwd=stage, env=env,
                              creationflags=subprocess.CREATE_NO_WINDOW) as proc:
            try:
                deadline = time.monotonic()+25
                while time.monotonic()<deadline and proc.poll() is None:
                    if report.exists() and report.read_text().rstrip().endswith("PASS"):
                        break
                    time.sleep(.1)
            finally:
                if proc.poll() is None:
                    proc.terminate()
        result = report.read_text() if report.exists() else ""
        print(result)
        if not result.rstrip().endswith("PASS"):
            for path in stage.rglob("*.log"):
                print(path.name, path.read_text(errors="replace")[-800:])
            raise RuntimeError(f"Station fixture failed, exit {proc.returncode}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("--previous", required=True, type=Path, help="previous public DirtyLib ZIP")
    parser.add_argument("--release", required=True, type=Path, help="27290801 station ZIP under test")
    parser.add_argument("--vehicle", required=True, type=Path, help="DA-612C test vehicle ZIP with vehicle/ profile files")
    args = parser.parse_args()
    check(args.game.resolve(), args.previous, args.release, args.vehicle)
