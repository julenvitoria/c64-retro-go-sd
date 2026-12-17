# Commodore 64 para la Game & Watch (retro-go SD)

*[Read in English](README.md)*

El Commodore 64 como core externo para el firmware **retro-go SD**. La
emulación es [esp32cbm](https://github.com/rlucencic/esp32cbm), el C64 de
Robert Lucencic para el ESP32: un 6510 exacto al ciclo de bus, el VIC-II,
el SID, las dos CIA y una unidad 1541 de verdad con su propio 6502, así que
los cargadores rápidos y la mayoría de las protecciones funcionan como en
la máquina. Está recortado para caber en la memoria de la consola y
comprobado contra el original en el PC.

**Estado:** funciona en gwemu (el emulador de la consola): discos,
programas y cartuchos arrancan solos y se juegan. Aún no se ha probado en
una consola real.

## En la tarjeta SD

Necesitas el firmware retro-go SD v2.0.0-rc1 o posterior.

```
/cores/c64.bin                 <- el core
/bios/c64/basic.rom            <- las ROM del C64 (ver abajo)
/bios/c64/kernal.rom
/bios/c64/chargen.rom
/bios/c64/1541.rom             <- la de la unidad, para los discos
/roms/c64/juego.d64            <- juegos: .d64 .g64 .d71 .prg .t64 .crt .tap
```

En el menú es la pestaña **Commodore 64**.

### Las ROM

Son de Commodore y no forman parte de este core. [VICE](https://vice-emu.sourceforge.io)
las trae: copia sus `C64/basic-901226-01.bin`, `kernal-901227-03.bin`,
`chargen-901225-01.bin` y `DRIVES/dos1541-325302-01+901229-05.bin` (o
`dos1541ii-251968-03.bin`) a `/bios/c64`; el core reconoce esos nombres, y
también `basic.rom`, `kernal.rom`, `chargen.rom` y `1541.rom`. O deja que
[`tools/fetch_roms.py`](tools/fetch_roms.py) las saque del código de Frodo:

```
python3 tools/fetch_roms.py --out /ruta/a/la/sd/bios/c64
```

### Juegos

Juegos gratuitos para empezar: [wagiminator/C64-Games](https://github.com/wagiminator/C64-Games)
(once juegos originales, cada uno en disco, cartucho, programa y cinta) y
[retrobrews/c64-games](https://github.com/retrobrews/c64-games).

- **Discos** (`.d64`, `.g64`, `.d71`): van a la unidad 8; el core escribe
  `LOAD"*",8,1` cuando el BASIC está listo y `RUN` al terminar la carga. Un
  juego que guarda (récords, partidas) escribe el disco en la tarjeta,
  unos segundos después de que pare la unidad y al salir.
- **Programas** (`.prg`, `.t64`): se ponen en memoria como haría LOAD, y RUN.
- **Cartuchos** (`.crt`: normal, Ocean, Fun Play, Super Games, System 3,
  Dinamic, Magic Desk, Simons' BASIC, EasyFlash de solo lectura): arrancan
  solos; se leen desde la flash, así que caben también los grandes.
- **Cintas** (`.tap`): se reproducen en el C64 como lo hace el datasette,
  pulso a pulso, así que también funcionan los cargadores turbo: el core
  escribe `LOAD` con PLAY pulsado, y `RUN` al terminar la carga. Una cinta
  tarda lo que tardaba: minutos. El menú de pausa tiene PLAY/STOP,
  rebobinar (para juegos que cargan más de la cinta después) y **Fast
  tape**, que hace correr el C64 todo lo rápido que puede la consola
  mientras se mueve la cinta, sin sonido, y pulsa C= en FOUND.

## Controles

| Game & Watch | C64 |
|---|---|
| Cruceta, A | joystick en el puerto 2, A es disparo (puerto 1 desde el menú de pausa) |
| B | ESPACIO |
| GAME | F1 |
| TIME | RETURN |
| START, SELECT (consola Zelda) | RETURN, RUN/STOP |
| PAUSE/SET | el menú de retro-go |

## Qué hace y qué no todavía

- **Imagen:** la pantalla de 320 x 200 y 20 líneas de borde arriba y
  abajo, 320 x 240, píxel a píxel. Los bordes laterales quedan fuera.
- **Sonido:** el SID a 31200 Hz.
- **Velocidad:** un C64 PAL, 50 fotogramas por segundo.
- **Aún no:** teclado en pantalla (para juegos que necesitan más teclas
  que botones hay), cambiar de disco durante una partida, grabar en cinta,
  partidas guardadas de retro-go, el C128.

## Compilar

```
make            # build/cbm_host: la emulación en el PC, sin ventana
make test       # la versión de la consola contra la de esp32cbm, pantallas y discos
make -C port    # port/c64.bin, con la toolchain de Arm (GCC_PATH=...)
```

- [`third_party/`](third_party): la emulación de esp32cbm y el 6502 de
  esp32emu tal como los tiene upstream ([`tools/vendor_cbm.py`](tools/vendor_cbm.py)),
  más [`patches/cbm-console.patch`](patches/cbm-console.patch): cada cambio
  tras un define apagado por defecto -- los discos pista a pista (252 KB
  menos por D64), la imagen de 320 x 240 dibujada directamente en la
  pantalla, los cartuchos leídos en su sitio, los enganches del datasette.
- [`src/tape.c`](src/tape.c): el datasette, escrito para este core.
- [`port/`](port): la parte de la consola -- pantalla, sonido, botones, la
  memoria, el arranque automático.
- [`tests/regress.py`](tests/regress.py): lo que ejecuta `make test`.

## Licencia

GPL v2, como retro-go ([COPYING](COPYING)). esp32cbm y esp32emu son MIT,
TLSF BSD: sus licencias están en `third_party/`.
