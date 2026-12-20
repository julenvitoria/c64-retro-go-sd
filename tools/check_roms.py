#!/usr/bin/env python3
"""Check your C64 ROM files for this core: which ROM each one is, whether the
core can use it, and the name to give it in /bios/c64 on the SD card.

    python3 tools/check_roms.py FILE_OR_FOLDER...
    python3 tools/check_roms.py --make OUT_DIR FILE_OR_FOLDER...

It only reads the files you give it (nothing is downloaded or sent). Each
file is identified by its SHA-1 (CRC32 and MD5 are printed too). With
--make, the usable ones are written to OUT_DIR under the core's names
(basic.rom, kernal.rom, chargen.rom, 1541.rom): a C64C's combined 16 KB ROM
is split into BASIC and KERNAL, and the 1541's two 8 KB halves are joined.
OUT_DIR can be the card's /bios/c64 folder.

The table is docs/roms.md's. "tested": run on this core (tests/regress.py,
then disks, tapes, programs and cartridges); "MAME": the hash is from
MAME's lists, not tried here.
"""
import argparse
import hashlib
import os
import sys
import zlib

# status: best (recommended), ok (works), poor (works, not advised),
# no (the core cannot use it as it is), part (a piece to join or split)
ROMS = {
    # BASIC
    "79015323128650c742a3694c9429aa91f355905e": ("basic", "BASIC V2 901226-01 (the only one)", "best", "tested"),
    # KERNAL
    "1d503e56df85a62fee696e7618dc5b4e781df1bb": ("kernal", "KERNAL rev. 3, 901227-03", "best", "tested"),
    "0e2e4ee3f2d41f00bed72f9ab588b83e306fdb13": ("kernal", "KERNAL rev. 2, 901227-02", "ok", "tested"),
    "87cc04d61fc748b82df09856847bb5c2754a2033": ("kernal", "KERNAL rev. 1, 901227-01 (1982, NTSC): tapes do not load", "poor", "tested"),
    "aa136e91ecf3c5ac64f696b3dbcbfc5ba0871c98": ("kernal", "SX-64 KERNAL 251104-04: no tape, white screen", "poor", "tested"),
    "6c4fa9465f6091b174df27dfe679499df447503c": ("kernal", "Educator 64 (4064) KERNAL 901246-01: black and white screen", "poor", "tested"),
    "4ff0f11e80f4b57430d8f0c3799ed0f0e0f4565d": ("kernal", "Japanese KERNAL 906145-02 (goes with the Japanese CHARGEN)", "poor", "tested"),
    "3ad6cc1837c679a11f551ad1cf1a32dd84ace719": ("kernal", "C64 Games System KERNAL 390852-01: no BASIC, so disks, tapes and programs do not start", "no", "tested"),
    "e4f52d9b36c030eb94524eb49f6f0774c1d02e5e": ("kernal", "Swedish KERNAL", "poor", "MAME"),
    # CHARGEN
    "adc7c31e18c7c7413d54802ef2f4193da14711aa": ("chargen", "CHARGEN 901225-01", "best", "tested"),
    "0fad19dbcdb12461c99657b2979dbb5c2e47b527": ("chargen", "Japanese CHARGEN 906143-02", "poor", "tested"),
    "4f57259fff9ef1963a4e87165a6f35ca23864c76": ("chargen", "Spanish C64C CHARGEN 325056-03", "poor", "MAME"),
    "446ae58f7110d74d434301491209299f66798d8a": ("chargen", "Swedish CHARGEN", "poor", "MAME"),
    "20df25e0ba1c88f31689c1521397c96968967fac": ("chargen", "Swedish CHARGEN (alt.)", "poor", "MAME"),
    # 1541 DOS, whole (16 KB)
    "ab16f56989b27d89babe5f89c5a8cb3da71a82f0": ("1541", "1541 DOS 325302-01 + 901229-05 (also the 1541-II's 355640-01)", "best", "tested"),
    "d3b78c3dbac55f5199f33f3fe0036439811f7fb3": ("1541", "1541-II DOS 251968-03", "ok", "tested"),
    "8e893932de8cce244117fcea4c46b7c39c6a7765": ("1541", "1541C DOS 251968-01", "ok", "MAME"),
    "38a7a489c7bbc8661cf63476bf1eb07b38b1c704": ("1541", "1541C DOS 251968-02", "ok", "MAME"),
    # 1541 DOS halves (8 KB): the lower one and one of the upper ones make it
    "8e0547430135ba462525c224e76356bd3d430f11": ("1541-lo", "1541 DOS lower half 325302-01 ($C000)", "part", "MAME"),
    "7a1054c6156b51c25410caec0f609efb079d3a77": ("1541-hi", "1541 DOS upper half 901229-01 ($E000)", "part", "MAME"),
    "91321142e226168b1139c30c83896933f317d000": ("1541-hi", "1541 DOS upper half 901229-02 ($E000)", "part", "MAME"),
    "03d17bd745066f1ead801c5183ac1d3af7809744": ("1541-hi", "1541 DOS upper half 901229-03 ($E000)", "part", "MAME"),
    "c67f13f13305e4e2100b7f79b6ca2089af07289f": ("1541-hi", "1541 DOS upper half 901229-04 ($E000)", "part", "MAME"),
    "f5d60777440829e46dc91285e662ba072acd2d8b": ("1541-hi", "1541 DOS upper half 901229-05 ($E000)", "part", "tested"),
    "c7f94f4f51d6de4cdc21ecbb7e57bb209f0530c0": ("1541-hi", "1541 DOS upper half 901229-06 ($E000)", "part", "MAME"),
    # C64C: BASIC and KERNAL rev. 3 in one 16 KB chip
    "765372a0e16cbb0adf23a07b80f6b682b39fbf88": ("basic+kernal", "C64C BASIC + KERNAL 251913-01 (BASIC V2 and KERNAL rev. 3 in one chip)", "part", "tested"),
}

