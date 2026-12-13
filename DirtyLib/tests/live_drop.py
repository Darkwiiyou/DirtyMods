"""Drop two XL revisions into a running, isolated Steam staging2 game."""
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

from quiet_game import launch_game

LIB = Path(__file__).resolve().parents[1]
ROOT = LIB.parent

def drop(game, rev, owner="Yard"):
    key = f"yard_r{rev}"
    temp = game.parent/key
    vehicle = temp/"vehicle"
    vehicle.mkdir(parents=True)
    with ZipFile(ROOT/"Releases/XLLoader-1.0-DirtyLib-27314317.zip") as package:
        for name in package.namelist():
            if not name.startswith("vehicle/XLLoader/") or name.endswith("/"):
                continue
            data = package.read(name)
            path = Path(name).name.replace("xl_loader", key)
            if path == "mod.toml":
                data = data.replace(b"xl_loader", key.encode())
            if path == "machine.toml":
                data = data.replace(b"machine.mesh", (key+".mesh").encode()).replace(
                    b"mass = 15500", f"mass = {15500+rev}".encode(), 1)
            (vehicle/path.replace("machine.mesh", key+".mesh")).write_bytes(data)
    (temp/"ready.ini").write_text(f"[Vehicle]\nOwner={owner}\nTitle=Yard {rev}\nRevision={rev}\nPrice={1 if owner=='Duplicate' else 80000+rev*1000}\n")
    temp.rename(game/"mods/DirtyLib/drops"/key)

