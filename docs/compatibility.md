# Compatibility

**English** | [Español](compatibility.es.md) · [Back to the README](../README.md)

What runs: the games of the author's card (2026-12-18, core 991b4c3 and
v0.1.1, the same emulation; later releases checked again where noted).

Two passes over the 81 files of the card's `/roms/c64`:

- **PC** (`build/crop/cbm_host`, the console's build of the emulation): every
  file started as the core starts it (disks: `LOAD"*",8,1`, then `RUN` once
  BASIC waits with the drive still; tapes: `LOAD` and PLAY), 200 s (tapes
  420 s), SPACE and fire pressed after the start, a picture every 10 s.
- **Console** (Zelda Game & Watch, the core from the card): the same start,
  then 20 s of SPACE and fire, frames a second, sound gaps and heap refusals
  counted. The disks by day (volume 4); the cartridges, programs and
  tapes at night (v0.1.1, volume 0 and the backlight off: the sound is
  still made and its gaps counted).

On the console every game measured ran at 50.0-50.7 frames a second with
no sound gap and no heap refusal, except where Fast disk ran a load in the
window (the frames shown drop while the extra frames run, silent by
design): Honeybee, Maniac Mansion, Quod Init Exit, Summer Games, Trolley
Follies, Turrican II.

| Game | PC | Console |
|---|---|---|
| algol.d64, atomheart.d64, captaincloudberry.d64, electricwarrior.d64, explodingfish.d64, gruniozerca.d64, gulp-disco.d64, icebloxplus.d64, joegunngold.d64, lumberjack.d64, mayhem-in-monsterland.d64, mazeofdeath.d64, nanakoincastle.d64, sentence.d64, sirababol.d64, snafu.d64 | title or play | 50 f/s |
| honeybee.d64, maniac-mansion-a.d64, quodinitexit.d64, summer-games.d64 | title or play | 50 f/s, loads in Fast disk |
| edge-of-disgrace-0.d64 (+1a, 1b by the keyboard's D8) | demo; on 1a (inserted when asked, no key needed) its parts run on past 13 minutes (until 2026-12-19 a part about 9 minutes in jammed the CPU: frames ran a few cycles long, so CIA 1's timer drifted against the raster; checked against VICE 3.9) | 50 f/s in its sprite parts; on 1a (2026-12-19) most parts at 50 f/s, a few heavy ones at 45-48, and (2026-12-19, after the fix) on past 13 minutes at 50 f/s |
| robocop2.crt | play | 50 f/s; save, load, and power off and on checked |
| itsmagic.d64 | asks "use the fastloader? (Y/N)" | waits for that key (on-screen keyboard) |
| last-ninja-a.d64 | title, then the protection fails | needs the original's .g64 |
| winter-games.d64 | asks "PAL/NTSC fastload (Y/N)" | Y (typed on the on-screen keyboard): its fast loader, then the ceremony at 50 f/s with no sound gap; N works too |
| zak-mckracken-boot.d64 (+ zak-mckracken-1 by the keyboard's D8) | the cracker's intro, then "Put in side 1"; side 1: the game's intro | joystick in port 1 (pause menu). Fire past the intro, D8 only once "Put in side 1" shows (a disk changed while the boot loads leaves a blue screen), fire: the game's intro at 50 f/s, no sound gap (2026-12-19) |
| maniac-mansion-a.d64 (+ maniac-mansion-b by D8) | kids chosen, START, the intro, "Put in side 2"; side 2: the game, its verbs | not on the console (the same swap as Zak's); joystick in port 1 |
| last-ninja-b, turrican2-b, edge-of-disgrace-1a/1b, zak-mckracken-2 | second sides | through the keyboard's D8 |
| thevicesquad.d64, tombstones.d64, uwolquestformoney.d64, zilspleef.d64 | title or play | 50 f/s |
| trolleyfollies.d64, turrican2-a.d64 | title or play | 50 f/s, loads in Fast disk |
| fleetfoot, gulp, gumdrop, jetdash, nighthold, prince-of-persia, shadow-of-the-beast, skyhop, sunrush, swarm, thorn, vexor, zyron (.crt) | title or play | 50 f/s |
| the 24 .prg (100box ... wtf) | title, menu or play | 50 f/s |
| lsstrilogy, tai-pan-a, v, zyron-cinta, great-escape (.tap) | load and title or play | 50 f/s once loaded, with no sound gap. Loading times: [Loading games](loading.md) |

Notes:
- shinobidenzero.prg: at game over, fire ("rewind time") resets the C64 to
  BASIC; on the PC as well, so the game's own doing as far as can be told.
- Many of the small PRGs (Cout Games' 4 KB compo entries) sit at a text menu
  waiting for a key; the on-screen keyboard (GAME) types it.

Power off in a game (POWER) and on again: checked on the console both ways.
Woken from standby, the game goes on from memory; from a cold start the core
loads `/data/off.sav` (171 KB for Robocop 2, 0.2 s) and goes on where it was.

Every file of the card now measured on the console but the second sides
(reached through D8).

v0.1.4 (2026-12-20, the load icon): Summer Games and ZYRON's tape checked
again on the console: the same speeds, the loads as fast as before.

v0.1.5 (2026-12-20, the floppy icon redrawn): the same two again, at the same
speeds. v0.1.6 (the same emulation, built by GitHub): the same again.

v0.1.7 (2026-12-23, the new save states): on the console, Summer Games and
ZYRON's tape at the same speeds. Saving and loading from Retro-Go's menu: a
disk (Summer Games, 522 ms to save and 332 ms to load), a tape (ZYRON, 141
and 90 ms) and a cartridge (Fleet Foot, 141 and 91 ms). "Power off" in Atom
Heart, opened from the list, then POWER: the game goes on where it was, and
saves and loads again. A v0.1.6 state is refused with the notice, the game
goes on and the file is left as it was.

The same v0.1.7 on the console with a newer Retro-Go SD (v2.0.0-rc2-8):
Summer Games saved and loaded from Retro-Go's menu in the middle of its disk
load, then finished loading and ran at 50 frames a second. ZYRON's tape the
same, in the middle of its load; Fleet Foot (cartridge) saved and loaded; and
"Power off" in Bapple-Ships, opened from the list, then POWER: the same
screen, dot for dot. With the official
v2.0.0-rc2 it was checked in the emulator only (gwemu): the list, the menu,
saving and loading.

v0.1.8 (2026-12-24 and 25, Speed and faster loads), on the console at volume
0. At 3x, in play: Robocop 2, Mayhem in Monsterland, Prince of Persia, Shadow
of the Beast, ZYRON, Fleet Foot, Swarm and Vexor keep it, and Sunrush gets to
2.9x; Turrican II gets to 2.1x. The demo Edge of Disgrace stays between 1.1x
and 1.4x. The light ones show 50 pictures a second, the heavy ones 27 to 34.
0.5x and 0.75x were tried in Robocop 2, Turrican II and Edge of Disgrace. No
sound gap at any speed, nor with the speed changed over and over in a game
(Robocop 2) and in the middle of a disk's and a tape's load (Turrican II,
ZYRON).

Loads at 1x, v0.1.7 and v0.1.8, from the C64's start to the same frame of the
C64: Maniac Mansion 29.8 and 21.1 s, Summer Games 63.3 and 49.8 s, Turrican
II 57.9 and 45.5 s, and Last Ninja, to a point of its opening, which plays
music, 56.0 and 54.1 s (34.9 s at 2x). Until the tape has loaded: ZYRON 37.9
and 30.4 s, Little Sara Sister 37.0 and 24.9 s; v0.1.8 only, Tai-Pan 91 s, V
115 s and The Great Escape 160 s.

States saved and loaded with the test probe, not from the menu, at 3x
(Robocop 2) and in the middle of a tape's load (ZYRON) and of a disk's
(Maniac Mansion), which then loaded to the end. A state saved by v0.1.7
(ZYRON) loads in v0.1.8 and the game goes on. Speed in the pause menu,
PAUSE/SET + TIME, and 1x while the keyboard is open: as they should be.

Under Retro-Go v2.0.0 (2026-12-25): states saved from the pause menu show the
game in their preview (Gulp), fire on B (Sunrush, Gulp), ZYRON at 3.0x and
Sunrush at 2.8x, no sound gap.
