"""Exercise the public station API in an isolated game, without buying or saving."""
import argparse
import ctypes
import hashlib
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


def check(game, work, tools, adapters=False, keemm4=None, controller=None):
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
    if keemm4:
        loader = stage/"version.dll"
        shutil.copyfile(keemm4,loader)
        expected = hashlib.sha256(loader.read_bytes()).hexdigest()
        if expected not in {
            "f457b26010b018e78f28adaec5754358dc835cce8b1fc2ae4be694bd25ea9303",
            "90115d0d75cc6f46056d542453b0d03fa08b2d05c9fc9c0cb5353668b6a1c473",
            "98334f748ca38a4102edb6007fe7d9fcf5e5fb186d70a57c5dd101ed1e802ed9",
            "01bcfcfb88d78cc31d1475c15a22cd53eb5e81f54529a2a7084ea00ee38c3566",
            "654b66434c0940d0836647f8587c039e4a313e0e0385ac08ba9a03b46e0df013",
            "8644110b2c2bf70017ff7fbdc14aa35725b72333f4fe1a57089bb5d1ddf0a838",
            "6a347e93665b48f16bfae26ba46e0cfb2f7f35e6eaa847acc364a769122e3f79",
            "62f6c7e598644d4ec80fc8b1bbc006fee50a61df194917f8f6a9968bcab6863b",
        }:
            raise ValueError("Expected a tested Keemm4 version.dll")
        stamp = loader.stat().st_mtime_ns
    for name in (["DirtyLib","DirtyTools"] if tools else ["DirtyLib"]):
        subprocess.run(["cmd","/d","/c",r".\Install.cmd","-GameDirectory",stage],
                       cwd=ROOT/name,env=env,stdin=subprocess.DEVNULL,check=True)
    if keemm4 and (loader.stat().st_mtime_ns != stamp or hashlib.sha256(loader.read_bytes()).hexdigest() != expected):
        raise RuntimeError("Installer changed Keemm4")
    if controller:
        example = stage/"mods/ControllerExample"
        example.mkdir()
        shutil.copyfile(controller,example/"ControllerExample.dll")
        (stage/"disposable-controller.fixture").touch()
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
    if keemm4:
        log = (stage/"mods/modloader.log").read_text(errors="replace")
        required = ["DirtyLib", "DirtyTools"] if tools else ["DirtyLib"]
        for mod in required:
            if not any("code mod loaded:" in line and line.endswith(f"/{mod}/{mod}.dll") for line in log.splitlines()):
                raise RuntimeError(f"Keemm4 did not load {mod}")
        print("PASS Keemm4 loaded", ", ".join(required))
    if tools:
        if "full DirtyTools runtime selected" not in (work/"TMP/DirtyTools.log").read_text(errors="replace"):
            raise RuntimeError("DirtyTools did not select the full runtime")
        print("PASS full DirtyTools runtime")
    if controller:
        print("PASS controller API, XInput backend, slot queries and example action registration")
    if adapters:
        print("PASS native family, loader, hooklift, model pose, rig and running gear registrations")
    print("PASS DirtyLib applied a dozer offer and a price update, and rejected another owner")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game",type=Path)
    parser.add_argument("--with-tools",action="store_true")
    parser.add_argument("--adapters",action="store_true",help="require native and machinery registrations")
    parser.add_argument("--keemm4-loader",type=Path,help="Start with a verified 4.1.2 through 4.1.8 version.dll in the isolated game")
    parser.add_argument("--controller-example",type=Path,help="Load the example DLL and check its action without vibrating a pad")
    args=parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="station-") as folder:
        check(args.game.resolve(),Path(folder),args.with_tools,args.adapters,args.keemm4_loader,args.controller_example)