def check(game, dev, xl=False):
    target = json.loads((LIB/"compatibility-27314317.json").read_text())
    with tempfile.TemporaryDirectory(prefix="dirty-drop-") as tmp:
        work = Path(tmp)
        stage = work/"game"
        (stage/"mods/DirtyLib/drops").mkdir(parents=True)
        (stage/"mods/DropCheck").mkdir()
        (work/"Roaming/Dirt Town").mkdir(parents=True)
        (work/"Local").mkdir()
        env = dict(os.environ, USERPROFILE=tmp, APPDATA=str(work/"Roaming"), LOCALAPPDATA=str(work/"Local"),
                   TEMP=tmp, TMP=tmp)
        for k in list(env):
            if k.lower() in {"steamappid","steamgameid","steamoverlaygameid","psmodulepath"}:
                del env[k]
        for name in ("dirttown.exe","data.pack","steam_api64.dll"):
            shutil.copy2(game/name,stage/name)
        for name, key in [("dirttown.exe","exe_sha256"),("data.pack","pack_sha256")]:
            if hashlib.sha256((stage/name).read_bytes()).hexdigest()!=target[key]:
                raise ValueError("Requires the 27314317 game pair")
        shutil.copytree(game/"shaders",stage/"shaders")
        (stage/"steam_appid.txt").write_text("5275590\n")
        if dev:
            shutil.copy2(ROOT/"DirtyTools/version.dll",stage)
            shutil.copy2(LIB/"build/DirtyLib.dll",stage/"mods/DirtyLib")
        else:
            with ZipFile(ROOT/"Releases/DirtyLib-v1-27314317.zip") as z:
                z.extractall(work/"release")
            subprocess.run(["cmd","/d","/c",r".\Install.cmd","-GameDirectory",stage],
                           cwd=work/"release",env=env,check=True)
        (stage/"mods/DirtyLib/DirtyLib.ini").write_text("[DirtyLib]\n")
        if xl:
            with ZipFile(ROOT/"Releases/XLLoader-1.0-DirtyLib-27314317.zip") as package:
                package.extractall(work/"XL")
            (stage/"xl-installer.fixture").touch()
            profile = work/"profile"
            profile.mkdir()
            runtime = {p: p.read_bytes() for p in (stage/"version.dll", stage/"mods/DirtyLib/DirtyLib.dll",
                                                   stage/"mods/DirtyLib/DirtyLib.ini", stage/"mods/DirtyLib/compatibility.json")}
            def install_xl(live):
                run = subprocess.run(["cmd","/d","/c",r".\Install.cmd","-GameDirectory",stage,
                                      "-ProfileDirectory",profile], cwd=work/"XL", env=env,
                                     stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                     text=True, timeout=15)
                print(run.stdout)
                if live:
                    assert run.returncode and "Restart required" in run.stdout
                    assert not (stage/"mods/XLLoader").exists() and not list(profile.iterdir())
                    assert not list((stage/"mods/DirtyLib/drops").iterdir())
                else:
                    assert run.returncode == 0 and "XL Front Loader R2 verified" in run.stdout
                    assert (profile/"mods/XLLoader_R2/mod.toml").is_file()
                assert all(p.read_bytes() == data for p, data in runtime.items())
        vswhere=Path(os.environ["ProgramFiles(x86)"])/"Microsoft Visual Studio/Installer/vswhere.exe"
        vs=subprocess.check_output([vswhere,"-latest","-property","installationPath"],text=True).strip()
        (work/"compile.cmd").write_text(
            f'@set "PATH={vswhere.parent};%PATH%"\n'
            f'@call "{vs}\\VC\\Auxiliary\\Build\\vcvars64.bat" >nul || exit /b 1\n'
            f'@cl /nologo /std:c++17 /EHsc /MT /O2 /LD "{LIB / "tests/live_drop.cpp"}" /Fe:"{stage / "mods/DropCheck/check.dll"}" user32.lib\n')
        subprocess.run(["cmd","/d","/c",r".\compile.cmd"],cwd=work,check=True)
        for again in (False,True):
            report=stage/"drop-test.txt"
            report.unlink(missing_ok=True)
            if again:
                if xl:
                    # Reproduce the old install with both the inbox and accepted copy.
                    for folder in ("drops","revisions"):
                        shutil.copytree(work/"XL/drops/xl_loader_r2",stage/"mods/DirtyLib"/folder/"xl_loader_r2")
                    install_xl(False)
                    homes={"0","local"}
                    for users in (game/"out/home",Path(os.environ["APPDATA"])/"Dirt Town",game.parents[2]/"userdata"):
                        if users.is_dir():
                            homes.update(p.name for p in users.iterdir() if p.is_dir() and p.name.isdecimal())
                    for user in homes:
                        shutil.copytree(profile/"mods",stage/"out/home"/user/"mods",dirs_exist_ok=True)
                else:
                    (stage/"mods/DirtyLib/drops").rename(work/"submitted")
                (stage/"relaunch").touch()
            with launch_game(stage, env) as proc:
                rev=0
                try:
                    deadline=time.monotonic()+22
                    while proc.poll() is None and time.monotonic()<deadline:
                        result=report.read_text() if report.exists() else ""
                        if result.rstrip().endswith("PASS"):
                            break
                        if xl and not again and not rev and "READY" in result:
                            install_xl(True)
                            (stage/"refused-live").touch()
                            rev = 1
                        elif not xl and not again and rev<2 and ("READY","FIRST PUBLISHED")[rev] in result:
                            rev+=1
                            if rev==2:
                                inbox=stage/"mods/DirtyLib/drops"
                                # Re-submit an accepted ID with a different owner and price.
                                (inbox/"yard_r3").rename(work/"original")
                                drop(stage,3,"Duplicate")
                                (inbox/"cancel_r1/vehicle").mkdir(parents=True)
                                (inbox/"cancel_r1/vehicle/mod.toml").write_text("format = 2")
                                time.sleep(1.4)  # interrupted copy spans a service scan
                                (inbox/"cancel_r1").rename(work/"cancelled")
                                (inbox/"bad_r1").mkdir()
                                (inbox/"bad_r1/ready.ini").write_text("[Vehicle]\nOwner=Missing\n")
                                drop(stage,5,"Rival")
                            drop(stage,rev+2)
                        time.sleep(.1)
                finally:
                    if proc.poll() is None:
                        proc.terminate()
                    proc.wait(timeout=10)
                result=report.read_text() if report.exists() else ""
                print(result)
                if not result.rstrip().endswith("PASS"):
                    for log in stage.rglob("*.log"):
                        print(log.name,log.read_text(errors="replace")[-900:])
                    raise RuntimeError(f"Drop check failed, process {proc.returncode}")
                assert list(stage.glob(f"out/home/*/log/run.*.{proc.pid}.log"))
if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game",type=Path,nargs="?")
    parser.add_argument("--examples",type=Path,help="Write both drop folders as a ZIP instead of launching the test")
    parser.add_argument("--dev",action="store_true")
    parser.add_argument("--xl",action="store_true",help="Reject live XL installation, then migrate retained R2 at startup")
    args=parser.parse_args()
    if args.examples:
        with tempfile.TemporaryDirectory() as tmp:
            stage=Path(tmp)/"game"
            inbox=stage/"mods/DirtyLib/drops"
            inbox.mkdir(parents=True)
            with ZipFile(args.examples,"w",compression=8) as z:
                for rev in [3,4]:
                    drop(stage,rev)
                for path in sorted(inbox.rglob("*"),key=lambda p:p.name=="ready.ini"):
                    if path.is_file():
                        z.write(path,path.relative_to(inbox))
    elif args.game:
        if args.xl and args.dev:
            parser.error("--xl tests the packaged runtime")
        check(args.game,args.dev,args.xl)
    else:
        parser.error("Supply the game folder or --examples ZIP")
