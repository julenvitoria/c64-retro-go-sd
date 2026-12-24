#!/usr/bin/env python3
"""The console's build of the emulation against esp32cbm's own, on the PC.

    make test           (builds both runners, runs this)
    python3 tests/regress.py [--keep]

It needs your own ROMs, which are not kept in the repository: build/roms
(or C64_ROMS=folder) with c64basic.rom, c64kernal.rom, c64chargen.rom and
1541.rom. So it runs on the PC only, not in GitHub's build.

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
- tape (the console's build only: esp32cbm has none): a .TAP made here in
  the KERNAL's own format, with a BASIC program that pokes 123 into 49152;
  LOAD typed, PLAY pressed, RUN once loaded: 49152 must read 123.

- states (the console's build only): the disk and the tape runs above again,
  saved half way through a load, a program and a SAVE, and one of the
  cartridges; each state loaded by a runner just started must go on exactly
  as the run it was saved in: the machine, the picture and the sound of
  every frame, and the D64 written in the end. A state cut short, changed
  or of an unknown format must be refused and the machine left as it was.

- hidden frames (the console's build only: cbm_frame_hide(), for a console
  that runs ahead): four sprites that meet each other and the text, their
  collisions printed, the disk and both cartridges, with one frame in three
  drawn: every frame's machine and sound as with all of them drawn, and the
  pictures drawn the same;

- lines skipped (the console's build only): a line is not drawn where the
  buffer already holds it, told by sums. Single points that jump 256 pixels
  from many places, a background that changes with the border's other four
  bits set, and colour memory written without end, against every line drawn
  anew: the same pictures.

The parts run at the same time, one for each CPU, each in its own folder.
Run scratch goes in build/run/regress and is deleted unless --keep.
"""
import argparse
import atexit
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
FULL = os.path.join(ROOT, "build", "cbm_host")
CROP = os.path.join(ROOT, "build", "crop", "cbm_host")
ROMS = os.environ.get("C64_ROMS") or os.path.join(ROOT, "build", "roms")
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

STARS = [
    "150 type 10 fori=0to62:poke832+i,0:next:poke832,128:poke835,64:poke838,32:poke841,16\\n",
    "300 type 20 poke2040,13:poke53281,0:poke53248,40:poke53249,200:poke53269,1\\n",
    "450 type 30 fora=0to1:poke53264,a:fori=0to30:next:next:x=(x+4)and31\\n",
    "600 type 40 poke53248,40+x:goto30\\n",
    "650 type run\\n",         # (read as the C64 reads its keys: the program runs from about 1450)
]

BORDER = [
    "150 type 10 poke53280,240:poke53281,0\\n",
    "300 type 20 fori=1to60:next:poke53281,1:fori=1to60:next:poke53281,0:goto20\\n",
    "650 type run\\n",
]

SPRITES = [
    "150 type 10 poke53281,6:fori=0to62:poke832+i,i*4:next:fori=0to3:poke2040+i,13:next\\n",
    "300 type 20 poke53269,15:poke53271,2:poke53277,4:poke53275,8\\n",
    "450 type 30 fori=0to6step2:poke53248+i,60+i*(j/9):poke53249+i,60+j/(i+1):next\\n",
    "600 type 40 printpeek(53278)peek(53279);:j=j+7:ifj>150thenj=0\\n",
    "750 type 50 goto30\\n",
    "850 type run\\n",
]

# TAP pulse lengths (cycles / 8) of the KERNAL's format: short, medium, long
S, M, L = 0x30, 0x42, 0x56


def tap_byte(b):
    """a byte as the KERNAL writes it: the new-data marker (long, medium),
    eight bits from the lowest (0: short, medium; 1: medium, short), the
    check bit (1 when the byte has an even number of ones)"""
    out = [L, M]
    for i in range(8):
        out += [M, S] if (b >> i) & 1 else [S, M]
    out += [M, S] if bin(b).count("1") % 2 == 0 else [S, M]
    return out


