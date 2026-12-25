#!/usr/bin/env python3
"""Copy the Commodore emulation the console core builds into third_party/.

    python3 tools/vendor_cbm.py --cbm PATH_TO_ESP32CBM --emu PATH_TO_ESP32EMU

PATH_TO_ESP32CBM is a clone of github.com/rlucencic/esp32cbm, PATH_TO_ESP32EMU
one of github.com/rlucencic/esp32emu (both MIT, Robert Lucencic).

What is copied:

- third_party/cbm: esp32cbm's components/cbm -- the C64 (and C128): its
  6510, VIC-II, SID, CIAs, the 1541/1571 drives whole (their 6502s, VIAs,
  GCR), cartridges, PRG/T64 -- platform independent C, with host/ (its
  desktop runner, which tests/ and the PC build here use).
- third_party/esp32emu: the runtime pieces it builds on -- the 6502 core
  (m6502), the Z80 (the C128's), the debugger hooks (emudbg) and the
  directory reader for "blocks free" (diskspace).

Not copied: the ESP32 board code (esp32cbm's main/, esp32emu's boards,
display, network...).

third_party/UPSTREAM records the commits. Then patches/*.patch are applied,
in name order: what the console needs changed, most of it behind defines that
are off by default (the entries that name none are in every build). To change
one: edit third_party/, then write the patch again
from the pristine copy (git diff <the vendoring commit> -- third_party/cbm
third_party/esp32emu).

patches/cbm-console.patch:
- CBM_LAZY_GCR: a disk's GCR tracks made when the head comes to them, two
  at a time, instead of the whole disk at insertion (252 KB for a D64);
  a track the drive wrote is decoded back into the image as it is let go
  (and a G64's written to its file); a D64 is read straight into its image,
  a G64 only for its table. Saves, loads and the directory checked to give
  the same screens and the same written D64 as without it.
- CBM_FRAME_CROP: a 320 x 240 frame (CBM_FRAME_W/H from x CBM_FRAME_X0,
  y CBM_FRAME_Y0 of the 400 x 300 picture) instead of the whole picture:
  the rows and columns left out are still drawn (sprite collisions) but
  never converted. The frame can be two buffers drawn into in turn (a
  display's front and back: cbm_frame_target()), each with its own line
  hashes and keys, so the VIC draws straight into the LCD and a line is
  skipped only when that buffer already holds it. `make CROP=1` builds the
  PC runner that way, alternating two buffers; its screenshots match that
  part of the whole picture's. cbm_frame_shift() moves the frame up or
  down the picture at run time (the console's pause menu: 40 lines of the
  lower border for a game with sprites there). cbm_frame_hide(): frames for
  nobody to see (the console at a Speed over 1x) draw nothing and leave the
  buffer, its hashes and its keys as they are; only what the machine can
  tell is worked out (the border's flip-flops, sprite collisions, the
  graphics under a sprite that has not met them yet). tests/regress.py: the
  same machine and sound in every frame with two in three hidden.
- vic.c: the sums that tell a line the buffer already holds (its key, its
  pixels) turn before each word is mixed in. Multiplying takes a difference
  upwards only: in the top byte of a word (every fourth pixel) it had 8 bits
  left to be told by, and a point that moved now and then stayed on the
  screen where it had been, or went missing (ZYRON's stars, some frames of
  Robocop 2). The key takes the colour registers' low four bits: the
  others, which a loader's INC $D020 leaves set, hid a change of the next
  colour (the background's) until the line was drawn for another reason.
- vic.c: sprites drawn, and their collisions found, by masks, four pixels a
  word, instead of a pixel at a time: the same pixels, $D01E and $D01F.
- CBM_CART_IN_PLACE: a .CRT's banks read where the file is (pointers into
  it: cbm_cart_insert_image() takes a console's file mapped from flash;
  cbm_cart_insert() keeps the file it read) instead of copied into 64
  banks of 16 KB -- a megabyte for any cartridge. A chip under 8 KB is
  copied out, padded with $FF. Eleven cartridges give the same screens.
- CBM_TAPE: the hooks for a datasette (the core's own src/tape.c): the
  6510's port reads PLAY on bit 4 and runs the motor from bit 5, the
  tape's next pulse is one more event of the run loop, and each pulse a
  falling edge on CIA 1's FLAG (cia_flag_in()) at its cycle.
- CBM_STATE: save states (the core's own src/state.c): each module's
  values handed over one by one (vic_state(), drives_state() ...), no
  addresses, so a state loads in any later build and under any firmware.
  tests/regress.py loads some in a runner just started: every frame's
  machine, picture and sound go on the same.
- vic.c: a sprite in the upper or lower border met the graphics of the last
  line drawn before it (its priority and $D01F): there are none there. It
  also depended on which lines had been skipped, so a loaded state's first
  frame could differ.
- cbm.c: a frame starts where the last one ends, exactly 19,656 cycles on,
  not where its last instruction did: timers set against the raster stay in
  step with it (Edge of Disgrace jammed the CPU about 9 minutes in).
- vic.c: an instruction that starts at a line's last cycles reads the next
  line's number in $D011 and $D012: the counter has moved on by then.
- CBM_NO_HOST_DIAG: vic.c's host diagnostics (CBM_VIC_DIAG, a getenv and
  counters on every line and register write) left out of a build that is
  neither the ESP32's nor the PC runner's.
- CBM_SID_EVENTS=N: the SID's event queue N writes long instead of 8192
  (128 KB; the console drains it every frame: 2048, 32 KB), and cbm_init()
  failing when the sound is on and the queue could not be had -- it ran
  on, every write to the SID dropped, silent.
- sid.c: the filter's cutoff stops lower at resonance 0 and 1, where the
  filter ran away to infinity (from 5.3 kHz up at resonance 0) and any tune
  that used it afterwards was silent: Little Sara Sister 2's game over. A
  state saved like that loads with the filter empty. tests/sid_test.c.
- M6502_SOFT_INLINE: the 6502 core's helpers plain `static inline`, not
  always_inline: GCC makes it 45 KB on the console instead of 177 (it
  fits the ITCM; the PC runner's screens are the same).
- CBM_IEC_EXACT: the serial bus seen at the cycle of each access, in both
  directions. The drive runs whole instructions and the last one can end
  some cycles past the computer's read: the computer saw a write the drive
  made after it (VIA 1 port B), and the drive saw the computer's changes
  only between its instructions, not up to the cycle of its read. Each
  side now sees what the other wrote before that cycle (a write seen from
  the next one). Winter Games' fast loader lost 5.8 % of its bytes.
- CBM_EJECT_BEFORE_LOAD: cbm_disk_insert() takes the disk there out
  (written back) before it reads the new one, which upstream does after:
  a console's heap does not hold two images at once (a D71 is 349,696 B).
"""
import argparse
import os
import shutil
import subprocess
import sys

