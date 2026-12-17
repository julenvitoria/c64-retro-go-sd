#!/usr/bin/env python3
"""The C64's and the 1541's ROMs, for the PC runs and the tests.

    python3 tools/fetch_roms.py [--out build/roms] [--frodo PATH]

The ROMs are Commodore's and are not kept in this repository. Frodo
(github.com/cebix/frodo4) carries them in its sources as C arrays; this
reads those (from a local checkout with --frodo, else from GitHub at a fixed
commit) and writes the files esp32cbm's desktop runner loads (CBM_ROMS):
c64basic.rom, c64kernal.rom, c64chargen.rom, 1541.rom.
"""
import argparse
import os
import re
import urllib.request

FRODO_COMMIT = "59f096d08ff483dd1826bdb4e36d9ff26a384e90"
ROMS = [("Basic_ROM.h", "c64basic.rom", 8192), ("Kernal_ROM.h", "c64kernal.rom", 8192),
        ("Char_ROM.h", "c64chargen.rom", 4096), ("1541_ROM.h", "1541.rom", 16384)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "build", "roms"))
    ap.add_argument("--frodo", help="a frodo4 checkout (else GitHub)")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    for hdr, name, size in ROMS:
        if a.frodo:
            text = open(os.path.join(a.frodo, "src", hdr), encoding="utf-8").read()
        else:
            url = f"https://raw.githubusercontent.com/cebix/frodo4/{FRODO_COMMIT}/src/{hdr}"
            text = urllib.request.urlopen(url, timeout=60).read().decode("utf-8")
        body = text[text.index("{") + 1:text.rindex("}")]
        data = bytes(int(x, 16) for x in re.findall(r"0x[0-9a-fA-F]{2}", body))
        if len(data) != size:
            raise SystemExit(f"{hdr}: {len(data)} bytes, not {size}")
        with open(os.path.join(a.out, name), "wb") as f:
            f.write(data)
        print(f"{name}: {size} bytes")


if __name__ == "__main__":
    main()
