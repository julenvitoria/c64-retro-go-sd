# Commodore 64 for Game & Watch (Retro-Go SD)

**English** | [Español](README.es.md)

A Commodore 64 core for the Nintendo Game & Watch running sylverb's
Retro-Go SD firmware, version 2.0.0-rc1 or later. Disks, programs,
cartridges and tapes start by themselves and play at the PAL C64's own
speed, with sound. The emulation is
[esp32cbm](https://github.com/rlucencic/esp32cbm): exact to the cycle, with
a real 1541 drive, so fast loaders and most copy protections work as on the
machine.

No games and no Commodore ROMs are included: bring your own.

**Contents:** [What you need](#what-you-need) ·
[On the SD card](#on-the-sd-card) · [The ROMs](#the-roms) ·
[Free games](#free-games-to-start-with) · [Controls](#controls) ·
[Loading](#loading) · [Saving](#saving) · [Compatibility](#compatibility) ·
[Known limitations](#known-limitations) · [More](#more) · [Licence](#licence)

## Current version: v0.1.8

Download `c64.bin` from the
[latest release](https://github.com/julenvitoria/c64-retro-go-sd/releases/latest).
Each release's notes say what changed.

## What you need

- A Game & Watch with Retro-Go SD v2.0.0-rc1 or later (earlier versions
  cannot load cores from `/cores/`).
- The C64's ROMs (BASIC, KERNAL, character set) and, for disks, the 1541
  drive's ROM. See [The ROMs](#the-roms).
- Your games, as `.d64`, `.g64`, `.d71`, `.prg`, `.t64`, `.crt` or `.tap`.

## On the SD card

```
/cores/c64.bin            <- the core
/bios/c64/basic.rom       <- the C64's ROMs
/bios/c64/kernal.rom
/bios/c64/chargen.rom
/bios/c64/1541.rom        <- the drive's, only for disks
/roms/c64/game.d64        <- your games: .d64 .g64 .d71 .prg .t64 .crt .tap
```

In the launcher it is the **Commodore 64** tab. Pick a game and it starts:
the core types `LOAD` and `RUN` for you.

To update, replace `/cores/c64.bin`. Nothing else changes.

### The ROMs

They are Commodore's and are not part of this core: use your own copies.
There are several revisions; the recommended ones are **KERNAL rev. 3
(901227-03), BASIC 901226-01, CHARGEN 901225-01 and the 1541 DOS 325302-01
+ 901229-05**. KERNAL rev. 2 and the 1541-II's DOS work too.

To check yours, and to learn the name each one needs on the card, use the
*C64 ROMs* section of
[G&W Game Prep](https://julenvitoria.github.io/game-prep-retro-go-sd/) (in
the browser, nothing is uploaded) or
[`tools/check_roms.py`](tools/check_roms.py). Every revision, with its
CRC32 and SHA-1: [The ROMs](docs/roms.md).

Without them the core says *C64 ROMs missing* (or *1541 ROM missing* for a
disk).

### Free games to start with

[wagiminator/C64-Games](https://github.com/wagiminator/C64-Games) (eleven
original games, each as disk, cartridge, program and tape) and
[retrobrews/c64-games](https://github.com/retrobrews/c64-games).

## Controls

| Game & Watch | C64 |
|---|---|
| D-pad, B | joystick in port 2, B is fire (port 1 from the pause menu) |
| A | SPACE |
| TIME | RETURN |
| GAME | the on-screen keyboard |
| START, SELECT (Zelda console) | F1, RUN/STOP |
| PAUSE/SET | the pause menu |

- **On-screen keyboard** (GAME): the C64's keys in the border above and
  below the picture, so the game stays in view. Its **D8** key changes the
  disk in drive 8, for games on more than one disk: do it only when the game
  asks for the next side.
- **Pause menu** (PAUSE/SET, then *Options*): joystick port, the fire
  button (B, or A as up to v0.1.7), where the picture sits on the screen, and
  the loading options (Fast disk, Fast tape, Load icon, the tape's PLAY/STOP
  and rewind).
- **Speed**, Retro-Go's own option in the same menu: the C64 from 0.5x to 3x,
  its sound with it. PAUSE/SET + TIME switches between 1x and another speed,
  1.5x at first.

All the details: [Controls and menus](docs/controls.md).

## Loading

- A small **floppy** shows in the lower right corner while a disk loads, and
  a **cassette** while a tape moves. *Load icon* in the pause menu hides it.
- **Fast disk** and **Fast tape** (both on at first) run the C64 as fast as
  the console can while it loads: a tape that took over 10 minutes takes
  under 3. With *Fast tape* a tape loads without sound: turn it off to hear
  its loader. Disk loaders with music or moving pictures keep the machine's
  speed; a *Speed* over 1x speeds those up too.

More: [Loading games](docs/loading.md).

## Saving

- **Games that save on their own disk** (high scores, positions) write the
  disk on the card a few seconds after the drive stops, and when you leave.
  Those saves stay through core updates.
- **Save states**: save and load from the pause menu, or load from the game
  list (*Resume game*). Turning the console off saves the game too, and it
  goes on where it was when you turn it on again. From v0.1.7 on, a state
  goes on loading after an update of the core or of Retro-Go SD; those made
  by v0.1.6 and older are refused, with a notice.

## Compatibility

Every file on the author's card (81 disks, cartridges, programs and tapes)
was started on the PC, and on the console too, all but the second sides of
games on more than one disk. On the console they run at 50 frames a second
with no sound gaps. Among them: Robocop 2, Prince of Persia (EasyFlash),
Mayhem in Monsterland, Turrican II, Summer Games, Winter Games, Zak
McKracken, and the demo Edge of Disgrace.

The full list: [Compatibility](docs/compatibility.md).

## Known limitations

- **Copy protection on `.d64`:** some games need their original's `.g64`
  (The Last Ninja's `.d64` fails its protection after the title).
- **Zak McKracken and Maniac Mansion** read the joystick in port 1: choose it
  in the pause menu (it is kept for each game).
- **Not yet:** saving to tape, the C128.
- **Very heavy demos** may drop below 50 frames a second in places.
- The side borders of the C64's picture are not shown (the console's screen
  is 320 wide, like the C64's picture without them).

## More

- [Controls and menus](docs/controls.md)
- [Loading games](docs/loading.md)
- [Compatibility](docs/compatibility.md)
- [The ROMs](docs/roms.md)
- [How it works and how to build it](docs/technical.md)

## Licence

GPL v2, like retro-go ([COPYING](COPYING)). esp32cbm and esp32emu are MIT,
TLSF BSD: their licences are in `third_party/`. The core SDK in `port/sdk` comes from sylverb's
Retro-Go SD firmware, with STMicroelectronics' HAL (BSD-3-Clause) and Arm's CMSIS
(Apache-2.0): [port/sdk/LICENSES.md](port/sdk/LICENSES.md).

Not affiliated with Commodore or Nintendo. Commodore 64 and the Commodore logo, shown
in the launcher, are their owners' trademarks.
