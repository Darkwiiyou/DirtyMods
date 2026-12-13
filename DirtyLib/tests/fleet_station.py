"""Install the current 27267753 fleet together and exercise both station price modes."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time
import tomllib
from zipfile import ZipFile

from quiet_game import launch_game


ROOT = Path(__file__).resolve().parents[2]
PRICES = {
    "da612c": 790000, "dozer_dt10": 980000, "hooklift_paving": 150000,
    "compactor_wp12": 320000, "compactor_wp20": 520000, "compactor_wp25": 650000,
    "compactor_wg20": 480000, "cat6090_fs": 350000,
    "k1m_dozer": 120000, "k1m_hauler": 150000,
}
RETIRED_PAVING = ("dtf30", "da612")


def install(game, profile, env, installer=ROOT / "Install-All.cmd"):
    subprocess.run([installer, "-GameDirectory", game, "-ProfileDirectory", profile],
                   check=True, cwd=game, env=env)


def check_resources(game):
    providers = {}
    for override in (game / "mods").glob("*/override"):
        for file in override.rglob("*"):
            if file.is_file():
                key = file.relative_to(override).as_posix().casefold()
                assert key not in providers, (key, providers.get(key), override.parent.name)
                providers[key] = override.parent.name
    crusher = "machines/wheeled_crusher.toml"
    assert providers[crusher] == "CrusherYield"
    for ext in ("toml", "mesh", "coarse"):
        assert providers["machines/feeder." + ext] == "GreenHopperFeeder"
    assert (game / "profile/sites/machinery_range/machinery_range.toml").is_file()
    cfg = game / "mods/CrusherYield/override" / crusher
    assert tomllib.loads(cfg.read_text())["crush"]["yield"] == 6
    print(f"{len(providers)} override paths have a single owner.")


def check_vehicle_assets(game, profile):
    # Reference hashes are from Cat6090Mod.zip and the decoded K1M test-3 delta.
    # Earlier substitutes registered the right order IDs and passed every price check.
    cat = profile / "mods/cat6090_fs"
    k1m = game / "mods/K1MLabs/override/machines"
    expected = {
        profile / "mods/MJDT10/dt10.mesh": "f858c86605523758ee8f48554ba5ea77a3b94c8938828806ddaf418f5652df50",
        cat / "cat6090_fs.mesh": "f5b9ae6d9aeb394d31c86e2e395b368e0543e9612fe23b1604c13053f24973d1",
        cat / "cat6090_fs.jpg": "76a4e61845304292ecd39dc492827bfd0260450535f8d6ea08522b4daa6c32b9",
        cat / "engine.wav": "f779d9d171173a44f7bd15a941d7b6834ae7ba33dc1e6d4aace4156f70793b1a",
        cat / "engine_high.wav": "40a0df0d8f535be3e1bb53bd244469c9107500e80d46c12b001b44c7ab48b3ec",
        k1m / "k1m_dozer.mesh": "4ec220cad375d368ac4f84c0ca5946c669504e5295c495f46a5959db3188dfdc",
        k1m / "k1m_hauler.mesh": "14b51fe2cbdc6487119723e71a7e3d3f1b969882764bc5e7353ba537c28c1d11",
    }
    for file, fingerprint in expected.items():
        assert hashlib.sha256(file.read_bytes()).hexdigest() == fingerprint, file
    print("Verified the installed DT10 linkage mesh and the original Cat and K1M assets.")
    paving=profile/"mods/DirtyAsphalt"
    items=tomllib.loads((paving/"mod.toml").read_text())["item"]
    assert [item["id"] for item in items] == ["da612c"], items
    for retired in RETIRED_PAVING:
        for suffix in (".toml", ".walk.toml", "_rig.toml", ".mesh", ".jpg"):
            assert not (paving / (retired + suffix)).exists(), retired + suffix
        portrait = game / "mods/DirtyAsphalt/override/ui/machines" / (retired + ".jpg")
        assert not portrait.exists(), portrait
    for controller in ("tractor.luau", "trailer.luau"):
        assert not (paving / controller).exists(), controller
    for root in (paving,game/"mods/DirtyAsphalt"):
        receipt=json.loads((root/"DirtyAsphalt-installed.json").read_text(encoding="utf-8-sig"))
        for name,digest in receipt["files"].items():
            assert hashlib.sha256((root/name).read_bytes()).hexdigest()==digest,name


def check_station(game, env, free, registry_only=False):
    report = game / "acceptance.txt"
    report.unlink(missing_ok=True)
    for path in ("mods/modloader.log", "mods/DirtyAsphalt/DirtyAsphalt.log"):
        (game / path).unlink(missing_ok=True)
    with launch_game(game, env) as proc:
        try:
            deadline = time.monotonic() + 25
            while proc.poll() is None and time.monotonic() < deadline:
                if report.exists() and report.read_text(errors="replace").endswith("DONE\n"):
                    break
                time.sleep(.05)
        finally:
            if proc.poll() is None:
                proc.terminate()
            proc.wait(timeout=10)
    homes = game / "out/home"
    logs = list(homes.glob(f"*/log/run.*.{proc.pid}.log"))
    if not logs and registry_only:
        print(f"Native importer fixture only: no gameplay profile opened (process exit {proc.returncode}).")
    else:
        assert len(logs) == 1 and any(line.startswith("data home: ") and Path(line[11:]).resolve() == logs[0].parent.parent
                                      for line in logs[0].read_text(errors="replace").splitlines()), "Native game did not use the disposable profile"
    lines = report.read_text(errors="replace").splitlines()
    if lines[-1:]!=["DONE"] or any(x.startswith("REFUSED") for x in lines):
        for name in ("DirtyLib","DirtyAsphalt"):
            log=game/f"mods/{name}/{name}.log"
            if log.exists():print(log.read_text(errors="replace"))
    assert lines[-1:] == ["DONE"] and not any(x.startswith("REFUSED") for x in lines), lines
    for prefix in ("ITEM", "BOARD", "PRICE", "SHIP"):
        ids = [line.split()[1] for line in lines if line.startswith(prefix + " ")]
        assert sorted(ids) == sorted(PRICES), (prefix, ids)
    for item, price in PRICES.items():
        assert f"PRICE {item} {0 if free else price}" in lines, (item, lines)
        assert f"SHIP {item} {item}" in lines, (item, lines)
    offers = [line for line in lines if line.startswith("OFFER ")]
    expected_offers = ["OFFER da612c 2", *(f"OFFER {item} 0" for item in RETIRED_PAVING)]
    assert sorted(offers) == sorted(expected_offers), offers
    for item in RETIRED_PAVING:
        assert not any(line.startswith((f"CATEGORY {item} ", f"SHIP_ROW {item} ")) for line in lines), item
    assert "CATEGORY da612c 0" in lines and "SHOP da612c eligible 1 group 1" in lines, lines
    assert "MACHINERY_EXT 1 1 1" in lines
    assert "RUNTIME_EXT 1 state 1 active 0" in lines
    loaded = (game / "mods/modloader.log").read_text(errors="replace").splitlines()
    for dll in ("DirtyTools.dll", "DirtyLib.dll", "DirtyAsphalt.dll", "MJDT10Station.dll",
                "NativeAsphaltStation.dll", "MachineryRange.dll", "TraxSite.dll", "MJWalce.dll",
                "K1MLabs.dll", "Cat6090FS.dll"):
        assert any("code mod loaded:" in line and line.endswith("/" + dll) for line in loaded), dll
    assert "DirtyLib simulation-events-v1 attached" in (game / "mods/DirtyAsphalt/DirtyAsphalt.log").read_text()
    print(f"All {len(PRICES)} native listings, prices and single-machine shipments passed (free={free}).")


def main(source, bundle=None, registry_only=False):
    with tempfile.TemporaryDirectory(prefix="dirt-fleet-") as tmp:
        stage = Path(tmp)
        game = stage / "game"
        profile = game / "profile"
        profile.mkdir(parents=True)
        for name in ("dirttown.exe", "data.pack", "steam_api64.dll"):
            shutil.copyfile(source / name, game / name)
        shutil.copytree(source / "shaders", game / "shaders")
        env = {k: v for k, v in os.environ.items() if k.upper() != "PSMODULEPATH"}
        env.update(APPDATA=str(stage / "roaming"), LOCALAPPDATA=str(stage / "local"))
        for key in list(env):
            if key.lower() in ("steamappid", "steamgameid", "steamoverlaygameid"): env.pop(key)
        installer = ROOT / "Install-All.cmd"
        if bundle:
            extracted = stage / "extracted master"
            with ZipFile(bundle) as archive:
                assert archive.testzip() is None, bundle
                archive.extractall(extracted)
            installer = extracted / "Install-All.cmd"
        for attempt in range(2):
            install(game, profile, env, installer)
        check_resources(game)
        check_vehicle_assets(game, profile)
        (game / "steam_appid.txt").write_text("5275590\n")
        homes = [game / "out/home/local"]
        steam_profiles = Path(os.environ["APPDATA"]) / "Dirt Town"
        homes += [game / "out/home" / p.name for p in steam_profiles.glob("*") if p.is_dir() and p.name.isdecimal()]
        for home in homes:
            shutil.copytree(profile / "mods", home / "mods")

        (game / "dirtyasphalt-test-only").touch()
        probe = game / "mods/Acceptance/probe.dll"
        probe.parent.mkdir()
        shutil.copyfile(ROOT / "DirtyAsphalt/build/probe.dll", probe)
        check_station(game, env, False, registry_only)
        tools = game / "mods/DirtyTools"
        (tools / "override").mkdir(exist_ok=True)
        shutil.copyfile(tools / "catalogues/free.toml", tools / "override/shop.toml")
        check_resources(game)
        check_station(game, env, True, registry_only)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path, help="Installed Dirt Town 27267753 directory")
    parser.add_argument("--bundle", type=Path, help="test the installer from this portable ZIP")
    parser.add_argument("--registry-only",action="store_true",help="allow native importer fixtures without claiming a gameplay profile")
    args = parser.parse_args()
    main(args.game.resolve(), args.bundle, args.registry_only)
