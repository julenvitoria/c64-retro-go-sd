# Controls and menus

**English** | [Español](controls.es.md) · [Back to the README](../README.md)

## Buttons

| Game & Watch | C64 |
|---|---|
| D-pad, B | joystick in port 2, B is fire (port 1 from the pause menu) |
| A | SPACE |
| TIME | RETURN |
| GAME | the on-screen keyboard |
| START, SELECT (Zelda console) | F1, RUN/STOP |
| PAUSE/SET | the pause menu |

## The on-screen keyboard (GAME)

It is the one DosAT, DosXT and ScummVM have, with the C64's keys in the
border above and below the picture, so the game stays in view.

- The d-pad moves (held, it repeats) and A presses the key: it stays down
  while A does.
- B is DEL and TIME a sticky SHIFT.
- SHIFT, C= and CTRL hold for the next key. SHIFT pressed once more locks
  it (shown in red).
- The arrows are the cursor keys and `Rst` is RESTORE.
- `X` closes the keyboard, and so does GAME.
- **D8** lists the disk images in the game's folder, in name order, to put
  another one in drive 8. It is for games on more than one disk: change the
  disk only once the game asks for it ("Put in side 1"). A disk changed while
  the game is still loading can leave it stuck.

## The pause menu (PAUSE/SET, then Options)

**Speed**, one of Retro-Go's own options, sets how fast the C64 runs: 0.5x,
0.75x, 1x, 1.25x, 1.5x, 2x or 3x. PAUSE/SET + TIME goes from 1x to 1.5x, or
to the speed it last brought you back from, and back, without the menu. The
sound goes with it, lower or higher, as a tape does. When a game is too heavy
for the speed chosen, it runs as fast as the console can. While the on-screen
keyboard is open it runs at 1x at most, so that each press types its key
once. A disk's load does too: close the keyboard once you have typed (a tape
that Fast tape speeds up goes on as fast). A game always starts at 1x. For
loads, see [Loading games](loading.md).

Besides Retro-Go's own options:

- **Joystick:** port 2 or 1. Most games read port 2; Maniac Mansion and
  Zak McKracken read port 1.
- **Fire button:** B or A; the other one is SPACE. It is B at first (up to
  v0.1.7 it was A). In the menus and on the on-screen keyboard A still
  accepts, whichever is fire.
- **Screen:** where the 240 lines of the console's screen sit in the C64's
  picture: *Middle* (20 lines of border above and below), *Top* (40 above)
  or *Bottom* (40 below, for games with sprites in the lower border). The
  C64's 200 lines are whole in all three.
- **Tape** (PLAY/STOP) and **Rewind tape**, for a `.tap`: for games that
  load more from the tape later.
- **Fast tape**, for a `.tap`, and **Fast disk**, for a disk: see
  [Loading games](loading.md).
- **Load icon**, for disks and tapes: the floppy or cassette shown while
  the game loads. See [Loading games](loading.md).

The joystick port and the screen are kept for each game, in
`/data/c64/<game>.cfg`. The fire button, Fast disk, Fast tape and Load
icon are kept for all games.
