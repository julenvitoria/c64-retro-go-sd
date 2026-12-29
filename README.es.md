# Commodore 64 para Game & Watch (Retro-Go SD)

[English](README.md) | **Español**

Un núcleo de Commodore 64 para la Game & Watch de Nintendo con el firmware
Retro-Go SD de sylverb, versión 2.0.0-rc1 o posterior. Discos, programas,
cartuchos y cintas arrancan solos y se juegan a la velocidad del C64 PAL,
con sonido. La emulación es
[esp32cbm](https://github.com/rlucencic/esp32cbm): exacta al ciclo y con una
unidad 1541 de verdad, así que los cargadores rápidos y la mayoría de las
protecciones funcionan como en la máquina.

No incluye juegos ni las ROM de Commodore: pon los tuyos.

**Contenido:** [Qué hace falta](#qué-hace-falta) ·
[En la tarjeta SD](#en-la-tarjeta-sd) · [Las ROM](#las-rom) ·
[Juegos gratuitos](#juegos-gratuitos-para-empezar) · [Controles](#controles) ·
[Cargar](#cargar) · [Guardar](#guardar) · [Compatibilidad](#compatibilidad) ·
[Limitaciones conocidas](#limitaciones-conocidas) · [Más](#más) ·
[Licencia](#licencia)

## Versión actual: v0.1.8

Descarga `c64.bin` de la
[última versión publicada](https://github.com/julenvitoria/c64-retro-go-sd/releases/latest).
Las notas de cada versión dicen qué ha cambiado.

## Qué hace falta

- Una Game & Watch con Retro-Go SD v2.0.0-rc1 o posterior (las versiones
  anteriores no cargan núcleos de `/cores/`).
- Las ROM del C64 (BASIC, KERNAL y juego de caracteres) y, para los discos,
  la de la unidad 1541. Mira [Las ROM](#las-rom).
- Tus juegos, en `.d64`, `.g64`, `.d71`, `.prg`, `.t64`, `.crt` o `.tap`.

## En la tarjeta SD

```
/cores/c64.bin            <- el núcleo
/bios/c64/basic.rom       <- las ROM del C64
/bios/c64/kernal.rom
/bios/c64/chargen.rom
/bios/c64/1541.rom        <- la de la unidad, solo para discos
/roms/c64/juego.d64       <- tus juegos: .d64 .g64 .d71 .prg .t64 .crt .tap
```

En el menú es la pestaña **Commodore 64**. Elige un juego y arranca: el
núcleo escribe `LOAD` y `RUN` por ti.

Para actualizar, sustituye `/cores/c64.bin`. No cambia nada más.

### Las ROM

Son de Commodore y no forman parte de este núcleo: usa tus propias copias.
Hay varias revisiones; las recomendadas son **KERNAL rev. 3 (901227-03),
BASIC 901226-01, CHARGEN 901225-01 y el DOS de la 1541 325302-01 +
901229-05**. La KERNAL rev. 2 y el DOS de la 1541-II también funcionan.

Para comprobar las tuyas y saber qué nombre lleva cada una en la tarjeta,
usa la sección *ROM del C64* de
[G&W Game Prep](https://julenvitoria.github.io/game-prep-retro-go-sd/) (en
el navegador, no se sube nada) o
[`tools/check_roms.py`](tools/check_roms.py). Todas las revisiones, con su
CRC32 y SHA-1: [Las ROM](docs/roms.es.md).

Si faltan, el núcleo avisa con *C64 ROMs missing* (o *1541 ROM missing*
con un disco).

### Juegos gratuitos para empezar

[wagiminator/C64-Games](https://github.com/wagiminator/C64-Games) (once
juegos originales, cada uno en disco, cartucho, programa y cinta) y
[retrobrews/c64-games](https://github.com/retrobrews/c64-games).

## Controles

| Game & Watch | C64 |
|---|---|
| Cruceta, B | joystick en el puerto 2, B es disparo (puerto 1 desde el menú de pausa) |
| A | ESPACIO |
| TIME | RETURN |
| GAME | el teclado en pantalla |
| START, SELECT (consola Zelda) | F1, RUN/STOP |
| PAUSE/SET | el menú de pausa |

- **Teclado en pantalla** (GAME): las teclas del C64 en el borde de arriba y
  de abajo, así que el juego sigue a la vista. Su tecla **D8** cambia el
  disco de la unidad 8, para juegos de varios discos: hazlo solo cuando el
  juego pida la siguiente cara.
- **Menú de pausa** (PAUSE/SET, y luego *Options*, u *Opciones* si Retro-Go
  está en español): el puerto del joystick, el botón de disparo (B, o A como
  hasta la v0.1.7), dónde queda la imagen en la pantalla y las opciones de
  carga (Fast disk, Fast tape, Load icon, y PLAY/STOP y rebobinar de la
  cinta).
- **Speed** (*Velocidad* si Retro-Go está en español), una opción de Retro-Go
  en ese mismo menú: el C64 de 0.5x a 3x, y el sonido con él. PAUSE/SET +
  TIME cambia entre 1x y otra velocidad, 1.5x la primera vez.

Todos los detalles: [Controles y menús](docs/controls.es.md).

## Cargar

- Mientras carga un disco sale un **disquete** pequeño en la esquina de abajo
  a la derecha, y un **casete** mientras se mueve la cinta. *Load icon* en el
  menú de pausa lo quita.
- **Fast disk** y **Fast tape** (los dos activados al principio) hacen que el
  C64 vaya todo lo rápido que puede la consola mientras carga: una cinta que
  tardaba más de 10 minutos tarda menos de 3. Con *Fast tape* una cinta carga
  sin sonido: quítalo para oír su cargador. Los cargadores de disco con
  música o imágenes en movimiento van a la velocidad de la máquina; una
  *Speed* por encima de 1x también los acelera.

Más: [Cargar juegos](docs/loading.es.md).

## Guardar

- **Los juegos que guardan en su propio disco** (récords, partidas) escriben
  el disco en la tarjeta unos segundos después de que pare la unidad, y al
  salir. Esas partidas se conservan al actualizar el núcleo.
- **Estados guardados**: guardar y cargar desde el menú de pausa, o cargar
  desde la lista de juegos (*Continuar*, o *Resume game* en inglés). Al
  apagar la consola la partida también se guarda, y al volver a encenderla
  sigue donde estaba. Desde la v0.1.7, un estado sigue cargando después de
  actualizar el núcleo o Retro-Go SD; los hechos con la v0.1.6 o anteriores
  se rechazan con un aviso.

## Compatibilidad

Todos los archivos de la tarjeta del autor (81 discos, cartuchos, programas
y cintas) se han arrancado en el PC, y también en la consola, todos menos
las segundas caras de los juegos de varios discos. En la consola van a 50
fotogramas por segundo sin cortes de sonido. Entre ellos: Robocop 2, Prince
of Persia (EasyFlash), Mayhem in Monsterland, Turrican II, Summer Games,
Winter Games, Zak McKracken y la demo Edge of Disgrace.

La lista completa: [Compatibilidad](docs/compatibility.es.md).

## Limitaciones conocidas

- **Protecciones en `.d64`:** algunos juegos necesitan el `.g64` del original
  (el `.d64` de The Last Ninja falla su protección tras el título).
- **Zak McKracken y Maniac Mansion** leen el joystick en el puerto 1: elígelo
  en el menú de pausa (se guarda para cada juego).
- **Aún no:** grabar en cinta, el C128.
- **Las demos muy pesadas** pueden bajar de 50 fotogramas por segundo en
  algunos momentos.
- Los bordes laterales de la imagen del C64 no se ven (la pantalla de la
  consola tiene 320 de ancho, como la imagen del C64 sin ellos).

## Más

- [Controles y menús](docs/controls.es.md)
- [Cargar juegos](docs/loading.es.md)
- [Compatibilidad](docs/compatibility.es.md)
- [Las ROM](docs/roms.es.md)
- [Cómo funciona y cómo compilarlo](docs/technical.es.md)

## Licencia

GPL v2, como retro-go ([COPYING](COPYING)). esp32cbm y esp32emu son MIT,
TLSF BSD: sus licencias están en `third_party/`. El SDK de núcleos de `port/sdk` viene del
firmware Retro-Go SD de sylverb, con el HAL de STMicroelectronics (BSD-3-Clause) y el
CMSIS de Arm (Apache-2.0): [port/sdk/LICENSES.md](port/sdk/LICENSES.md).

Sin relación con Commodore ni con Nintendo. Commodore 64 y el logo de Commodore, que se
ven en el lanzador, son marcas de sus dueños.
