# Cómo funciona y cómo compilarlo

[English](technical.md) | **Español** · [Volver al README](../README.es.md)

## La emulación

La emulación es [esp32cbm](https://github.com/rlucencic/esp32cbm), el C64 de
Robert Lucencic para el ESP32: un 6510 exacto al ciclo de bus, el VIC-II, el
SID, las dos CIA y una unidad 1541 de verdad con su propio 6502, así que los
cargadores rápidos y la mayoría de las protecciones funcionan como en la
máquina. Está recortada para caber en la memoria de la consola y comprobada
contra el original en el PC, y sus tiempos contra
[VICE](https://vice-emu.sourceforge.io).

- **Imagen:** la pantalla de 320 x 200 y 40 líneas de borde (20 arriba y 20
  abajo, o como las ponga *Screen* en el menú de pausa), 320 x 240, píxel a
  píxel. Los bordes laterales quedan fuera. La pantalla de la consola se
  pone a 50,125 Hz, el ritmo del propio C64 PAL, así que el scroll va suave y
  cada fotograma tiene sus 20 ms enteros.
- **Sonido:** el SID a 31200 Hz y en su tono: el remuestreo sigue el reloj
  del sonido frente al de la pantalla.
- **Velocidad:** un C64 PAL, 50,125 fotogramas por segundo. A otra *Speed*, o
  en una carga que aceleran Fast disk o Fast tape
  ([`port/speed.h`](../port/speed.h)), cada refresco del panel vale tantos
  fotogramas del C64: como mucho se dibuja uno, y de los demás solo se calcula
  lo que la máquina puede notar (los choques de sprites, no los píxeles), así
  que 2x cuesta menos del doble que 1x. Las muestras del SID suenan a la
  velocidad que se alcanza.
- **Menú de pausa:** pinta sobre los dos búferes de la pantalla, así que la
  imagen se guarda aparte mientras está abierto (4 bits por píxel, 38 KB del
  heap): es la que se ve detrás del menú y en la miniatura de un estado
  guardado desde él.
- **Estados guardados:** un estado son los valores de la máquina uno a uno,
  módulo a módulo (`src/state.c`): sin direcciones y sin nada de la memoria
  propia del núcleo, así que carga con cualquier firmware y en versiones
  posteriores del núcleo, y el programa de PC carga los de la consola. Unos
  70 KB; 260 KB con un disco, 430 KB con uno de dos caras y 90 KB con un .G64.
  Lleva el disco como lo tenía la unidad y solo sirve para su propio juego.
  Los de la v0.1.6 o anteriores (la memoria del núcleo tal cual) se rechazan.
- **Aún no:** grabar en cinta, el C128.

## Compilar

```
make            # build/cbm_host: la emulación en el PC, sin ventana
make test       # la versión de la consola contra la de esp32cbm, pantallas y discos
make -C port    # port/c64.bin, con la toolchain de Arm (GCC_PATH=...)
```

`make test` necesita tus propias ROM en `build/roms` (`c64basic.rom`,
`c64kernal.rom`, `c64chargen.rom`, `1541.rom`; o `C64_ROMS=carpeta`). El
repositorio no guarda ni descarga ninguna, así que el proceso de GitHub
compila con `make runners` y el núcleo de la consola, sin las pruebas.

## El código

- [`third_party/`](../third_party): la emulación de esp32cbm y el 6502 de
  esp32emu tal como los tiene upstream ([`tools/vendor_cbm.py`](../tools/vendor_cbm.py)),
  más [`patches/cbm-console.patch`](../patches/cbm-console.patch): casi todo
  tras defines apagados por defecto -- los discos pista a pista (252 KB menos
  por D64), la imagen de 320 x 240 dibujada directamente en la pantalla, los
  cartuchos leídos en su sitio, los enganches del datasette -- y algunos
  cambios en todas las compilaciones: fotogramas de 19.656 ciclos exactos, la
  línea de barrido leída al final de una línea, los sprites en el borde, la
  comprobación de las líneas ya dibujadas y los sprites dibujados de cuatro
  en cuatro píxeles.
- [`src/tape.c`](../src/tape.c): el datasette, escrito para este núcleo.
- [`src/state.c`](../src/state.c): el archivo de los estados guardados, escrito para este núcleo.
- [`port/`](../port): la parte de la consola -- pantalla, sonido, botones,
  la memoria, el arranque automático, el icono de carga.
- [`tests/regress.py`](../tests/regress.py), [`tests/speed_test.c`](../tests/speed_test.c),
  [`tests/sid_test.c`](../tests/sid_test.c): lo que ejecuta `make test`.
