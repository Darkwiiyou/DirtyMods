"""Install the current 27267753 fleet together and exercise both station price modes."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time
import tomllib
from zipfile import ZipFile


ROOT = Path(__file__).resolve().parents[2]
PRICES = {
    "dtf30": 475000, "da612": 315000, "dozer_dt10": 980000, "hooklift_paving": 150000,
    "compactor_wp12": 320000, "compactor_wp20": 520000, "compactor_wp25": 650000,
    "compactor_wg20": 480000, "cat6090_fs": 350000,
    "k1m_dozer": 120000, "k1m_hauler": 150000,
}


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


def check_station(game, env, free):
    report = game / "acceptance.txt"
    report.unlink(missing_ok=True)
    for path in ("mods/modloader.log", "mods/DirtyAsphalt/DirtyAsphalt.log"):
        (game / path).unlink(missing_ok=True)
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = 0
    with subprocess.Popen([game / "dirttown.exe"], cwd=game, env=env, startupinfo=startup) as proc:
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
    lines = report.read_text(errors="replace").splitlines()
    assert lines[-1:] == ["DONE"] and not any(x.startswith("REFUSED") for x in lines), lines
    for prefix in ("ITEM", "BOARD", "PRICE", "SHIP"):
        ids = [line.split()[1] for line in lines if line.startswith(prefix + " ")]
        assert sorted(ids) == sorted(PRICES), (prefix, ids)
    for item, price in PRICES.items():
        assert f"PRICE {item} {0 if free else price}" in lines, (item, lines)
        assert f"SHIP {item} {item}" in lines, (item, lines)
    assert "CATEGORY da612 2" in lines and "CATEGORY dtf30 0" in lines, lines
    assert "MACHINERY_EXT 1 1 1" in lines
    loaded = (game / "mods/modloader.log").read_text(errors="replace").splitlines()
    for dll in ("DirtyTools.dll", "DirtyLib.dll", "DirtyAsphalt.dll", "MJDT10Station.dll",
                "NativeAsphaltStation.dll", "MachineryRange.dll", "TraxSite.dll", "MJWalce.dll",
                "K1MLabs.dll", "Cat6090FS.dll"):
        assert any("code mod loaded:" in line and line.endswith("/" + dll) for line in loaded), dll
    assert "Game-thread dispatch attached" in (game / "mods/DirtyAsphalt/DirtyAsphalt.log").read_text()
    print(f"All {len(PRICES)} native listings, prices and single-machine shipments passed (free={free}).")


def main(source, bundle=None):
    with tempfile.TemporaryDirectory(prefix="dirt-fleet-") as tmp:
        stage = Path(tmp)
        game = stage / "game"
        profile = game / "profile"
        profile.mkdir(parents=True)
        for name in ("dirttown.exe", "data.pack", "steam_api64.dll"):
            shutil.copyfile(source / name, game / name)
        shutil.copytree(source / "shaders", game / "shaders")
        env = {k: v for k, v in os.environ.items() if k.upper() != "PSMODULEPATH"}
        env.update(APPDATA=str(stage / "roaming"), LOCALAPPDATA=str(stage / "local"), SteamAppId="5275590")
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
        shutil.copytree(profile / "mods", game / "out/home/local/mods")
        shutil.copytree(profile / "mods", stage / "roaming/Dirt Town/439059925/mods")
        (game / "dirtyasphalt-test-only").touch()
        probe = game / "mods/Acceptance/probe.dll"
        probe.parent.mkdir()
        shutil.copyfile(ROOT / "DirtyAsphalt/build/probe.dll", probe)
        check_station(game, env, False)
        tools = game / "mods/DirtyTools"
        (tools / "override").mkdir(exist_ok=True)
        shutil.copyfile(tools / "catalogues/free.toml", tools / "override/shop.toml")
        check_resources(game)
        check_station(game, env, True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path, help="Installed Dirt Town 27267753 directory")
    parser.add_argument("--bundle", type=Path, help="test the installer from this portable ZIP")
    args = parser.parse_args()
    main(args.game.resolve(), args.bundle)
