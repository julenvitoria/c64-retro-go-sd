# How it works and how to build it

**English** | [Español](technical.es.md) · [Back to the README](../README.md)

## The emulation

The emulation is [esp32cbm](https://github.com/rlucencic/esp32cbm), Robert
Lucencic's C64 for the ESP32: a 6510 exact to the bus cycle, the VIC-II, the
SID, both CIAs and a real 1541 drive with its own 6502, so fast loaders and
most copy protections work as on the machine. It is trimmed to fit the
console's memory and checked against the original on the PC, and its timing
against [VICE](https://vice-emu.sourceforge.io).

- **Picture:** the 320 x 200 screen and 40 lines of border (20 above and 20
  below, or as the pause menu's *Screen* puts them), 320 x 240, one to one.
  The side borders are left out. The panel is switched to 50.125 Hz, the PAL
  C64's own rate, so scrolling is smooth and a frame has its whole 20 ms.
- **Sound:** the SID at 31200 Hz, at its own pitch: the resampler follows
  the sound's clock against the panel's.
- **Speed:** a PAL C64, 50.125 frames a second. At another *Speed*, or in a
  load that Fast disk or Fast tape hurries
  ([`port/speed.h`](../port/speed.h)), each refresh of the panel is worth so
  many C64 frames: one of them at most is drawn, and the others only worked
  out as far as the machine can tell (sprite collisions, not pixels), so 2x
  costs less than twice 1x. The SID's samples are played at the speed reached.
- **Pause menu:** it draws over both of the LCD's buffers, so the frame is
  kept aside while it is open (4 bits a pixel, 38 KB of the heap): it is what
  shows behind the menu and in the preview of a state saved from it.
- **Save states:** a state is the machine's values one by one, module by module
  (`src/state.c`): no addresses and none of the core's own memory, so it
  loads under any firmware and in later versions of the core, and the PC's
  runner loads the console's. About 70 KB; 260 KB with a disk, 430 KB with a
  double-sided one, 90 KB with a .G64. It holds the disk as the drive had it,
  and is for its own game only. A state of v0.1.6 or older (the core's memory
  as it was) is refused.
- **Not yet:** saving to tape, the C128.

## Building

```
make            # build/cbm_host: the emulation on the PC, without a window
make test       # the console's build of it against esp32cbm's, screens and disks
make -C port    # port/c64.bin, with Arm's toolchain (GCC_PATH=...)
```

`make test` needs your own ROMs in `build/roms` (`c64basic.rom`,
`c64kernal.rom`, `c64chargen.rom`, `1541.rom`; or `C64_ROMS=folder`). None
are kept in the repository or fetched, so GitHub's build runs `make runners`
and the console core, not the tests.

## The code

- [`third_party/`](../third_party): esp32cbm's emulation and esp32emu's 6502
  as upstream has them ([`tools/vendor_cbm.py`](../tools/vendor_cbm.py)),
  plus [`patches/cbm-console.patch`](../patches/cbm-console.patch): most of
  it behind defines that are off by default -- disks made a track at a time
  (252 KB less for a D64), the 320 x 240 frame drawn straight into the LCD,
  cartridges read in place, the datasette's hooks -- and some changes in
  every build: frames exactly 19,656 cycles apart, the raster line read at a
  line's end, sprites in the border, the check for lines already drawn, and
  sprites drawn four pixels at a time.
- [`src/tape.c`](../src/tape.c): the datasette, written for this core.
- [`src/state.c`](../src/state.c): the save states' file, written for this core.
- [`port/`](../port): the console side -- screen, sound, buttons, the heap,
  autostart, the load icon.
- [`tests/regress.py`](../tests/regress.py), [`tests/speed_test.c`](../tests/speed_test.c),
  [`tests/sid_test.c`](../tests/sid_test.c): what `make test` runs.
