# The ROMs

**English** | [Español](roms.es.md) · [Back to the README](../README.md)

The core needs the C64's own ROMs, as a real C64 has them in its chips. They
are Commodore's and are not part of this core: use your own copies, from a
machine you own or from a C64 package you have the right to use.

| On the card | What | Needed for |
|---|---|---|
| `/bios/c64/basic.rom` | BASIC (8 KB) | everything |
| `/bios/c64/kernal.rom` | KERNAL (8 KB) | everything |
| `/bios/c64/chargen.rom` | character set (4 KB) | everything |
| `/bios/c64/1541.rom` | the 1541 drive's DOS (16 KB) | disks only |

The core also takes the names VICE gives them: `basic-901226-01.bin`,
`kernal-901227-03.bin`, `chargen-901225-01.bin`,
`dos1541-325302-01+901229-05.bin` and `dos1541ii-251968-03.bin` (and
`c64basic.rom`, `c64kernal.rom`, `c64chargen.rom`, `basic`, `kernal`,
`chargen`, `dos1541`). Without them it says *C64 ROMs missing*, or *1541 ROM
missing* for a disk.

## Check yours

- **In the browser:** the *C64 ROMs* section of
  [G&W Game Prep](https://julenvitoria.github.io/game-prep-retro-go-sd/). Pick
  your files: it tells you which ROM each one is, whether it works and the
  name to give it. Nothing is uploaded.
- **On a computer with Python:** [`tools/check_roms.py`](../tools/check_roms.py).

  ```
  python3 tools/check_roms.py my-roms/
  python3 tools/check_roms.py --make /path/to/sd/bios/c64 my-roms/
  ```

  The second line also writes the usable ones to the card with the right
  names. It splits a C64C's combined chip and joins the 1541's two halves.

## Which revisions there are

There is one BASIC, several KERNALs, and several 1541 DOS revisions.
**Recommended: KERNAL rev. 3, BASIC 901226-01, CHARGEN 901225-01 and the
1541 DOS 325302-01 + 901229-05.** They are the last revisions of the
ordinary C64 and 1541, the ones most games were made and tested with, and
the ones VICE uses.

"Tested" means the core's tests passed with it (screen, disk save and load,
cartridges, tape), as well as disks, tapes, programs and cartridges starting
by themselves. "MAME" means the hash comes from MAME's lists: it should work
the same, but it has not been tried here.

### BASIC (8 KB)

| ROM | CRC32 | SHA-1 | Works | |
|---|---|---|---|---|
| 901226-01 | `f833d117` | `79015323128650c742a3694c9429aa91f355905e` | yes, the only one | tested |

### KERNAL (8 KB)

| ROM | CRC32 | SHA-1 | Works | |
|---|---|---|---|---|
| rev. 3, 901227-03 | `dbe3e7c7` | `1d503e56df85a62fee696e7618dc5b4e781df1bb` | **yes, recommended** | tested |
| rev. 2, 901227-02 | `a5c687b3` | `0e2e4ee3f2d41f00bed72f9ab588b83e306fdb13` | yes | tested |
| rev. 1, 901227-01 (1982, NTSC) | `dce782fa` | `87cc04d61fc748b82df09856847bb5c2754a2033` | not advised: tapes do not load | tested |
| SX-64, 251104-04 | `2c5965d4` | `aa136e91ecf3c5ac64f696b3dbcbfc5ba0871c98` | not advised: no tape, white screen | tested |
| Educator 64 (4064), 901246-01 | `789c8cc5` | `6c4fa9465f6091b174df27dfe679499df447503c` | not advised: black and white screen | tested |
| Japanese, 906145-02 | `3a9ef6f1` | `4ff0f11e80f4b57430d8f0c3799ed0f0e0f4565d` | not advised: Japanese keyboard | tested |
| C64 Games System, 390852-01 | `505365d4` | `3ad6cc1837c679a11f551ad1cf1a32dd84ace719` | **no**: it has no BASIC, so disks, tapes and programs do not start | tested |
| Swedish | `f10c2c25` | `e4f52d9b36c030eb94524eb49f6f0774c1d02e5e` | not advised | MAME |

### CHARGEN, the character set (4 KB)

| ROM | CRC32 | SHA-1 | Works | |
|---|---|---|---|---|
| 901225-01 | `ec4272ee` | `adc7c31e18c7c7413d54802ef2f4193da14711aa` | **yes, recommended** | tested |
| Japanese, 906143-02 | `1604f6c1` | `0fad19dbcdb12461c99657b2979dbb5c2e47b527` | not advised: Japanese characters | tested |
| Spanish C64C, 325056-03 | `c890c175` | `4f57259fff9ef1963a4e87165a6f35ca23864c76` | not advised: some characters differ | MAME |
| Swedish | `bee9b3fd` | `446ae58f7110d74d434301491209299f66798d8a` | not advised: some characters differ | MAME |
| Swedish (alt.) | `377a382b` | `20df25e0ba1c88f31689c1521397c96968967fac` | not advised: some characters differ | MAME |

### C64C combined chip (16 KB)

Later C64Cs have BASIC and KERNAL in one chip. Split it in two: its first
8 KB is `basic.rom`, the rest `kernal.rom` (`check_roms.py --make` and the
web page do it).

| ROM | CRC32 | SHA-1 | Works | |
|---|---|---|---|---|
| 251913-01 (BASIC + KERNAL rev. 3) | `0010ec31` | `765372a0e16cbb0adf23a07b80f6b682b39fbf88` | yes, once split | tested |

### 1541 DOS (16 KB)

| ROM | CRC32 | SHA-1 | Works | |
|---|---|---|---|---|
| 325302-01 + 901229-05 (also the 1541-II's 355640-01) | `57224cde` | `ab16f56989b27d89babe5f89c5a8cb3da71a82f0` | **yes, recommended** | tested |
| 1541-II, 251968-03 | `899fa3c5` | `d3b78c3dbac55f5199f33f3fe0036439811f7fb3` | yes | tested |
| 1541C, 251968-01 | `1b3ca08d` | `8e893932de8cce244117fcea4c46b7c39c6a7765` | should | MAME |
| 1541C, 251968-02 | `2d862d20` | `38a7a489c7bbc8661cf63476bf1eb07b38b1c704` | should | MAME |

The original 1541 has its DOS in two 8 KB chips: 325302-01 (the lower half,
`$C000`) and one of 901229-01 to -06 (the upper half, `$E000`). Join them,
lower half first, into one 16 KB `1541.rom`.

| Half | CRC32 | SHA-1 | |
|---|---|---|---|
| 325302-01 (lower) | `29ae9752` | `8e0547430135ba462525c224e76356bd3d430f11` | tested |
| 901229-01 (upper) | `9a48d3f0` | `7a1054c6156b51c25410caec0f609efb079d3a77` | MAME |
| 901229-02 (upper) | `b29bab75` | `91321142e226168b1139c30c83896933f317d000` | MAME |
| 901229-03 (upper) | `9126e74a` | `03d17bd745066f1ead801c5183ac1d3af7809744` | MAME |
| 901229-04 (upper) | `102457cd` | `c67f13f13305e4e2100b7f79b6ca2089af07289f` | MAME |
| 901229-05 (upper) | `361c9f37` | `f5d60777440829e46dc91285e662ba072acd2d8b` | tested |
| 901229-06 (upper) | `3a235039` | `c7f94f4f51d6de4cdc21ecbb7e57bb209f0530c0` | MAME |

Replacement ROMs such as JiffyDOS need the same change in both the C64 and
the drive, and the core does not support them.