def tap_block(data, lead):
    """a block and its repeat: lead-in of short pulses, the countdown
    ($89-$81, the repeat's $09-$01), the bytes, their XOR, the end-of-data
    marker (long, short); 79 short pulses before the repeat, 78 after"""
    check = 0
    for b in data:
        check ^= b
    out = []
    for first in (True, False):
        out += [S] * (lead if first else 0x4F)
        for c in range(9, 0, -1):
            out += tap_byte(c | (0x80 if first else 0))
        for b in list(data) + [check]:
            out += tap_byte(b)
        out += [L, S]
    return out + [S] * 0x4E


def tap(prg, name):
    """a .TAP (version 1) holding a .PRG as SAVE would write it"""
    start = prg[0] | prg[1] << 8
    body = prg[2:]
    end = start + len(body)
    header = bytes([1, start & 255, start >> 8, end & 255, end >> 8]) + name.upper().encode().ljust(16, b" ")
    header = header.ljust(192, b" ")
    pulses = tap_block(header, 0x6A00) + tap_block(body, 0x1A00)
    data = bytes(pulses)
    return b"C64-TAPE-RAW" + bytes([1, 0, 0, 0]) + len(data).to_bytes(4, "little") + data


def basic_prg():
    """10 POKE 49152,123"""
    body = bytes([0x97]) + b" 49152,123"
    nxt = 0x0801 + 4 + len(body) + 1
    line = bytes([nxt & 255, nxt >> 8, 10, 0]) + body + b"\0"
    return bytes([0x01, 0x08]) + line + b"\0\0"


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
    bad = [f"  {name} frame {f}: {why}" for f in sorted(full) if (why := same_frame(full[f], crop[f]))]
    return bad + [f"{name}: {'OK' if not bad else 'FAILED'} ({len(full)} frames)"]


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
    # 8 KB: a screen of $A0 (solid squares), and its colours changed without
    # end, in order, to a 16 bit shift register's: lines told by them alone
    c = [0x78, 0xA9, 0x37, 0x85, 0x01, 0xA9, 0x2F, 0x85, 0x00,             # SEI; $01 = $37; $00 = $2F
         0xA9, 0x1B, 0x8D, 0x11, 0xD0, 0xA9, 0xC8, 0x8D, 0x16, 0xD0, 0xA9, 0x15, 0x8D, 0x18, 0xD0,
         0xA9, 0x01, 0x85, 0x02, 0x85, 0x03, 0xA2, 0x00, 0xA9, 0xA0,
         0x9D, 0x00, 0x04, 0x9D, 0x00, 0x05, 0x9D, 0x00, 0x06, 0x9D, 0x00, 0x07, 0xE8, 0xD0, 0xF1]
    loop = 0x8009 + len(c)
    for page in (0xD8, 0xD9, 0xDA, 0xDB):
        c += [0x46, 0x03, 0x66, 0x02, 0x90, 0x06, 0xA5, 0x03, 0x49, 0xB4, 0x85, 0x03,  # LSR 3; ROR 2; BCC; 3 ^= $B4
              0xA5, 0x02, 0x9D, 0x00, page]
    c += [0xE8, 0x4C, loop & 255, loop >> 8]
    return {"cart8k": crt([(0x8000, bytes(a))]), "cart16k": crt([(0x8000, bytes(b)), (0xA000, hi)]),
            "colours": crt([(0x8000, bytes(roml(0x8009) + bytes(c)))])}


def hashes(tag, lines, frames, env):
    """a run of the console's build: a line of sums for every frame, and what it said"""
    d = os.path.join(WORK, tag)
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, "script.txt"), "w") as o:
        o.write("".join(f"{f} {c}\n" for f, c in sorted(lines, key=lambda x: x[0])))
    env = dict(os.environ, CBM_QUIET="1", CBM_ROMS=ROMS, CBM_SCRIPT=os.path.join(d, "script.txt"),
               CBM_HASH=os.path.join(d, "hash"), CBM_WAV=os.path.join(d, "wav"), **env)
    out = subprocess.run([CROP, "c64", str(frames)], env=env, check=True, capture_output=True, text=True).stdout
    os.remove(os.path.join(d, "wav"))
    return [line.split()[1:] for line in open(os.path.join(d, "hash"))], out


