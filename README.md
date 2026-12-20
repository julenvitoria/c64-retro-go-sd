# Commodore 64 for the Game & Watch (retro-go SD)

*[Leer en español](README.es.md)*

The Commodore 64 as an external core for the **retro-go SD** firmware. The
emulation is [esp32cbm](https://github.com/rlucencic/esp32cbm), Robert
Lucencic's C64 for the ESP32: a 6510 exact to the bus cycle, the VIC-II,
the SID, both CIAs and a real 1541 drive with its own 6502, so fast loaders
and most copy protections work as on the machine. It is trimmed to fit
the console's memory and checked against the original on the PC.

**State:** it runs on the console (a Zelda Game & Watch), with sound, at
the PAL C64's 50.125 frames a second: disks, programs, cartridges and
tapes start by themselves and play. Tried there: Robocop 2, Prince of
Persia (EasyFlash), Mayhem in Monsterland, Turrican II, Maniac Mansion,
Edge of Disgrace (with its disk swaps) and more; on the PC also Winter
Games' and The Last Ninja's fast loaders. Edge of Disgrace's
sprite-heavy parts, which ran at 36 frames a second, now keep the 50 too;
a demo heavier still may not.

## On the SD card

You need retro-go SD firmware v2.0.0-rc1 or later.

```
/cores/c64.bin                 <- the core
/bios/c64/basic.rom            <- the C64's ROMs (see below)
/bios/c64/kernal.rom
/bios/c64/chargen.rom
/bios/c64/1541.rom             <- the drive's, for disks
/roms/c64/game.d64             <- games: .d64 .g64 .d71 .prg .t64 .crt .tap
```

In the launcher it is the **Commodore 64** tab.

### The ROMs

They are Commodore's and are not part of this core. [VICE](https://vice-emu.sourceforge.io)
ships them: copy its `C64/basic-901226-01.bin`, `kernal-901227-03.bin`,
`chargen-901225-01.bin` and `DRIVES/dos1541-325302-01+901229-05.bin` (or
`dos1541ii-251968-03.bin`) to `/bios/c64`; the core knows those names, and
`basic.rom`, `kernal.rom`, `chargen.rom`, `1541.rom` too. Or let
[`tools/fetch_roms.py`](tools/fetch_roms.py) take them from Frodo's sources:

```
python3 tools/fetch_roms.py --out /path/to/sd/bios/c64
```

### Games

Free games to start with: [wagiminator/C64-Games](https://github.com/wagiminator/C64-Games)
(eleven original games, each as disk, cartridge, program and tape) and
[retrobrews/c64-games](https://github.com/retrobrews/c64-games).

- **Disks** (`.d64`, `.g64`, `.d71`) go in drive 8; the core types
  `LOAD"*",8,1` once BASIC is ready, and `RUN` when the load is over. A
  game that saves (high scores, positions) writes the disk on the card,
  a few seconds after the drive stops and when you leave. While the drive
  loads at a still, silent screen (LOADING, a blank screen), the C64 runs
  as fast as the console can (**Fast disk**, on unless the pause menu
  turns it off); a loader with music or pictures, or a demo that loads as
  it plays, keeps the machine's speed.
- **Programs** (`.prg`, `.t64`) are put in memory as LOAD would, then RUN.
- **Cartridges** (`.crt`: normal, Ocean, Fun Play, Super Games, System 3,
  Dinamic, Magic Desk, Simons' BASIC, EasyFlash read-only) start by
  themselves; they are read from the flash, so large ones fit too.
- **Tapes** (`.tap`) play into the C64 as the datasette does, pulse by
  pulse, so turbo loaders work too: the core types `LOAD` with PLAY
  pressed, and `RUN` when it is loaded. While the tape moves, the C64 runs
  as fast as the console can, without sound, and C= is pressed at FOUND
  (**Fast tape**, on unless the pause menu turns it off): once loaded,
  the game runs at its own speed with its sound. Turned off, a tape takes
  as long as it did -- minutes -- with its loader's music. The pause menu
  also has PLAY/STOP and rewind (for games that load more from the tape
  later).
- While a disk loads (the drive's light on or its motor running) a small
  floppy shows in the lower right corner, over the border (upper right in
  the *Top* screen); while a tape moves, a cassette. **Load icon** in the
  pause menu turns them off (kept).

## Controls

| Game & Watch | C64 |
|---|---|
| D-pad, A | joystick in port 2, A is fire (port 1 from the pause menu) |
| B | SPACE |
| TIME | RETURN |
| GAME | the on-screen keyboard |
| START, SELECT (Zelda console) | F1, RUN/STOP |
| PAUSE/SET | retro-go's menu |

**The on-screen keyboard** is the one DosAT, DosXT and ScummVM have, with
the C64's keys in the border above and below the picture, so the game stays
in view. The d-pad moves (held, it repeats), A presses the key (it stays
down while A does), B is DEL and TIME a sticky SHIFT; SHIFT, C= and CTRL
caps hold for the next key (SHIFT once more: locked, red). The arrows are
the cursor keys, `Rst` RESTORE, `X` closes, and **D8** lists the disk
images in the game's folder, in name order, to put another in drive 8 --
for games on more than one disk; change it only once the game asks for
it. GAME closes it too.

**The pause menu** (PAUSE/SET) has, besides retro-go's own:
- **Joystick:** port 2 or 1. Most games read port 2; Maniac Mansion and
  Zak McKracken read port 1.
- **Screen:** where the 240 lines sit: *Middle* (20 lines of border above
  and below), *Top* (40 above) or *Bottom* (40 below, for games with
  sprites in the lower border). The C64's 200 lines are whole in all three.
- **Tape**, **Rewind tape** and **Fast tape** for a `.tap`, **Fast disk**
  for a disk, **Load icon** for both.

The joystick port and the screen are kept for each game, in
`/data/c64/<game>.cfg`.

## What it does and doesn't yet

- **Picture:** the 320 x 200 screen and 40 lines of border (20 above
  and 20 below, or as the pause menu's *Screen* puts them), 320 x 240, one
  to one. The side borders are left out. The panel is switched to
  50.125 Hz, the PAL C64's own rate, so scrolling is smooth and a frame
  has its whole 20 ms.
- **Sound:** the SID at 31200 Hz, at its own pitch: the resampler follows
  the sound's clock against the panel's.
- **Speed:** a PAL C64, 50.125 frames a second.
- **Save states:** the pause menu's save and load, and *Resume* (the game
  saved as the console powers off). A state is the core's memory as it is,
  but for its heap's free space (160-380 KB; on the console a cartridge
  game's saves in under a second), so it loads only into the same core build
  and game: a new core does not load the states of an older one.
- **Not yet:** saving to tape, the C128.
- **Which games run:** [docs/compatibility.md](docs/compatibility.md).

## Building

```
make            # build/cbm_host: the emulation on the PC, without a window
make test       # the console's build of it against esp32cbm's, screens and disks
make -C port    # port/c64.bin, with Arm's toolchain (GCC_PATH=...)
```

- [`third_party/`](third_party): esp32cbm's emulation and esp32emu's 6502
  as upstream has them ([`tools/vendor_cbm.py`](tools/vendor_cbm.py)),
  plus [`patches/cbm-console.patch`](patches/cbm-console.patch): each
  change behind a define that is off by default -- disks made a track at a
  time (252 KB less for a D64), the 320 x 240 frame drawn straight into
  the LCD, cartridges read in place, the datasette's hooks.
- [`src/tape.c`](src/tape.c): the datasette, written for this core.
- [`port/`](port): the console side -- screen, sound, buttons, the heap,
  autostart.
- [`tests/regress.py`](tests/regress.py): what `make test` runs.

## Licence

GPL v2, like retro-go ([COPYING](COPYING)). esp32cbm and esp32emu are MIT,
TLSF BSD: their licences are in `third_party/`.
