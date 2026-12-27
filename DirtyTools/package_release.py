"""Package the built DLL, shared loader and regenerated catalogues."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile
import argparse
import hashlib
import json
import shutil
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--multiplayer-test", action="store_true",
                    help="Keep the published ZIP intact and create a separate multiplayer test package")
args = parser.parse_args()
here = Path(__file__).resolve().parent
payload = here / "mods/DirtyTools/DirtyTools.dll"
payload.parent.mkdir(parents=True, exist_ok=True)
shutil.copyfile(here / "source/build/DirtyTools.dll", payload)
names = ["Install.cmd", "Install-DirtyTools.ps1", "README.txt", "version.dll",
         "LICENSE-imgui.txt", "LICENSE-trainer.txt", "mods/DirtyTools/DirtyTools.dll",
         "source/tests/staging-27535554.md", "source/tests/staging-27601761.md",
         "source/tests/staging-27634278.md", "source/tests/staging-27678834.md",
         "source/tests/staging-27700264.md"]
for profile in ("expanded", "free", "expanded-free"):
    names.append(f"mods/DirtyTools/catalogues/{profile}.toml")
hashes = {name: hashlib.sha256((here / name).read_bytes()).hexdigest()
          for name in names if name.endswith((".dll", ".toml"))}
if hashes["version.dll"] != "daa42c92a4122c9667e5117c0fef137f86ee0aa7651a2917e5440ff536992baa":
    raise ValueError("Use the matching version.dll from the DirtyTools release.")
(here / "release.json").write_text(json.dumps(hashes, indent=2) + "\n")
suffix = "-multiplayer" if args.multiplayer_test else ""
archive = here.parent / f"Releases/DirtyTools-27700264{suffix}.zip"
archive.parent.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(dir=archive.parent) as temp:
    staged = Path(temp) / archive.name
    with ZipFile(staged, "w", ZIP_DEFLATED) as out:
        for name in names:
            out.write(here / name, name)
        out.writestr("release.json", json.dumps(hashes, indent=2) + "\n")
        out.write(here / "source/AGENTS.md", "AGENTS.md")
    with ZipFile(staged) as out:
        if out.testzip() is not None:
            raise ValueError("DirtyTools archive verification failed.")
    staged.replace(archive)
print(archive)