def script(lines):
    return [(int(x.split(" ", 1)[0]), x.split(" ", 1)[1].rstrip("\n")) for x in lines]


def state_game(name):
    """states of the disk's run, the tape's or a cartridge's"""
    # (330, 1980: SAVE writing; 153: typing LOAD; 1100: loading)
    lines, points, frames = {
        "disk": (script(DISK), (330, 1100, 1980), 2600),
        "tape": ([(150, "type load\\n"), (150, "tape play"), (3300, "type run\\n")], (153, 1500), 3400),
        "cart8k": ([], (77,), 300)}[name]
    path = os.path.join(WORK, {"disk": "state.d64", "tape": "test.tap"}.get(name, name + ".crt"))
    env = {{"disk": "CBM_DISK8", "tape": "CBM_TAPE"}.get(name, "CBM_CART"): path}
    if name == "disk":
        run(CROP, [], [], 1, "blank", {"CBM_NEWDISK": path})
        blank = open(path, "rb").read()
    state = os.path.join(WORK, f"{name}.state")
    whole, out = hashes(f"state-{name}", lines + [(p, f"save {state}{p}") for p in points], frames, env)
    after = open(path, "rb").read()
    bad = []
    if len({w[0] for w in whole}) < frames:     # (the clock alone makes every frame's machine another)
        bad.append("the machine's sum stays the same")
    for p in points:
        if name == "disk":              # (the runner writes it back at its end: blank when saved)
            open(path, "wb").write(blank)
        part, out = hashes(f"state-{name}-{p}", [(3, f"load {state}{p}")] +
                           [(f - p + 3, c) for f, c in lines if f >= p], frames - p + 3, env)
        if "load 0" not in out or part[3:] != whole[p:]:
            bad.append(f"{p}: {out.strip()[-40:]}")
        elif open(path, "rb").read() != after:
            bad.append(f"{p}: another D64")
    return [f"states, {name}: {'OK' if not bad else 'FAILED ' + ', '.join(bad)} ({len(points)})"]


