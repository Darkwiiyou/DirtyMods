"""Test a trusted DirtyLib candidate on disposable copies. No game launch by default."""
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


def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def install(package, stage, failure=None):
    result = subprocess.run(["cmd", "/d", "/c", r".\Install.cmd", "-GameDirectory", str(stage)],
                            cwd=package, input="\n", capture_output=True, text=True, timeout=90)
    output = result.stdout + result.stderr
    if failure:
        require(result.returncode and failure in output, output)
    else:
        require(not result.returncode and "DirtyLib verified" in output, output)


def test_install(root, package, game, previous):
    stage = root / "Test game"
    stage.mkdir()
    target = stage / "mods/DirtyLib"
    dll = target / "DirtyLib.dll"
    manifest = target / "compatibility.json"
    loader = stage / "version.dll"
    expected = json.loads((package/"release.json").read_bytes())
    require(set(expected) == {"version.dll", "mods/DirtyLib/DirtyLib.dll", "mods/DirtyLib/compatibility.json"},
            "Unexpected payload")

    build = json.loads((package/"mods/DirtyLib/compatibility.json").read_bytes())["build"]

    def verify():
        for name, digest in expected.items():
            require(sha(stage/name) == digest, name)

    exe, pack = stage/"dirttown.exe", stage/"data.pack"
    exe.write_bytes(b"wrong")
    install(package, stage, f"requires the executable for build {build}")
    shutil.copyfile(game/exe.name, exe)
    pack.write_bytes(b"wrong")
    install(package, stage, f"requires the pack for build {build}")
    shutil.copyfile(game/pack.name, pack)
    require(not loader.exists() and not target.exists(), "Wrong game modified")
    loader.write_bytes(b"other loader")
    install(package, stage, "Unrecognized loader at")
    require(loader.read_bytes() == b"other loader" and not target.exists(), "Foreign loader replaced")
    loader.unlink()
    source = package/"mods/DirtyLib/DirtyLib.dll"
    original = source.read_bytes()
    try:
        source.write_bytes(original + b"corrupt")
        install(package, stage, "Package verification failed")
        require(not loader.exists() and not target.exists(), "Partial install")
    finally:
        source.write_bytes(original)
    print("PASS rejected wrong EXE, wrong pack, foreign loader and damaged DLL before installation")

    install(package, stage)
    verify()
    keep = {target/"DirtyLib.ini": b"[DirtyLib]\r\nVehicleDrops=1\r\n",
            target/"revisions/old_r1/sentinel": b"keep", target/"saved-revisions/.test/sentinel": b"original",
            stage/"mods/Other/data.txt": b"unrelated"}
    for path, data in keep.items():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    stamp = dll.stat().st_mtime_ns
    install(package, stage)
    verify()
    require(dll.stat().st_mtime_ns == stamp and not list(target.glob("*.bak")), "Repeat install replaced files")
    print("PASS clean install and repeat install through Install.cmd")

    if previous:
        with ZipFile(previous) as old:
            hashes = json.loads(old.read("release.json"))
            require(hashes["version.dll"] == sha(loader), "Prior loader differs")
            for path in (dll, manifest):
                name = path.relative_to(stage).as_posix()
                data = old.read(name)
                require(hashlib.sha256(data).hexdigest() == hashes[name] != expected[name], name)
                path.write_bytes(data)
        # Windows denies replacement of an open destination. Roll back the preceding DLL.
        with manifest.open("rb"):
            install(package, stage, "Replace")
        for path in (dll, manifest):
            require(sha(path) == hashes[path.relative_to(stage).as_posix()], "Rollback failed")
        require(not list(stage.rglob("*.new")), "Pending files left behind")
        install(package, stage)
        verify()
        for path in (dll, manifest):
            backups = list(target.glob(path.name + ".*.bak"))
            require(len(backups) == 1 and sha(backups[0]) == hashes[path.relative_to(stage).as_posix()],
                    "Incorrect backup")
        print("PASS interrupted upgrade rollback and verified backups from", previous.name)
    for path, data in keep.items():
        require(path.read_bytes() == data, f"Changed {path.name}")
    print("PASS preserved INI, revisions and unrelated mods")
    return stage


