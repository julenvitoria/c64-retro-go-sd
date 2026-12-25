# Controles y menús

[English](controls.md) | **Español** · [Volver al README](../README.es.md)

## Botones

| Game & Watch | C64 |
|---|---|
| Cruceta, B | joystick en el puerto 2, B es disparo (puerto 1 desde el menú de pausa) |
| A | ESPACIO |
| TIME | RETURN |
| GAME | el teclado en pantalla |
| START, SELECT (consola Zelda) | F1, RUN/STOP |
| PAUSE/SET | el menú de pausa |

## El teclado en pantalla (GAME)

Es el mismo de DosAT, DosXT y ScummVM, con las teclas del C64 en el borde
de arriba y de abajo, así que el juego sigue a la vista.

- Con la cruceta te mueves por las teclas (mantenida, repite) y A pulsa la
  tecla: se queda pulsada mientras mantengas A.
- B es DEL y TIME un SHIFT enganchado.
- SHIFT, C= y CTRL se enganchan para la siguiente tecla. Pulsando SHIFT otra
  vez se queda bloqueado (sale en rojo).
- Las flechas son las teclas de cursor y `Rst` es RESTORE.
- `X` cierra el teclado, y GAME también.
- **D8** lista por orden alfabético las imágenes de disco de la carpeta del
  juego, para meter otra en la unidad 8. Sirve para juegos de varios discos:
  cambia el disco solo cuando el juego lo pida («Put in side 1»). Un disco
  cambiado mientras el juego aún carga puede dejarlo atascado.

## El menú de pausa (PAUSE/SET, y luego Options)

**Speed**, una de las opciones de Retro-Go (en español sale como *Velocidad*,
dentro de *Opciones*), ajusta la velocidad del C64: 0.5x, 0.75x, 1x, 1.25x,
1.5x, 2x o 3x. PAUSE/SET + TIME pasa de 1x a 1.5x, o a la velocidad de la que
volviste la última vez con ese atajo, y vuelve, sin abrir el menú. El sonido
va con ella, más grave o más agudo, como el de una cinta. Un juego demasiado
exigente para la velocidad elegida va todo lo rápido que puede la consola.
Con el teclado en pantalla abierto va como mucho a 1x, para que cada
pulsación escriba su tecla una sola vez. La carga de un disco también: cierra
el teclado en cuanto hayas escrito (una cinta que acelera Fast tape sigue
igual de rápido). Un juego empieza siempre a 1x. Para las cargas, mira
[Cargar juegos](loading.es.md).

Además de las opciones de Retro-Go:

- **Joystick:** puerto 2 o 1. La mayoría de los juegos leen el 2; Maniac
  Mansion y Zak McKracken, el 1.
- **Fire button** (botón de disparo): B o A; el otro es ESPACIO. Al principio
  es B (hasta la v0.1.7 era A). En los menús y en el teclado en pantalla A
  sigue aceptando, sea cual sea el de disparo.
- **Screen** (pantalla): dónde quedan las 240 líneas de la pantalla de la
  consola dentro de la imagen del C64: *Middle* (20 líneas de borde arriba y
  abajo), *Top* (40 arriba) o *Bottom* (40 abajo, para juegos con sprites en
  el borde de abajo). Las 200 líneas del C64 se ven enteras en las tres.
- **Tape** (PLAY/STOP) y **Rewind tape** (rebobinar), para una `.tap`: para
  juegos que cargan más de la cinta después.
- **Fast tape**, para una `.tap`, y **Fast disk**, para un disco: mira
  [Cargar juegos](loading.es.md).
- **Load icon**, para discos y cintas: el disquete o el casete que sale
  mientras carga el juego. Mira [Cargar juegos](loading.es.md).

El puerto del joystick y la pantalla se guardan para cada juego, en
`/data/c64/<juego>.cfg`. El botón de disparo, Fast disk, Fast tape y Load
icon se guardan para todos los juegos.
