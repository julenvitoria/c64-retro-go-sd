#!/usr/bin/env python3
"""The console's build of the emulation against esp32cbm's own, on the PC.

    make test           (builds both runners, fetches the ROMs, runs this)
    python3 tests/regress.py [--keep]

build/cbm_host is esp32cbm as vendored with every console define off;
build/crop/cbm_host is built as the console builds it (make CROP=1): the
320 x 240 frame drawn into two buffers in turn, disks made a track at a
time, cartridges read in place. Both run the same scripts and must agree:

- screen: a BASIC program that scrolls the screen and moves a sprite; the
  console's frame must be exactly the 320 x 240 middle of the whole
  picture, every time;
- disk: a program typed, saved to a new disk, loaded back, run, a second
  save, the directory listed; the same screens, and the written D64 the
  same byte for byte;
- cartridges: two made here (no game is kept in the repository): an 8 KB
  one and a 16 KB one, each changing the border colours as fast as it can
  (the 16 KB one from code in ROMH); the same screens.

Run scratch goes in build/run/regress and is deleted unless --keep.
"""
import argparse
import atexit
import os
import shutil
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
FULL = os.path.join(ROOT, "build", "cbm_host")
CROP = os.path.join(ROOT, "build", "crop", "cbm_host")
ROMS = os.path.join(ROOT, "build", "roms")
WORK = os.path.join(ROOT, "build", "run", "regress")

# where the console's frame is in the whole picture (cbm.h's defaults), and
# the runner's screenshots doubling both
FRAME_W, FRAME_H, FRAME_X0, FRAME_Y0 = 320, 240, 40, 23

SCREEN = [
    "150 type 10 poke53281,6:fori=0to62:poke832+i,255:next:poke2040,13:poke53269,1\\n",
    "300 type 20 poke53248,100:poke53287,7:poke53280,2\\n",
    "450 type 30 forj=1to200:poke53249,40+j/4:printchr$(205.5+rnd(1));:next:goto30\\n",
    "650 type run\\n",
]
SCREEN_SHOTS = [900, 1001, 1102, 1500, 1999]

DISK = [
    "150 type 10 for i=1 to 200:print i;:next\\n",
    "170 type 20 print \"done\"\\n",
    "190 type save \"test\",8\\n",
    "900 type new\\n",
    "920 type load \"test\",8\\n",
    "1600 type run\\n",
    "1850 type save \"test2\",8\\n",
    "2600 type load \"$\",8\\n",
    "3000 type list\\n",
]
DISK_SHOTS = [1000, 1800, 3200]

CART_SHOTS = [100, 201, 302]


def ppm(path):
    data = open(path, "rb").read()
    magic, dims, depth, pixels = data.split(b"\n", 3)
    w, h = map(int, dims.split())
    return w, h, pixels


def run(binary, script_lines, shots, frames, tag, env_extra=None):
    d = os.path.join(WORK, tag)
    os.makedirs(d, exist_ok=True)
    lines = list(script_lines) + [f"{f} shot {d}/{f}.ppm\n" for f in shots]
    with open(os.path.join(d, "script.txt"), "w") as o:
        o.write("".join(line if line.endswith("\n") else line + "\n" for line in lines))
    env = dict(os.environ, CBM_QUIET="1", CBM_ROMS=ROMS, CBM_SCRIPT=os.path.join(d, "script.txt"))
    env.update(env_extra or {})
    subprocess.run([binary, "c64", str(frames)], env=env, check=True, stdout=subprocess.DEVNULL)
    return {f: os.path.join(d, f"{f}.ppm") for f in shots}


def same_frame(full_shot, crop_shot):
    """the crop runner's picture is the middle of the full one's (both doubled)"""
    W, H, F = ppm(full_shot)
    w, h, C = ppm(crop_shot)
    if (w, h) != (FRAME_W * 2, FRAME_H * 2):
        return f"crop picture {w}x{h}"
    for y in range(h):
        fy = y + FRAME_Y0 * 2
        a = F[(fy * W + FRAME_X0 * 2) * 3:(fy * W + FRAME_X0 * 2 + w) * 3]
        if a != C[y * w * 3:(y + 1) * w * 3]:
            return f"row {y // 2} differs"
    return None


