# Loading games

**English** | [Español](loading.es.md) · [Back to the README](../README.md)

## How each kind of file starts

- **Disks** (`.d64`, `.g64`, `.d71`) go in drive 8. The core types
  `LOAD"*",8,1` once BASIC is ready, and `RUN` when the load is over. A game
  that saves (high scores, positions) writes the disk on the card a few
  seconds after the drive stops, and when you leave.
- **Programs** (`.prg`, `.t64`) are put in memory as LOAD would, then RUN.
  Before that, the C64's own start-up goes by quickly.
- **Cartridges** (`.crt`: normal, Ocean, Fun Play, Super Games, System 3,
  Dinamic, Magic Desk, Simons' BASIC, EasyFlash read-only) start by
  themselves. They are read from the flash, so large ones fit too.
- **Tapes** (`.tap`) play into the C64 as the datasette does, pulse by
  pulse, so turbo loaders work too. The core types `LOAD` with PLAY
  pressed, and `RUN` when it is loaded. The pause menu also has PLAY/STOP
  and rewind, for games that load more from the tape later.

## Games on more than one disk

Put all the disks in the same folder. When the game asks for another side
("Put in side 2"), open the on-screen keyboard (GAME), press **D8** and pick
the disk. Change it only once the game asks: a disk changed while the game
is still loading can leave it stuck. See [Controls and menus](controls.md).

## Fast disk

While the drive loads at a still, silent screen (LOADING, a blank screen, a
still picture), the C64 runs as fast as the console can, only a few of its
frames drawn. Its own start and the wait before `RUN`, for the drive to stop,
go by as fast. A loader with music or moving pictures, or a demo that loads
as it plays, keeps the machine's speed, and so does a load while the
on-screen keyboard is open. On at first; **Fast disk** in the pause menu
turns it off (kept).

## Fast tape

While the tape moves, and while the C64 starts, it runs as fast as the
console can, without sound, and C= is pressed for you at FOUND. Once loaded,
the game runs at its own speed with its sound. On at first; **Fast tape** in
the pause menu turns it off (kept). Turned off, a tape takes as long as on a
real C64, with its loader's music.

Times on the console with Fast tape on, from the C64's start until the tape
has loaded (turned off, they go from a minute and a half for ZYRON to ten and
a half for The Great Escape):

| Tape | Fast tape on |
|---|---|
| Little Sara Sister | 25 s |
| ZYRON | 30 s |
| Tai-Pan | 91 s |
| V | 115 s |
| The Great Escape | 160 s |

## Speed, for the other loads

A **Speed** over 1x (Retro-Go's option in the pause menu, or PAUSE/SET +
TIME) also speeds up the loads that Fast disk leaves alone, those with music
or moving pictures, and a tape with Fast tape off, its music with it. The
loads that Fast disk or Fast tape already speed up always go as fast as the
console can, whatever Speed says. Put it back to 1x to play.

## The load icon

While a disk loads (the drive's light on or its motor running) a small
floppy shows in the lower right corner of the screen, over the C64's border;
while a tape moves, a cassette. It goes as soon as the load is over. In the
*Top* screen, which leaves no border below, it shows in the upper right
corner instead. On at first; **Load icon** in the pause menu turns it off
(kept).

Some demos and games load while they play: then the icon shows during play
too, because the drive really is reading.
