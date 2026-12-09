"""Run creative_probe.bat first. Test the actual game's operation encoder in isolation."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time
import tomllib

source = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("game", type=Path, help="Steam staging 27236198 game folder")
game = parser.parse_args().game
digest = hashlib.sha256((game/"dirttown.exe").read_bytes()).hexdigest()
if digest != "180d7ec06ff178c2ae2adbf7dee3d6d5cfc2d6e60701e0561c5132ae6148423e":
    raise SystemExit("The creative operation probe requires the reviewed 27236198 executable.")
with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    for name in ("dirttown.exe","data.pack","steam_api64.dll"):
        shutil.copyfile(game/name,root/name)
    shutil.copytree(game/"shaders",root/"shaders")
    shutil.copyfile(source.parent/"version.dll",root/"version.dll")
    mods = root/"mods/CreativeProbe"
    mods.mkdir(parents=True)
    shutil.copyfile(source/"build/creative_probe.dll",mods/"CreativeProbe.dll")
    env = dict(os.environ, APPDATA=str(root/"roaming"), LOCALAPPDATA=str(root/"local"))
    process = subprocess.Popen([str(root/"dirttown.exe")],cwd=root,env=env,
                               creationflags=subprocess.CREATE_NO_WINDOW)
    try:
        deadline = time.monotonic()+25
        output = root/"creative-rows.toml"
        while time.monotonic()<deadline and process.poll() is None:
            if output.exists() and output.stat().st_size and len(output.read_bytes().splitlines())>=13: break
            time.sleep(0.1)
    finally:
        if process.poll() is None: process.terminate()
        process.wait(timeout=10)
    ends = [line.split() for line in (root/"creative-pipe.txt").read_text().splitlines()]
    assert len(ends) == 20
    errors = [float(error) for _, _, error in ends]
    assert all(error < 0.0001 for error in errors), ends
    print(f"Stock pipe end eyes and preview agree for both sizes at five headings. Maximum horizontal error {max(errors):.8f} m.")
    lines = output.read_text().splitlines()
    print(*lines,sep="\n")
    rows = [tomllib.loads("row = "+line.strip().rstrip(","))["row"] for line in lines if not line.startswith("#")]
    categories = {line.split()[2]:int(line.split()[3]) for line in lines if line.startswith("# shop ")}
    assert len(categories)==9 and categories["pipe"]==categories["pipe_small"]==3, categories
    print("Both pipe material IDs and all seven attachments found on the native station board.")
    assert len(rows)==4
    for row in rows:
        assert (row["x"],row["z"])==(8.5,-17.75),row
    assert [(r["tool"],r["species"],r["scale"]) for r in rows[:3]]==[
        ("tree",s,2.0) for s in ("pine","birch","oak")]
    assert rows[3]["tool"]=="rock" and rows[3]["half"]==[1.25]*3
    assert rows[3].get("count",1)==1 and rows[3].get("radius",0)==0
    print("Native queue copy, source destruction, tick, serialization and cleanup passed for three maximum-size trees and one boulder.")
