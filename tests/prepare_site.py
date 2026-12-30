"""Create a separate local game/profile and an on-demand launcher for the player test."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]


def prepare(source, hauler, work):
    digest = hashlib.sha256((source/"dirttown.exe").read_bytes()).hexdigest()
    # The current DirtyTools package includes both game profiles. DirtyLib
    # uses one DLL per game build, as in the combined release installer.
    libraries = {"27535554": "DirtyLib-v1-27535554-418.zip",
                 "27700264": "DirtyLib-v1-27700264.zip"}
    for build, library in libraries.items():
        support = json.loads((ROOT/f"DirtyLib/compatibility-{build}.json").read_bytes())
        if support["exe_sha256"] == digest:
            break
    else:
        raise ValueError("Expected public 27535554 or staging5 27700264")
    with (source/"data.pack").open("rb") as pack:
        if hashlib.file_digest(pack, "sha256").hexdigest() != support["pack_sha256"]:
            raise ValueError(f"Expected the data.pack for build {build}")
    work.mkdir(parents=True, exist_ok=False)
    stage = work/"game"
    stage.mkdir()
    for filename in ("dirttown.exe", "data.pack", "steam_api64.dll"):
        shutil.copyfile(source/filename, stage/filename)
    shutil.copytree(source/"shaders", stage/"shaders")
    (stage/"steam_appid.txt").write_text("5275590\n")
    (stage/"disposable-site.fixture").touch()
    for name, filename in (("DirtyLib-v1", library), ("DirtyTools", "DirtyTools-27700264.zip")):
        package = work/name
        with ZipFile(ROOT/"Releases"/filename) as archive:
            archive.extractall(package)
        subprocess.run(["cmd", "/d", "/c", r".\Install.cmd", "-GameDirectory", stage],
                       cwd=package, stdin=subprocess.DEVNULL, check=True)
    client = stage/"mods/Z-YardCheck"
    client.mkdir()
    (work/"build.cmd").write_text(
        f'@echo off\ncall "{ROOT / "DirtyTools/source/tools/vsenv.bat"}" || exit /b 1\n'
        f'cl /nologo /EHsc /std:c++17 /MT /O2 /LD "{ROOT / "tests/site_client.cpp"}" '
        f'/Fe:"{client / "probe.dll"}"\n')
    subprocess.run(["cmd", "/d", "/c", r".\build.cmd"], cwd=work, check=True)
    drop = stage/"mods/DirtyLib/drops/yard_hauler_r1"
    shutil.copytree(hauler, drop/"vehicle")
    path = drop/"vehicle/mod.toml"
    text = path.read_text(encoding="utf-8")
    if text.count('id = "articulated_hauler"') != 2:
        raise ValueError("Expected the official articulated hauler example")
    path.write_text(text.replace('id = "articulated_hauler"', 'id = "yard_hauler_r1"'), encoding="utf-8")
    (drop/"ready.ini").write_text("[Vehicle]\nOwner=YardCheck\nTitle=DirtyLib Test Hauler\nPrice=1\nRevision=1\n")
    shutil.copyfile(ROOT/"DirtyLib/tests/quiet_game.py", work/"quiet_game.py")
    shutil.copyfile(__file__, work/"yard.py")
    (work/"Start Test.cmd").write_text(
        '@echo off\ncd /d "%~dp0"\npython -B yard.py --play\nif errorlevel 1 pause\n')


def run(work, smoke):
    from quiet_game import launch_game, _game_window
    stage = work/"game"
    if not (stage/"disposable-site.fixture").is_file():
        raise RuntimeError("Missing disposable site")
    env = os.environ.copy()
    for key in ("APPDATA", "LOCALAPPDATA", "TEMP", "TMP", "USERPROFILE", "HOME"):
        path = work/key
        path.mkdir(exist_ok=True)
        env[key] = str(path)
    for key in list(env):
        if key.lower() in ("steamappid", "steamgameid", "steamoverlaygameid"):
            del env[key]
    print("Restore Dirt Town from the taskbar. Use a new solo site in this copy only.", flush=True)
    with launch_game(stage, env) as proc:
        if not smoke:
            return proc.wait()
        try:
            for _ in range(240):
                if proc.poll() is not None:
                    raise RuntimeError(f"Game stopped with {proc.returncode}")
                if _game_window(proc.pid) and (stage/"mods/DirtyLib/saved-revisions/yard_hauler_r1/sha256.txt").exists():
                    time.sleep(5)
                    break
                time.sleep(.25)
            else:
                raise RuntimeError("No test hauler receipt")
        finally:
            if proc.poll() is None:
                proc.terminate()
            proc.wait(10)
        report = (stage/"mods/DirtyLib/DirtyLib.log").read_text(errors="replace")
        print(report)
        if "YardCheck / yard_hauler_r1: applied" not in report or "Simulation listener registered" not in (stage/"site-check.txt").read_text():
            raise RuntimeError("Missing listing or simulation listener")
    return 0


if __name__ == "__main__":
    if sys.argv[1:] in (["--play"], ["--smoke"]):
        sys.exit(run(Path(__file__).resolve().parent, sys.argv[1]=="--smoke"))
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("hauler", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    prepare(args.game.resolve(), args.hauler.resolve(), args.output.resolve())
