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
- **Velocidad:** un C64 PAL, 50,125 fotogramas por segundo.
- **Estados guardados:** un estado es la memoria del núcleo tal cual, menos
  el espacio libre de su montón (160 a 380 KB; en la consola, el de un juego
  de cartucho se guarda en menos de un segundo). Por eso solo carga en la
  misma compilación del núcleo y el mismo juego: un núcleo nuevo no carga los
  estados de uno anterior.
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
  más [`patches/cbm-console.patch`](../patches/cbm-console.patch): cada
  cambio tras un define apagado por defecto -- los discos pista a pista
  (252 KB menos por D64), la imagen de 320 x 240 dibujada directamente en la
  pantalla, los cartuchos leídos en su sitio, los enganches del datasette.
- [`src/tape.c`](../src/tape.c): el datasette, escrito para este núcleo.
- [`port/`](../port): la parte de la consola -- pantalla, sonido, botones,
  la memoria, el arranque automático, el icono de carga.
- [`tests/regress.py`](../tests/regress.py): lo que ejecuta `make test`.
