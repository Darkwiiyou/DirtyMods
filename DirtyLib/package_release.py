"""Run Build.cmd first. Stage one runtime plus the matching SDK and source."""
from pathlib import Path
import hashlib
import json
import shutil
from zipfile import ZipFile, ZIP_DEFLATED
here=Path(__file__).resolve().parent
payload={"version.dll":here/"version.dll", "mods/DirtyLib/DirtyLib.dll":here/"build/DirtyLib.dll"}
payload["mods/DirtyLib/compatibility.json"]=here/"compatibility.json"
# Keep the distributable adapter and install-time identity in agreement.
native=(here/"src/runtime.h").read_text().split("const BYTE expected[]={",1)[1].split("};",1)[0]
assert bytes(int(v,16) for v in native.split(",")).hex()==json.loads((here/"compatibility.json").read_text())["exe_sha256"]
manifest={}
stage=here/"build/package"
for name,path in payload.items():
    dest=stage/name
    dest.parent.mkdir(exist_ok=True,parents=True)
    shutil.copyfile(path,dest)
    manifest[name]=hashlib.sha256(dest.read_bytes()).hexdigest()
assert manifest["version.dll"]=="daa42c92a4122c9667e5117c0fef137f86ee0aa7651a2917e5440ff536992baa"
(stage/"release.json").write_text(json.dumps(manifest,indent=2)+"\n")
files={name:stage/name for name in [*payload,"release.json"]}
for name in ("Build.cmd","Install.cmd","Install-DirtyLib.ps1","README.md","RUNTIME.md","DEVELOPING.md","VERIFICATION.md"):
    files[name]=here/name
for folder in ("sdk","src","tests"):
    for path in sorted((here/folder).glob("*")):
        if path.is_file() and path.suffix in {".h", ".hpp", ".cpp", ".inl", ".inc", ".cmd", ".md"}: files[path.relative_to(here).as_posix()]=path
# Build.cmd uses these shared sources in-tree and the same layout inside the source release.
for name in ("build.h","build.cpp","staging_27212622.h","staging_27236198.h","staging_27267753.h","game.h","game.cpp","log.h","features/earthworks_math.h"):
    files["shared/"+name]=here/"shared"/name
files["LICENSE-loader.txt"]=here/"LICENSE-loader.txt"
files["AGENTS.md"]=here/"AGENTS.md"
release=here/"Releases/DirtyLib-v1-27267753.zip"
release.parent.mkdir(exist_ok=True)
with ZipFile(release,"w",ZIP_DEFLATED) as archive:
    for name,path in sorted(files.items()): archive.write(path,name)
with ZipFile(release) as archive: assert archive.testzip() is None
print(release)

