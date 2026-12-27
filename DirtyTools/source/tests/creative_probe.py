"""Run creative_probe.bat first. Test the actual game's operation encoder in isolation."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import sys
import tempfile
import time
import tomllib

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "DirtyLib/tests"))
from quiet_game import launch_game

source = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("game", type=Path, help="Steam staging 27700264, 27678834, 27634278, 27601761, 27427751, 27397682, 27314317, 27290801 or 27236198 game folder")
game = parser.parse_args().game
digest = hashlib.sha256((game/"dirttown.exe").read_bytes()).hexdigest()
staging3 = "e9b60553eff875a45072db1b701897813184771be79452bdeaaa447c6cc4c5ef"
if digest == staging3 and hashlib.sha256((game/"data.pack").read_bytes()).hexdigest() != "33a5d5340f536eb57015924880b116720e0b58479eee9be055ba4ead196287b3":
    raise SystemExit("This test requires the matching 27397682 data.pack.")
updated = "23b81f87b20f689ab21103520d9e616d9dcbd7b0379f2bc5478297323ea14d24"
if digest == updated and hashlib.sha256((game/"data.pack").read_bytes()).hexdigest() != "6d9c05540d34d9bba3d0c088329add2ef46ff1cf2b46156cf885aabac5c58a8c":
    raise SystemExit("This test requires the matching 27427751 data.pack.")
dec26 = "e657244cd510d797dbb0f9dce853051fdbb509ecb1f228be1060a4d8a7b14dcc"
if digest == dec26 and hashlib.sha256((game/"data.pack").read_bytes()).hexdigest() != "c6ff13ca1d48ce50d30b71afb6c901f40a5a18f630bbd5f2052f2ecd213d3828":
    raise SystemExit("This test requires the matching 27700264 data.pack.")
staging5 = "d5d5657287bd2b4af0d50043383cdae79b471dfb2a3b7a1c868b30ab93712ae8"
if digest == staging5 and hashlib.sha256((game/"data.pack").read_bytes()).hexdigest() != "f8f09d17848088878f125da20a7a52fbab344e3ad11a5258fa9a542f7ab6e13d":
    raise SystemExit("This test requires the matching 27678834 data.pack.")
dec23 = "d89a27086e3216095316de691b247a2f03c538ccd04f6ec7aaa48a646bdb8876"
if digest == dec23 and hashlib.sha256((game/"data.pack").read_bytes()).hexdigest() != "cac0a4744a4045a0402d373859f042172f236f2f49f826000e4d6b6bb28b6782":
    raise SystemExit("This test requires the matching 27634278 data.pack.")
preview = "6161434fdf27273dc8df018da12a4fa0ee2c0e48658223e863aa693cc386d0c6"
if digest == preview and hashlib.sha256((game/"data.pack").read_bytes()).hexdigest() != "4e3f0d8235b2edabff4428042efad3ddb6e0b2b81a841d96b35f87382fa3458c":
    raise SystemExit("This test requires the matching 27601761 data.pack.")
if digest not in {dec26, staging5, dec23, preview, updated, staging3, "8555122314ab4b2a00a3540532561a20bfd71c6757a611952cdb72a008f2fcbd",
                  "180d7ec06ff178c2ae2adbf7dee3d6d5cfc2d6e60701e0561c5132ae6148423e",
                  "669f09a3627b38e7ca06119b6f39a6220142ea0dd7d417cf2765d531291c73e1"}:
    raise SystemExit("The creative operation probe requires a reviewed 27700264, 27678834, 27634278, 27601761, 27427751, 27397682, 27314317, 27290801 or 27236198 executable.")
with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    for name in ("dirttown.exe","data.pack","steam_api64.dll"):
        shutil.copyfile(game/name,root/name)
    shutil.copytree(game/"shaders",root/"shaders")
    shutil.copyfile(source.parent/"version.dll",root/"version.dll")
    mods = root/"mods/CreativeProbe"
    mods.mkdir(parents=True)
    shutil.copyfile(source/"build/creative_probe.dll",mods/"CreativeProbe.dll")
    roaming, local = root/"profile/roaming", root/"profile/local"
    roaming.mkdir(parents=True)
    local.mkdir()
    env = dict(os.environ, USERPROFILE=str(root), HOME=str(root), APPDATA=str(roaming), LOCALAPPDATA=str(local),
               TEMP=str(root), TMP=str(root), TMPDIR=str(root))
    for key in list(env):
        if key.lower() in {"steamappid", "steamgameid", "steamoverlaygameid"}:
            del env[key]
    (root/"steam_appid.txt").write_text("5275590\n")
    process = launch_game(root, env)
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