NAMES = {"basic": "basic.rom", "kernal": "kernal.rom", "chargen": "chargen.rom", "1541": "1541.rom"}
SIZES = {8192: "BASIC or KERNAL (8 KB)", 4096: "CHARGEN (4 KB)", 16384: "1541 DOS (16 KB)"}
STATUS = {"best": "recommended", "ok": "works", "poor": "works, not advised",
          "no": "the core cannot use it", "part": "a piece: see --make"}
RANK = {"best": 0, "ok": 1, "poor": 2}


def files_of(paths):
    """the files given, and those of the folders given that have a ROM's size"""
    for p in paths:
        if os.path.isdir(p):
            for n in sorted(os.listdir(p)):
                f = os.path.join(p, n)
                if os.path.isfile(f) and os.path.getsize(f) in SIZES:
                    yield f
        else:
            yield p


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--make", metavar="OUT_DIR", help="write the usable ROMs here under the core's names")
    ap.add_argument("paths", nargs="+")
    a = ap.parse_args()

    found = {}          # role -> (rank, data, what)
    lo = hi = None
    for path in files_of(a.paths):
        data = open(path, "rb").read()
        sha1 = hashlib.sha1(data).hexdigest()
        print(f"{path}\n  {len(data)} bytes  crc32 {zlib.crc32(data):08x}  sha1 {sha1}  md5 {hashlib.md5(data).hexdigest()}")
        if sha1 not in ROMS:
            guess = SIZES.get(len(data), "not a C64 ROM's size")
            print(f"  unknown: not in the table ({guess}; a modified or bad dump?)")
            continue
        role, what, status, source = ROMS[sha1]
        print(f"  {what}\n  {STATUS[status]}" + ("" if source == "tested" else " (hash from MAME's lists, not tried here)"))
        if status in RANK:
            print(f"  on the card: /bios/c64/{NAMES[role]}")
            if role not in found or RANK[status] < found[role][0]:
                found[role] = (RANK[status], data, what)
        elif role == "basic+kernal":
            print("  on the card: split it: its first 8 KB as basic.rom, the rest as kernal.rom (--make does it)")
            for r, part in (("basic", data[:8192]), ("kernal", data[8192:])):
                if r not in found or found[r][0] > 0:
                    found[r] = (0, part, f"{what}, {r} part")
        elif role == "1541-lo":
            lo = data
        elif role == "1541-hi":
            if hi is None or "901229-05" in what:
                hi = data
    if lo and hi and "1541" not in found:
        found["1541"] = (0, lo + hi, "1541 DOS from its two halves")
        print("\nThe 1541's two halves make its 16 KB ROM: /bios/c64/1541.rom (--make joins them)")

    print("\nFor the core:")
    for role in ("basic", "kernal", "chargen", "1541"):
        if role in found:
            print(f"  {NAMES[role]:12} {found[role][2]}")
        else:
            need = "only for disks" if role == "1541" else "needed"
            print(f"  {NAMES[role]:12} missing ({need})")

    if a.make:
        os.makedirs(a.make, exist_ok=True)
        for role, (_, data, what) in found.items():
            out = os.path.join(a.make, NAMES[role])
            with open(out, "wb") as f:
                f.write(data)
            print(f"written: {out}")
    return 0 if all(r in found for r in ("basic", "kernal", "chargen")) else 1


if __name__ == "__main__":
    sys.exit(main())
