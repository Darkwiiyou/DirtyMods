"""Check the stock site limit and exercise native grain accounting on private storage.

Run with 64-bit Windows Python 3.11+ and a path to the 27314317 game folder.
No installation, game entry point, live session, renderer or player files are used.
"""

import argparse
import ctypes as C
import hashlib
from pathlib import Path
import runpy
import struct
import sys
import tempfile
import tomllib

EXE = "8555122314ab4b2a00a3540532561a20bfd71c6757a611952cdb72a008f2fcbd"
PACK = "59edd84250420340f7669128f3834227d5a3c4e092473c6392d06c35a1676af7"


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def stock_tables(pack):
    with pack.open("rb") as stream:
        require(hashlib.file_digest(stream, "sha256").hexdigest() == PACK, "Wrong 27314317 pack")
        stream.seek(0)
        reader = Path(__file__).resolve().parents[2] / "UpdateAnalyzer/tools/inspector/packreader.py"
        if not reader.is_file():
            print("Stock pack hash verified. Site enumeration skipped outside the project checkout.")
            return
        packreader = runpy.run_path(str(reader))
        index = {name: fields for name, *fields in packreader["entries"](stream)}

        def config(path):
            raw = b"".join(packreader["payload_chunks"](stream, *index[path]))
            return tomllib.loads(raw.decode("utf-8-sig"))

        rows = config("materials/materials.toml")["material"]
        names = [row["name"] for row in rows]
        defaults = [row["name"] for row in rows if row.get("default", True)]
        require(len(names) == len(set(names)) == 18, "Unexpected stock material definitions")
        for site, omitted in (("valley", {"clay", "moraine"}),
                              ("flower_hill", {"blue_ore_2", "rusty_ore_2"})):
            table = config(f"sites/{site}/{site}.toml")["site"].get("materials", defaults)
            require(len(table) == len(set(table)) == 16 and set(names) - set(table) == omitted,
                    f"Unexpected {site} table")
            print(f"{site}: {len(table)} slots, dirt ID {table.index('dirt')}, omitted {sorted(omitted)}")


def loader_limit(base):
    # Read the immediate operands of the row advance, byte-length comparison
    # and diagnostic capacity in this exact image. Do not call the fatal path.
    def operand(rva, opcode):
        prefix = bytes.fromhex(opcode)
        require(C.string_at(base + rva, len(prefix)) == prefix, f"Unexpected instruction at {rva:#x}")
        return C.c_uint32.from_address(base + rva + len(prefix)).value

    stride = operand(0x5E1FC2, "48 81 c5")
    byte_limit = operand(0x5E27A1, "48 81 7c 24 40")
    slots = operand(0x5E27B8, "41 b9")
    require(stride == 0x170 and byte_limit == stride * slots and slots == 16,
            "Material table boundary changed")
    print(f"Loader: {byte_limit} bytes / {stride} bytes per row = {slots} materials")
    return slots


def check_pool(base, slots):
    # Only use the preallocated append path and the zero-delay mask path.
    # Neither calls any imported function or needs an initialized game.
    append = C.WINFUNCTYPE(C.c_bool, C.c_void_p, C.c_void_p, C.c_void_p, C.c_uint32)(base + 0x12EB040)
    update_mask = C.WINFUNCTYPE(None, C.c_void_p, C.c_void_p)(base + 0x12F7210)
    xyz = (C.c_float * 4)(1, 2, 3, 0)
    for material in range(18):
        pool = C.create_string_buffer(0x1000)
        indices = (C.c_uint32 * 2)()
        grains = C.create_string_buffer(2 * 48)
        start = C.addressof(grains)
        end = C.addressof(indices) + C.sizeof(indices)
        struct.pack_into("<QQQ", pool, 0x2F8, C.addressof(indices), end, end)
        struct.pack_into("<QQQ", pool, 0x310, start, start, start + C.sizeof(grains))
        require(append(pool, xyz, xyz, material), f"Grain {material} refused")
        require(struct.unpack_from("<Q", pool, 0x318)[0] == start + 48 and
                struct.unpack_from("<I", grains, 12)[0] == material and
                struct.unpack_from("<Q", pool, 0xC58)[0] == 1, f"Unexpected grain {material}")
        counts = struct.unpack_from("<16I", pool, 0xC14)
        require(counts == tuple(int(i == material) for i in range(slots)),
                f"Counter mismatch for {material}: {counts}")
        for mask in (0, 1 << material, 0xFFFF):
            struct.pack_into("<I", pool, 0x68, mask)
            update_mask(pool, None)
            expected = int(material < slots and bool(mask & (1 << material)))
            require(pool.raw[0xC64] == expected, f"Presence mismatch for {material}, mask {mask:#x}")
    print("IDs 0-15 counted and detected. IDs 16-17 appended but uncounted and undetected.")


def check(game):
    require(sys.platform == "win32" and C.sizeof(C.c_void_p) == 8, "Requires Windows x64")
    exe = (game / "dirttown.exe").read_bytes()
    require(hashlib.sha256(exe).hexdigest() == EXE, "Wrong 27314317 executable")
    stock_tables(game / "data.pack")
    with tempfile.TemporaryDirectory(prefix="dirtylib-materials-") as tmp:
        copy = Path(tmp) / "dirttown.exe"
        copy.write_bytes(exe)
        kernel = C.WinDLL("kernel32", use_last_error=True)
        kernel.LoadLibraryExW.argtypes = (C.c_wchar_p, C.c_void_p, C.c_uint32)
        kernel.LoadLibraryExW.restype = C.c_void_p
        kernel.FreeLibrary.argtypes = (C.c_void_p,)
        base = kernel.LoadLibraryExW(str(copy), None, 1)  # DONT_RESOLVE_DLL_REFERENCES
        if not base:
            raise C.WinError(C.get_last_error())
        try:
            check_pool(base, loader_limit(base))
        finally:
            kernel.FreeLibrary(base)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    check(parser.parse_args().game)
