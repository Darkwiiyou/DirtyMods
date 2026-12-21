"""Exercise the public station API in an isolated game, without buying or saving."""
import argparse
import ctypes
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/"DirtyLib/tests"))
from quiet_game import launch_game, _game_window


def check(game, work, tools, adapters=False):
    stage = work/"game"
    stage.mkdir()
    for name in ("dirttown.exe","data.pack","steam_api64.dll"):
        shutil.copyfile(game/name,stage/name)
    shutil.copytree(game/"shaders",stage/"shaders")
    (stage/"steam_appid.txt").write_text("5275590\n")
    (stage/"disposable-station.fixture").touch()
    env = os.environ.copy()
    for key in ("APPDATA","LOCALAPPDATA","USERPROFILE","TEMP","TMP"):
        (work/key).mkdir()
        env[key] = str(work/key)
    for name in (["DirtyLib","DirtyTools"] if tools else ["DirtyLib"]):
        subprocess.run(["cmd","/d","/c",r".\Install.cmd","-GameDirectory",stage],
                       cwd=ROOT/name,env=env,stdin=subprocess.DEVNULL,check=True)
    client = stage/"mods/Z-StationProbe"
    client.mkdir()
    if adapters:
        (stage/"disposable-adapters.fixture").touch()
        # Presence markers for registration only. No vehicle is ordered.
        specs=client/"override/machines"
        specs.mkdir(parents=True)
        for family in ("dozer","compactor","hauler"):
            (specs/f"p_{family}.toml").write_text("# Registration test only\n")
    (work/"build.cmd").write_text(
        f'@echo off\ncall "{ROOT / "DirtyTools/source/tools/vsenv.bat"}" || exit /b 1\n'
        f'cl /nologo /EHsc /std:c++17 /MT /O2 /LD "{ROOT / "tests/station_client.cpp"}" '
        f'/Fe:"{client / "probe.dll"}"\n')
    subprocess.run(["cmd","/d","/c",r".\build.cmd"],cwd=work,check=True)
    receipt = stage/"station-result.txt"
    with launch_game(stage,env) as proc:
        try:
            start = time.monotonic()
            deadline = start+90
            while time.monotonic()<deadline and proc.poll() is None:
                if receipt.exists() and receipt.read_text().startswith("FAILED"):
                    raise RuntimeError(receipt.read_text())
                if time.monotonic()-start > 35 and receipt.exists() and receipt.read_text().strip()=="APPLIED" and _game_window(proc.pid):
                    break
                time.sleep(.25)
            else:
                raise RuntimeError(f"Station check failed, exit {proc.poll()}")
        finally:
            window = _game_window(proc.pid)
            if window:
                ctypes.windll.user32.PostMessageW(window,16,0,0)
            try:
                proc.wait(30)
            except subprocess.TimeoutExpired:
                print("Timed out waiting for a normal close")
                proc.terminate()
                proc.wait(10)
            for name in ("modloader","DirtyLib/DirtyLib","DirtyTools/DirtyTools"):
                log = stage/f"mods/{name}.log"
                if log.exists():
                    print(log.read_text(errors="replace")[-900:])
    if proc.returncode:
        raise RuntimeError(f"Exit {proc.returncode}")
    if adapters:
        print("PASS native family, loader, hooklift, model pose, rig and running gear registrations")
    print("PASS DirtyLib applied a dozer offer and a price update, and rejected another owner")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game",type=Path)
    parser.add_argument("--with-tools",action="store_true")
    parser.add_argument("--adapters",action="store_true",help="require native and machinery registrations")
    args=parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="station-") as folder:
        check(args.game.resolve(),Path(folder),args.with_tools,args.adapters)