EMU_COMPONENTS = ["m6502", "z80", "emudbg", "diskspace"]


def git_head(path):
    try:
        return subprocess.check_output(["git", "-C", path, "rev-parse", "HEAD"], text=True).strip()
    except (OSError, subprocess.CalledProcessError):
        return "unknown"


def copy_tree(src, dst):
    shutil.copytree(src, dst, ignore=shutil.ignore_patterns("build", "*.o", "CMakeLists.txt", "Kconfig*"))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--cbm", required=True, help="an esp32cbm checkout")
    ap.add_argument("--emu", required=True, help="an esp32emu checkout")
    ap.add_argument("--dest", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "third_party"))
    a = ap.parse_args()
    cbm, emu, dest = (os.path.abspath(p) for p in (a.cbm, a.emu, a.dest))
    if not os.path.exists(os.path.join(cbm, "components", "cbm", "cbm.c")):
        sys.exit(f"{cbm}: not an esp32cbm checkout")
    if not os.path.exists(os.path.join(emu, "components", "m6502", "m6502.c")):
        sys.exit(f"{emu}: not an esp32emu checkout")

    for sub in ("cbm", "esp32emu"):
        shutil.rmtree(os.path.join(dest, sub), ignore_errors=True)
    copy_tree(os.path.join(cbm, "components", "cbm"), os.path.join(dest, "cbm"))
    shutil.copyfile(os.path.join(cbm, "LICENSE"), os.path.join(dest, "cbm", "LICENSE"))
    for c in EMU_COMPONENTS:
        copy_tree(os.path.join(emu, "components", c), os.path.join(dest, "esp32emu", c))
    shutil.copyfile(os.path.join(emu, "LICENSE"), os.path.join(dest, "esp32emu", "LICENSE"))

    root = os.path.abspath(os.path.join(dest, ".."))
    pdir = os.path.join(root, "patches")
    for p in sorted(os.listdir(pdir)) if os.path.isdir(pdir) else []:
        if p.endswith(".patch"):
            subprocess.check_call(["patch", "-p1", "-s", "-d", root, "-i", os.path.join(pdir, p)])
            print(f"applied {p}")
    with open(os.path.join(dest, "UPSTREAM"), "w") as o:
        o.write("# written by tools/vendor_cbm.py\n")
        o.write(f"esp32cbm https://github.com/rlucencic/esp32cbm {git_head(cbm)}\n")
        o.write(f"esp32emu https://github.com/rlucencic/esp32emu {git_head(emu)}\n")
    print(f"vendored into {dest}")


if __name__ == "__main__":
    main()
