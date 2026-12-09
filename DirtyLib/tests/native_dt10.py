"""Exercise the shipped DT10 through the real 27267753 asset loader and draw functions."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time
from zipfile import ZipFile


def run(game, bundle, source=None):
    if source is None:
        source = Path(__file__).resolve().with_name("native_dt10.cpp")
    vswhere = Path(os.environ["ProgramFiles(x86)"])/"Microsoft Visual Studio/Installer/vswhere.exe"
    vs = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-requires",
        "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip()
    with tempfile.TemporaryDirectory(prefix="dt10-render-") as folder:
        stage = Path(folder)
        profile = stage/"out/home/local"
        profile.mkdir(parents=True)
        for name in ("dirttown.exe", "data.pack", "steam_api64.dll"):
            shutil.copyfile(game/name,stage/name)
        shutil.copytree(game/"shaders",stage/"shaders")
        with ZipFile(bundle) as archive:
            archive.extractall(stage/"bundle")
        env = {k:v for k,v in os.environ.items() if k.upper()!="PSMODULEPATH"}
        for name in ("APPDATA","LOCALAPPDATA"):
            location=stage/name
            location.mkdir()
            env[name]=str(location)
        env["SteamAppId"]="5275590"
        subprocess.run(["powershell.exe","-NoProfile","-ExecutionPolicy","Bypass","-File",
                        str(stage/"bundle/Install-MJDT10.ps1"),"-GameDirectory",folder,
                        "-ProfileDirectory",str(profile)],check=True,cwd=stage,env=env)
        fixture=stage/"mods/TrackCheck"
        fixture.mkdir()
        (stage/"compile.cmd").write_text(f'@echo off\ncall "{vs}\\VC\\Auxiliary\\Build\\vcvars64.bat" >nul || exit /b 1\n'
            f'cl /nologo /O2 /MT /LD "{source}" /Fe:mods\\TrackCheck\\TrackCheck.dll user32.lib\n')
        subprocess.run(["cmd","/c","compile.cmd"],check=True,cwd=stage,env=env)
        startup=subprocess.STARTUPINFO()
        startup.dwFlags|=subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow=0
        process=subprocess.Popen([str(stage/"dirttown.exe")],cwd=stage,env=env,startupinfo=startup)
        try:
            receipt=stage/"dt10-render-test.txt"
            for _ in range(200):
                result=receipt.read_text() if receipt.exists() else ""
                if result.endswith(("PASS\n","FAIL\n")) or process.poll() is not None:
                    break
                time.sleep(.1)
            print(result, end="")
            if not result.endswith("PASS\n"):
                raise RuntimeError("The native game fixture did not complete successfully")
        finally:
            if process.poll() is None:
                process.terminate()
            process.wait(timeout=10)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game",type=Path)
    parser.add_argument("bundle",type=Path)
    parser.add_argument("--fixture",type=Path,help="Optional exact-build native regression source")
    args=parser.parse_args()
    run(args.game.resolve(),args.bundle.resolve(),args.fixture.resolve() if args.fixture else None)

