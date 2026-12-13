"""Exercise the packaged XL command on a disposable 27314317 game pair."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]


def check(source):
    with tempfile.TemporaryDirectory(prefix="fleet installer ") as tmp:
        work = Path(tmp)
        game, profile, package = work/"game", work/"profile", work/"XL"
        game.mkdir()
        profile.mkdir()
        for name in ("dirttown.exe", "data.pack"):
            shutil.copyfile(source/name, game/name)
        with ZipFile(ROOT/"Releases/XLLoader-1.0-DirtyLib-27314317.zip") as z:
            z.extractall(package)
        home = game/"mods/DirtyLib"
        ini = home/"DirtyLib.ini"
        home.mkdir(parents=True)
        source_drop = package/"drops/xl_loader_r2"
        drop = home/"drops/xl_loader_r2"
        retained = home/"revisions/xl_loader_r2"

        def snapshot():
            return {p: hashlib.sha256(p.read_bytes()).digest() for root in (game, profile)
                    for p in root.rglob("*") if p.is_file() and p.parent != game} | {
                        "loader": (game/"version.dll").read_bytes() if (game/"version.dll").exists() else None}

        def install(message, ok=False):
            prior = snapshot()
            proc = subprocess.run(["cmd", "/d", "/c", r".\Install.cmd", "-GameDirectory", game,
                                   "-ProfileDirectory", profile], cwd=package, stdin=subprocess.DEVNULL,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=45)
            assert (proc.returncode == 0) == ok and message in " ".join(proc.stdout.split()), proc.stdout
            if not ok:
                assert snapshot() == prior
            print("PASS", message)

        ini.write_text("[Other]\nVehicleDrops=1\n[DirtyLib]\nVehicleDrops=0\n")
        extra = source_drop/"vehicle/extra.dll"
        extra.write_bytes(b"unexpected")
        install("Unsupported drop file")
        extra.unlink()
        mesh = source_drop/"vehicle/machine.mesh"
        original = mesh.read_bytes()
        mesh.write_bytes(b"changed")
        install("Conflicting or damaged")
        mesh.write_bytes(original)
        rival = home/"revisions/xl_loader_r3"
        rival.mkdir(parents=True)
        (rival/"ready.ini").write_text("[Vehicle]\nOwner=Other\nRevision=3\n")
        install("Conflicting owner")
        rival.rename(work/"rival")
        shutil.copytree(source_drop, retained)
        (retained/"vehicle/machine.luau").write_bytes(b"changed")
        install("Conflicting or damaged")
        retained.rename(work/"other")
        pack = game/"data.pack"
        with pack.open("ab") as out:
            out.write(b"x")
        install("matching 27314317")
        with pack.open("rb+") as out:
            out.truncate(pack.stat().st_size - 1)
        shutil.copytree(source_drop, retained)
        install("XL Front Loader R2 verified", True)
        assert not drop.exists() and not list(home.glob(".submit-*"))
        for name in ("XLLoader", "XLLoader_R2"):
            assert (profile/"mods"/name/"machine.toml").read_bytes() == (package/"vehicle"/name/"machine.toml").read_bytes()
        contract = home/"compatibility.json"
        support = json.loads(contract.read_bytes())
        support["fleet_revision"] += 1
        contract.write_text(json.dumps(support))
        before = snapshot()
        install("XL Front Loader R2 verified", True)
        assert not drop.exists() and snapshot() == before
        support["client_contracts"].remove("station-reconcile-v1")
        contract.write_text(json.dumps(support))
        install("Newer DirtyLib")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    check(parser.parse_args().game)
