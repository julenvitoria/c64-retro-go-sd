# Commodore 64 para la Game & Watch (retro-go SD)

*[Read in English](README.md)*

El Commodore 64 como core externo para el firmware **retro-go SD**. La
emulación es [esp32cbm](https://github.com/rlucencic/esp32cbm), el C64 de
Robert Lucencic para el ESP32: un 6510 exacto al ciclo de bus, el VIC-II,
el SID, las dos CIA y una unidad 1541 de verdad con su propio 6502, así que
los cargadores rápidos y la mayoría de las protecciones funcionan como en
la máquina. Está recortado para caber en la memoria de la consola y
comprobado contra el original en el PC.

**Estado:** funciona en la consola (una Game & Watch de Zelda), con
sonido, a los 50,125 fotogramas por segundo del C64 PAL: discos,
programas, cartuchos y cintas arrancan solos y se juegan. Probados ahí:
Robocop 2, Prince of Persia (EasyFlash), Mayhem in Monsterland, Turrican
II, Maniac Mansion, Edge of Disgrace (con sus cambios de disco) y más; en
el PC también los cargadores rápidos de Winter Games y de The Last Ninja.
Las partes de Edge of Disgrace cargadas de sprites, que iban a 36
fotogramas por segundo, ya llevan los 50; una demo aún más pesada quizá no.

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
  unos segundos después de que pare la unidad y al salir. Mientras la
  unidad carga con la pantalla quieta y en silencio (LOADING, una pantalla
  vacía), el C64 va todo lo rápido que puede la consola (**Fast disk**,
  activado salvo que se quite en el menú de pausa); un cargador con música
  o imágenes, o una demo que carga mientras se ve, va a la velocidad de la
  máquina.
- **Programas** (`.prg`, `.t64`): se ponen en memoria como haría LOAD, y RUN.
- **Cartuchos** (`.crt`: normal, Ocean, Fun Play, Super Games, System 3,
  Dinamic, Magic Desk, Simons' BASIC, EasyFlash de solo lectura): arrancan
  solos; se leen desde la flash, así que caben también los grandes.
- **Cintas** (`.tap`): se reproducen en el C64 como lo hace el datasette,
  pulso a pulso, así que también funcionan los cargadores turbo: el core
  escribe `LOAD` con PLAY pulsado, y `RUN` al terminar la carga. Mientras
  se mueve la cinta, el C64 corre todo lo rápido que puede la consola, sin
  sonido, y se pulsa C= en FOUND (**Fast tape**, activado salvo que lo
  quites en el menú de pausa): una vez cargado, el juego va a su velocidad
  y con su sonido. Desactivado, una cinta tarda lo que tardaba -- minutos --
  con la música de su cargador. El menú de pausa tiene también PLAY/STOP y
  rebobinar (para juegos que cargan más de la cinta después).
- Mientras carga un disco (con la luz de la unidad encendida o el motor en
  marcha) sale un disquete pequeño en la esquina de abajo a la derecha,
  sobre el borde (arriba a la derecha en la pantalla *Top*); mientras se
  mueve una cinta, una cinta. **Load icon** en el menú de pausa los quita
  (se recuerda).

## Controles

| Game & Watch | C64 |
|---|---|
| Cruceta, A | joystick en el puerto 2, A es disparo (puerto 1 desde el menú de pausa) |
| B | ESPACIO |
| TIME | RETURN |
| GAME | el teclado en pantalla |
| START, SELECT (consola Zelda) | F1, RUN/STOP |
| PAUSE/SET | el menú de retro-go |

**El teclado en pantalla** es el de DosAT, DosXT y ScummVM, con las teclas
del C64 en el borde de arriba y de abajo, así que el juego sigue a la
vista. La cruceta se mueve (mantenida, repite), A pulsa la tecla (se queda
pulsada mientras A), B es DEL y TIME un SHIFT enganchado; SHIFT, C= y CTRL
se enganchan para la siguiente tecla (SHIFT otra vez: bloqueado, en rojo).
Las flechas son las teclas de cursor, `Rst` es RESTORE, `X` cierra y
**D8** lista por orden alfabético las imágenes de disco de la carpeta del
juego para meter otra en la unidad 8, para juegos de varios discos;
cámbialo solo cuando el juego lo pida. GAME también lo cierra.

**El menú de pausa** (PAUSE/SET) tiene, además de lo de retro-go:
- **Joystick:** puerto 2 o 1. La mayoría de juegos leen el 2; Maniac
  Mansion y Zak McKracken, el 1.
- **Screen** (pantalla): dónde quedan las 240 líneas: *Middle* (20 líneas
  de borde arriba y abajo), *Top* (40 arriba) o *Bottom* (40 abajo, para
  juegos con sprites en el borde de abajo). Las 200 líneas del C64 se ven
  enteras en las tres.
- **Tape**, **Rewind tape** y **Fast tape** para una `.tap`, **Fast disk**
  para un disco, **Load icon** para los dos.

El puerto de joystick y la pantalla se guardan para cada juego, en
`/data/c64/<juego>.cfg`.

## Qué hace y qué no todavía

- **Imagen:** la pantalla de 320 x 200 y 40 líneas de borde (20 arriba y
  20 abajo, o como las ponga *Screen* en el menú de pausa), 320 x 240,
  píxel a píxel. Los bordes laterales quedan fuera. La pantalla de la
  consola se pone a 50,125 Hz, el ritmo del propio C64 PAL, así que el
  scroll va suave y cada fotograma tiene sus 20 ms enteros.
- **Sonido:** el SID a 31200 Hz y en su tono: el remuestreo sigue el reloj
  del sonido frente al de la pantalla.
- **Velocidad:** un C64 PAL, 50,125 fotogramas por segundo.
- **Partidas guardadas:** guardar y cargar desde el menú de pausa, y
  *Reanudar* (la partida que se guarda al apagar la consola). Una partida es
  la memoria del núcleo tal cual, menos el espacio libre de su montón (160 a
  380 KB), así que solo carga en la misma compilación del núcleo y el mismo
  juego: un núcleo nuevo no carga las partidas de uno anterior.
- **Aún no:** grabar en cinta, el C128.
- **Qué juegos funcionan:** [docs/compatibility.md](docs/compatibility.md) (en inglés).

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