def compare(name, full, crop):
    bad = 0
    for f in sorted(full):
        why = same_frame(full[f], crop[f])
        if why:
            print(f"  {name} frame {f}: {why}")
            bad += 1
    print(f"{name}: {'OK' if not bad else 'FAILED'} ({len(full)} frames)")
    return bad == 0


def crt(chips):
    """a .CRT, type 0, EXROM/GAME as a 8 KB (exrom low) or 16 KB (both low)
    cartridge would set them"""
    head = bytearray(b"C64 CARTRIDGE   " + bytes(48))
    head[0x13] = 0x40                       # header length
    head[0x14], head[0x15] = 1, 0           # version 1.0
    head[0x18] = 0                          # EXROM low: a cartridge
    head[0x19] = 0 if len(chips) > 1 else 1 # GAME low too for 16 KB
    head[0x20:0x20 + 9] = b"REGRESS\0\0"
    out = bytes(head)
    for load, data in chips:
        data = data.ljust(0x2000, b"\xff")
        out += b"CHIP" + (0x10 + len(data)).to_bytes(4, "big") + (0).to_bytes(2, "big") + \
            (0).to_bytes(2, "big") + load.to_bytes(2, "big") + len(data).to_bytes(2, "big") + data
    return out


def roml(entry):
    """ROML with the autostart signature, cold and warm start at entry"""
    code = bytearray(entry.to_bytes(2, "little") * 2 + b"\xc3\xc2\xcd80")
    return code


def carts():
    # 8 KB: SEI; loop: INC $D020; JMP loop
    a = roml(0x8009) + bytes([0x78, 0xEE, 0x20, 0xD0, 0x4C, 0x0A, 0x80])
    # 16 KB: SEI; JMP $A000 -- at $A000: loop: INC $D020; INC $D021; JMP loop
    b = roml(0x8009) + bytes([0x78, 0x4C, 0x00, 0xA0])
    hi = bytes([0xEE, 0x20, 0xD0, 0xEE, 0x21, 0xD0, 0x4C, 0x00, 0xA0])
    return {"cart8k": crt([(0x8000, bytes(a))]), "cart16k": crt([(0x8000, bytes(b)), (0xA000, hi)])}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--keep", action="store_true", help="keep build/run/regress")
    a = ap.parse_args()
    for b in (FULL, CROP):
        if not os.path.exists(b):
            sys.exit(f"{b} missing: make && make CROP=1 BUILD=build/crop (make test does both)")
    if not os.path.exists(os.path.join(ROMS, "c64kernal.rom")):
        sys.exit("ROMs missing: make roms")
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK)
    if not a.keep:
        atexit.register(shutil.rmtree, WORK, True)
    ok = True

    full = run(FULL, SCREEN, SCREEN_SHOTS, max(SCREEN_SHOTS) + 1, "screen-full")
    crop = run(CROP, SCREEN, SCREEN_SHOTS, max(SCREEN_SHOTS) + 1, "screen-crop")
    ok &= compare("screen", full, crop)

    disks = {}
    for tag, binary in (("disk-full", FULL), ("disk-crop", CROP)):
        disk = os.path.join(WORK, tag + ".d64")
        disks[tag] = disk
        shots = run(binary, DISK, DISK_SHOTS, max(DISK_SHOTS) + 1, tag,
                    {"CBM_NEWDISK": disk, "CBM_DISK8": disk})
        if tag == "disk-full":
            full = shots
        else:
            crop = shots
    ok &= compare("disk", full, crop)
    same_disk = open(disks["disk-full"], "rb").read() == open(disks["disk-crop"], "rb").read()
    print(f"disk written: {'OK, the same D64' if same_disk else 'FAILED, the D64s differ'}")
    ok &= same_disk

    for name, image in carts().items():
        path = os.path.join(WORK, name + ".crt")
        open(path, "wb").write(image)
        full = run(FULL, [], CART_SHOTS, max(CART_SHOTS) + 1, name + "-full", {"CBM_CART": path})
        crop = run(CROP, [], CART_SHOTS, max(CART_SHOTS) + 1, name + "-crop", {"CBM_CART": path})
        ok &= compare(name, full, crop)

    print("ALL OK" if ok else "FAILED")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
