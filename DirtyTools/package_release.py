"""Package the built DLL, shared loader and regenerated catalogues."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile
import hashlib
import json
import shutil

here = Path(__file__).resolve().parent
payload = here / "mods/DirtyTools/DirtyTools.dll"
payload.parent.mkdir(parents=True, exist_ok=True)
shutil.copyfile(here / "source/build/DirtyTools.dll", payload)
names = ["Install.cmd", "Install-DirtyTools.ps1", "README.txt", "README.md", "version.dll",
         "LICENSE-imgui.txt", "LICENSE-trainer.txt", "mods/DirtyTools/DirtyTools.dll"]
for profile in ("expanded", "free", "expanded-free"):
    names.append(f"mods/DirtyTools/catalogues/{profile}.toml")
hashes = {name: hashlib.sha256((here / name).read_bytes()).hexdigest()
          for name in names if name.endswith((".dll", ".toml"))}
if hashes["version.dll"] != "daa42c92a4122c9667e5117c0fef137f86ee0aa7651a2917e5440ff536992baa":
    raise ValueError("Use the matching version.dll from the DirtyTools release.")
(here / "release.json").write_text(json.dumps(hashes, indent=2) + "\n")
archive = here / "Releases/DirtyTools-27267753.zip"
archive.parent.mkdir(exist_ok=True)
with ZipFile(archive, "w", ZIP_DEFLATED) as out:
    for name in names:
        out.write(here / name, name)
    out.writestr("release.json", json.dumps(hashes, indent=2) + "\n")
    out.write(here / "AGENTS.md", "AGENTS.md")
with ZipFile(archive) as out:
    assert out.testzip() is None
print(archive)