def test_imports(root, stage, game, example):
    build = json.loads((stage/"mods/DirtyLib/compatibility.json").read_bytes())["build"]
    shutil.copyfile(game/"steam_api64.dll", stage/"steam_api64.dll")
    shutil.copytree(game/"shaders", stage/"shaders")
    (stage/"steam_appid.txt").write_text("5275590\n")
    home = stage/"mods/DirtyLib"
    drops = home/"drops"
    drops.mkdir()
    roaming, local = root/"roaming", root/"local"
    (roaming/"Dirt Town").mkdir(parents=True)
    local.mkdir()
    env = dict(os.environ, APPDATA=str(roaming), LOCALAPPDATA=str(local),
               USERPROFILE=str(root), TMP=str(root), TEMP=str(root))
    for key in list(env):
        if key.lower() in ("steamappid", "steamgameid", "steamoverlaygameid"):
            del env[key]

    def submit(n, owner="Release"):
        name = f"sample_r{n}"
        pending = root/name
        shutil.copytree(example, pending/"vehicle")
        config = pending/"vehicle/mod.toml"
        text = config.read_text(encoding="utf-8")
        require(text.count('id = "articulated_hauler"') == 2, "Use the official articulated_hauler")
        config.write_text(text.replace('id = "articulated_hauler"', f'id = "{name}"'), encoding="utf-8")
        (pending/"ready.ini").write_text(f"[Vehicle]\nOwner={owner}\nTitle=Hauler {n}\nPrice=12345\nRevision={n}\n")
        pending.rename(drops/name)

    def session(replay, recovery=False):
        log = home/"DirtyLib.log"
        log.write_text("")
        with launch_game(stage, env) as proc:
            try:
                deadline = time.monotonic() + 60
                sent = False
                while time.monotonic() < deadline:
                    require(proc.poll() is None, f"Game exited with {proc.returncode}")
                    # The Windows runtime holds the log exclusively until shutdown.
                    revisions = home/"revisions"
                    if (revisions/"sample_r1").is_dir() and log.stat().st_size > 250 and not sent and not replay:
                        # Cancel before publication, then resubmit an accepted ID under a different owner.
                        (drops/"cancel_r1").rename(root/"cancelled")
                        (drops/"sample_r1").rename(root/"original")
                        submit(1, "Duplicate")
                        submit(2)
                        submit(3, "Rival")
                        sent = True
                    if (home/"saved-revisions/sample_r2/sha256.txt").is_file() and log.stat().st_size > 430 and (
                            replay or any(revisions.glob(".rejected-sample_r3-*"))):
                        time.sleep(2)
                        require(proc.poll() is None, "Game stopped after publication")
                        break
                    time.sleep(0.2)
                else:
                    raise RuntimeError("Timed out waiting for station events")
            finally:
                if proc.poll() is None:
                    proc.terminate()
                proc.wait(timeout=10)
                report = log.read_text(errors="replace")
                print(report)
                if not report:
                    print((stage/"mods/modloader.log").read_text(errors="replace")[-900:])
        require(f"{build} core verified. Solo site selected. Live import enabled. Station selected." in report, report)
        for n in (1, 2):
            label = f"Release / sample_r{n}"
            require(report.count(label + ": Published definition, board, offer and shipment") == 1, label)
            require(report.count(label + ": applied") == 1, label)
            original = home/f"saved-revisions/sample_r{n}"
            require((original/"package/vehicle/mod.toml").is_file() and (original/"sha256.txt").is_file(), label)
            mode = "recovered original files" if recovery else "verified working files" if replay else "stored original files"
            require(f"Saved revision sample_r{n}: {mode}" in report, label)
        for name in ("bad_r1", "sample_r3"):
            require(not (home/"saved-revisions"/name).exists(), f"Rejected ID archived: {name}")
        require(not (home/"revisions/sample_r3").exists(), "Rival revision persisted")
        require(not (home/"revisions/bad_r1").exists(), "Broken revision persisted")
        for name in ("cancel_r1", "interrupted_r1"):
            require(name not in report and not (home/"revisions"/name).exists(), name)
        require("Duplicate" not in report and "Owner=Release" in (home/"saved-revisions/sample_r1/package/ready.ini").read_text(),
                "Duplicate replaced original")
        if not replay:
            require("Incomplete or unsupported drop folder" in report and "already belongs" in report, report)

    submit(1)
    for name in ("cancel_r1", "interrupted_r1"):
        pending = drops/name/"vehicle"
        pending.mkdir(parents=True)
        shutil.copyfile(example/"mod.toml", pending/"mod.toml")
    (drops/"bad_r1").mkdir()
    (drops/"bad_r1/ready.ini").write_text("[Vehicle]\n")
    session(False)
    drops.rename(root/"submitted")
    session(True)
    originals = home/"saved-revisions"
    before = {f: sha(f) for f in originals.rglob("*") if f.is_file()}
    (home/"revisions/sample_r1").rename(root/"removed")
    edited = home/"revisions/sample_r2/vehicle/mod.toml"
    edited.write_text("invalid")
    session(True, recovery=True)
    require(not (home/"revisions/sample_r1").exists() and edited.read_text() == "invalid",
            "Recovery overwrote the working files")
    require(before == {f: sha(f) for f in originals.rglob("*") if f.is_file()}, "Recovery changed the archive")
    print("PASS missing A and changed B replayed from verified copies without an inbox")
    print("PASS refused malformed and rival requests, ignored cancelled and interrupted copies, kept first owner on duplicate")
    print("PASS packaged DLL, startup and live drops, restart without inbox")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("zip", type=Path)
    parser.add_argument("game", type=Path)
    parser.add_argument("--previous", type=Path, help="Older trusted DirtyLib ZIP for upgrade checks")
    parser.add_argument("--hauler", type=Path, help="Official articulated_hauler folder, starts three isolated game runs")
    args = parser.parse_args()
    print("ZIP SHA-256", sha(args.zip))
    with tempfile.TemporaryDirectory(prefix="DirtyLib-staging3-") as temp:
        root = Path(temp)
        package = root/"Extracted release"
        with ZipFile(args.zip) as archive:
            require(archive.testzip() is None, "Damaged release")
            archive.extractall(package)
        stage = test_install(root, package, args.game, args.previous)
        if args.hauler:
            test_imports(root, stage, args.game, args.hauler)


if __name__ == "__main__":
    main()