def state_refused():
    env = {"CBM_CART": os.path.join(WORK, "cart8k.crt")}
    state = os.path.join(WORK, "refused.state")
    hashes("state-good", [(77, f"save {state}")], 80, env)
    good = open(state, "rb").read()
    flipped = bytearray(good)
    flipped[len(good) // 2] ^= 1
    wrong = {"cut": (good[:-5], 2), "changed": (bytes(flipped), 2), "empty": (b"", 2),
             "older": (good[:8] + b"\2" + good[9:], 3)}
    plain, out = hashes("state-plain", [], 60, env)
    said = []
    for what, (data, code) in wrong.items():
        p = os.path.join(WORK, "wrong." + what)
        open(p, "wb").write(data)
        got, out = hashes("state-" + what, [(30, "load " + p)], 60, env)
        if f"load {code}" not in out or got != plain:
            said.append(f"states, {what}: FAILED ({out.strip()[-40:]})")
    return said + ["states refused: " + ("OK" if not said else "FAILED")]


def hidden(name):
    path = os.path.join(WORK, "hidden.d64")
    lines, frames, env = {
        "sprites": (script(SPRITES), 2600, {}),
        "disk": (script(DISK), 2600, {"CBM_NEWDISK": path, "CBM_DISK8": path}),
        "cart8k": ([], 300, {"CBM_CART": os.path.join(WORK, "cart8k.crt")}),
        "cart16k": ([], 300, {"CBM_CART": os.path.join(WORK, "cart16k.crt")})}[name]
    whole, out = hashes(f"shown-{name}", lines, frames, env)
    part, out = hashes(f"hidden-{name}", lines, frames, dict(env, CBM_HIDE="3"))
    bad = [f for f in range(frames) if whole[f][0] != part[f][0] or whole[f][2] != part[f][2] or
           (f % 3 == 0 and whole[f][1] != part[f][1])]
    return [f"hidden frames, {name}: {'OK' if not bad else f'FAILED from frame {bad[0]}'} ({frames})"]


def skipped(name):
    lines, frames, least = {"points": (STARS, 2400, 16), "border": (BORDER, 1400, 2), "colours": ([], 2400, 700)}[name]
    env = {"CBM_HASH_STATE": "0"}
    if name == "colours":
        env["CBM_CART"] = os.path.join(WORK, "colours.crt")
    skip, out = hashes(f"skip-{name}", script(lines), frames, env)
    drawn, out = hashes(f"drawn-{name}", script(lines), frames, dict(env, CBM_REDRAW="1"))
    bad = [f for f in range(frames) if skip[f][1] != drawn[f][1]]
    moved = len({w[1] for w in drawn[frames * 2 // 3:]})
    ok = not bad and moved >= least
    return [f"lines skipped, {name}: {'OK' if ok else f'FAILED, {len(bad)} pictures, {moved} different'} ({frames} frames)"]


def screen():
    full = run(FULL, SCREEN, SCREEN_SHOTS, max(SCREEN_SHOTS) + 1, "screen-full")
    crop = run(CROP, SCREEN, SCREEN_SHOTS, max(SCREEN_SHOTS) + 1, "screen-crop")
    return compare("screen", full, crop)


def disk():
    shots, d64 = [], []
    for tag, binary in (("disk-full", FULL), ("disk-crop", CROP)):
        path = os.path.join(WORK, tag + ".d64")
        shots.append(run(binary, DISK, DISK_SHOTS, max(DISK_SHOTS) + 1, tag, {"CBM_NEWDISK": path, "CBM_DISK8": path}))
        d64.append(open(path, "rb").read())
    return compare("disk", *shots) + [
        f"disk written: {'OK, the same D64' if d64[0] == d64[1] else 'FAILED, the D64s differ'}"]


def cart(name):
    env = {"CBM_CART": os.path.join(WORK, name + ".crt")}
    return compare(name, *(run(binary, [], CART_SHOTS, max(CART_SHOTS) + 1, f"{name}-{tag}", env)
                           for tag, binary in (("full", FULL), ("crop", CROP))))


def tape():
    d = os.path.join(WORK, "tape")
    os.makedirs(d)
    with open(os.path.join(d, "script.txt"), "w") as o:
        o.write("150 type load\\n\n150 tape play\n3300 type run\\n\n3400 peek c000\n")
    env = dict(os.environ, CBM_QUIET="1", CBM_ROMS=ROMS, CBM_SCRIPT=os.path.join(d, "script.txt"),
               CBM_TAPE=os.path.join(WORK, "test.tap"))
    out = subprocess.run([CROP, "c64", "3401"], env=env, check=True, capture_output=True, text=True).stdout
    return [f"tape: {'OK, loaded and run' if '$C000 = $7B' in out else 'FAILED: ' + out.strip()[-80:]}"]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--keep", action="store_true", help="keep build/run/regress")
    a = ap.parse_args()
    for b in (FULL, CROP):
        if not os.path.exists(b):
            sys.exit(f"{b} missing: make && make CROP=1 BUILD=build/crop (make test does both)")
    if not os.path.exists(os.path.join(ROMS, "c64kernal.rom")):
        sys.exit(f"ROMs missing: put your own c64basic.rom, c64kernal.rom, c64chargen.rom and 1541.rom "
                 f"in {ROMS} (or C64_ROMS=folder); tools/check_roms.py checks them")
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK)
    if not a.keep:
        atexit.register(shutil.rmtree, WORK, True)
    for name, image in carts().items():
        open(os.path.join(WORK, name + ".crt"), "wb").write(image)
    open(os.path.join(WORK, "test.tap"), "wb").write(tap(basic_prg(), "regress"))

    jobs = [(screen,), (disk,), (cart, "cart8k"), (cart, "cart16k"), (tape,),
            (state_game, "disk"), (state_game, "tape"), (state_game, "cart8k"), (state_refused,),
            (hidden, "sprites"), (hidden, "disk"), (hidden, "cart8k"), (hidden, "cart16k"),
            (skipped, "points"), (skipped, "border"), (skipped, "colours")]
    ok = True
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        for said in pool.map(lambda job: job[0](*job[1:]), jobs):
            for line in said:
                print(line, flush=True)
                ok &= "FAILED" not in line
    print("ALL OK" if ok else "FAILED")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
