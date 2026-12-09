"""Test the released installers and real DLLs in a fresh, temporary game/profile."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time
from zipfile import ZipFile

def check_native_order(stage, env, client_first):
    mods=stage/"mods"
    # The loader discovers code mods by directory name. Keep DirtyLib in the
    # SDK's required path and move only these two isolated client copies.
    clients=("MJDT10","NativeAsphalt")
    if client_first:
        for name in clients:
            (mods/name).rename(mods/("A-"+name))
    receipt=stage/"clients-result.txt"
    receipt.unlink(missing_ok=True)
    log=mods/"modloader.log"
    log.unlink(missing_ok=True)
    startup=subprocess.STARTUPINFO()
    startup.dwFlags|=subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow=0
    with subprocess.Popen([stage/"dirttown.exe"],cwd=stage,env=env,startupinfo=startup) as proc:
        try:
            deadline=time.monotonic()+12
            while proc.poll() is None and not receipt.exists() and time.monotonic()<deadline:
                time.sleep(.05)
        finally:
            if proc.poll() is None:
                proc.terminate()
            proc.wait(timeout=10)
    assert receipt.is_file() and receipt.read_text()=="PASS", "Native client registrations failed"
    loaded=[line.rsplit("/",1)[-1] for line in log.read_text(errors="replace").splitlines() if "code mod loaded: " in line]
    lib=loaded.index("DirtyLib.dll")
    for name in ("MJDT10Station.dll","NativeAsphaltStation.dll"):
        assert (loaded.index(name)<lib)==client_first, loaded
    print("Native clients first passed." if client_first else "Native library first passed.")

def main():
    root=Path(__file__).resolve().parents[2]
    parser=argparse.ArgumentParser()
    parser.add_argument("game",type=Path,help="27267753 folder containing dirttown.exe and data.pack")
    args=parser.parse_args()
    started=time.perf_counter()
    packages=[("DirtyLib-v1-27267753","DirtyLib"),
              ("MJDT10-0.5.2-DirtyTools-27267753-DirtyLib","MJDT10"),
              ("NativeAsphalt-PavingTruck-27267753-DirtyLib","NativeAsphalt")]
    with tempfile.TemporaryDirectory() as directory:
        tmp=Path(directory)
        stage=tmp/"game"
        stage.mkdir()
        profile=tmp/"profile"
        profile.mkdir()
        for file in ("dirttown.exe","data.pack","steam_api64.dll"):
            shutil.copyfile(args.game/file,stage/file)
        shutil.copytree(args.game/"shaders",stage/"shaders")
        for archive,mod in packages:
            with ZipFile(root/"Releases"/(archive+".zip")) as release:
                assert release.testzip() is None
                release.extractall(tmp/mod)
        for attempt in range(2):
            for _,mod in packages:
                script=tmp/mod/("Install-"+mod+".ps1")
                command=["powershell.exe","-NoProfile","-ExecutionPolicy","Bypass","-File",str(script),"-GameDirectory",str(stage)]
                if mod!="DirtyLib": command+=["-ProfileDirectory",str(profile)]
                subprocess.run(command,check=True,cwd=tmp,env={k:v for k,v in os.environ.items() if k.upper()!="PSMODULEPATH"})
        runner=stage/"clients.exe"
        shutil.copyfile(root/"DirtyLib/build/clients.exe",runner)
        for arguments in ([],["library-first"]):
            subprocess.run([str(runner),*arguments],cwd=tmp,check=True,timeout=10)
        env={k:v for k,v in os.environ.items() if k.upper()!="PSMODULEPATH"}
        env.update(APPDATA=str(tmp/"roaming"),LOCALAPPDATA=str(tmp/"local"),SteamAppId="5275590")
        shutil.copytree(profile/"mods",stage/"out/home/local/mods")
        shutil.copytree(profile/"mods",tmp/"roaming/Dirt Town/439059925/mods")
        probe=stage/"mods/Z-ClientCheck"
        probe.mkdir()
        shutil.copyfile(root/"DirtyLib/build/native_clients.dll",probe/"native_clients.dll")
        for client_first in (False,True):
            check_native_order(stage,env,client_first)
        assert not (stage/"mods/DirtyTools").exists()
    print(f"Fresh staging, repeat installation and both DLL orders passed in {time.perf_counter()-started:.2f}s.")

if __name__=="__main__":
    main()


