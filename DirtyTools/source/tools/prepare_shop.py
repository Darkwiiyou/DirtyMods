"""Build DirtyTools shop profiles from the player's staging pack and original offers."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys
import tomllib

sys.path.insert(0,str(Path(__file__).resolve().parent/"inspector"))
from packreader import entries, payload_chunks

def prepare(pack, dest):
    required={"shop.toml":"15e558463c18e39723264b3b6c4589a576541f5e446a7f97996e5d6f34a06c31",
              "ship.toml":"35b291c16c9a5fbc26072455666098ea4abb8555ae020f2c2c5193b4e67b3471"}
    assets={}
    with pack.open("rb") as stream:
        for name,*entry in entries(stream):
            if name in required:
                data=b"".join(payload_chunks(stream,*entry))
                if hashlib.sha256(data).hexdigest()!=required[name]:
                    raise ValueError(f"Review the changed {name} before building these shop profiles.")
                assets[name]=data.decode()
    stock=assets["shop.toml"]
    ships=tomllib.loads(assets["ship.toml"])["items"]
    source=(Path(__file__).resolve().parents[1]/"src/features/shop.cpp").read_text(encoding="utf8")
    # Only the original stock-machine offers, each explicitly shipped by this build.
    offers=re.findall(r'\{\s*"([\w]+)",\s*(\d+),\s*"([^"]+)",\s*nullptr,\s*false\s*\}',source)
    if len(offers)!=10 or any(name not in ships for name,_,_ in offers):
        raise ValueError("Review the original shop offers against the game's shipment list.")
    stock_rows=tomllib.loads(stock)
    expanded=stock.rstrip()+"\n"
    for name,price,description in offers:
        if name not in stock_rows:
            expanded+=f'\n[{name}]\nprice = {price}.0\ntagline = {json.dumps(description)}\n'
    dest.mkdir(parents=True,exist_ok=True)
    for filename,base,free in (("expanded",expanded,False),("free",stock,True),("expanded-free",expanded,True)):
        # The native reader only inserts positive-priced rows. Mark the free
        # profile distinctly and let DirtyTools zero the loaded rows at runtime.
        result=("# DirtyTools: free offers after catalogue load\n" if free else "")+base
        rows=tomllib.loads(result)
        assert rows==tomllib.loads(base)
        assert all(row["price"]>0 for row in rows.values() if "price" in row)
        (dest/(filename+".toml")).write_bytes(result.encode("utf8"))

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("pack",type=Path)
    p.add_argument("destination",type=Path)
    args=p.parse_args()
    prepare(args.pack,args.destination)
