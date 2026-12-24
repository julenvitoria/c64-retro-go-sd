# Cargar juegos

[English](loading.md) | **Español** · [Volver al README](../README.es.md)

## Cómo arranca cada tipo de archivo

- **Discos** (`.d64`, `.g64`, `.d71`): van a la unidad 8. El núcleo escribe
  `LOAD"*",8,1` cuando el BASIC está listo y `RUN` al terminar la carga. Un
  juego que guarda (récords, partidas) escribe el disco en la tarjeta unos
  segundos después de que pare la unidad, y al salir.
- **Programas** (`.prg`, `.t64`): se ponen en memoria como haría LOAD, y RUN.
  Antes de eso, el arranque del propio C64 pasa deprisa.
- **Cartuchos** (`.crt`: normal, Ocean, Fun Play, Super Games, System 3,
  Dinamic, Magic Desk, Simons' BASIC, EasyFlash de solo lectura): arrancan
  solos. Se leen desde la flash, así que caben también los grandes.
- **Cintas** (`.tap`): se reproducen en el C64 como lo hace el datasette,
  pulso a pulso, así que también funcionan los cargadores turbo. El núcleo
  escribe `LOAD` con PLAY pulsado, y `RUN` al terminar la carga. El menú de
  pausa tiene también PLAY/STOP y rebobinar, para juegos que cargan más de
  la cinta después.

## Juegos de varios discos

Pon todos los discos en la misma carpeta. Cuando el juego pida otra cara
(«Put in side 2»), abre el teclado en pantalla (GAME), pulsa **D8** y elige
el disco. Cámbialo solo cuando el juego lo pida: un disco cambiado mientras
el juego aún carga puede dejarlo atascado. Mira
[Controles y menús](controls.es.md).

## Fast disk (carga rápida de disco)

Mientras la unidad carga con la pantalla quieta y en silencio (LOADING, una
pantalla vacía, una imagen fija), el C64 va todo lo rápido que puede la
consola, y solo se dibujan unos pocos de sus fotogramas. Su arranque y la
espera antes del `RUN`, hasta que para la unidad, pasan igual de rápido. Un
cargador con música o imágenes en movimiento, o una demo que carga mientras
se ve, va a la velocidad de la máquina, y también cualquier carga mientras el
teclado en pantalla esté abierto. Activado al principio; **Fast disk** en el
menú de pausa lo quita (se recuerda).

## Fast tape (carga rápida de cinta)

Mientras se mueve la cinta, y mientras arranca el C64, este va todo lo rápido
que puede la consola, sin sonido, y el núcleo pulsa C= por ti en FOUND. Una
vez cargado, el juego va a su velocidad y con su sonido. Activado al
principio; **Fast tape** en el menú de pausa lo quita (se recuerda).
Desactivado, una cinta tarda lo mismo que en un C64 de verdad, con la música
de su cargador.

Tiempos en la consola con Fast tape activado, desde que arranca el C64 hasta
que la cinta ha cargado (desactivado, van de minuto y medio con ZYRON a diez
y medio con The Great Escape):

| Cinta | Fast tape activado |
|---|---|
| Little Sara Sister | 25 s |
| ZYRON | 30 s |
| Tai-Pan | 91 s |
| V | 115 s |
| The Great Escape | 160 s |

## Speed, para las demás cargas

Una **Speed** por encima de 1x (la opción de Retro-Go en el menú de pausa,
*Velocidad* si está en español, o PAUSE/SET + TIME) también acelera las
cargas que Fast disk deja como están, las que tienen música o imágenes en
movimiento, y una cinta con Fast tape quitado, con su música. Las cargas que
ya aceleran Fast disk o Fast tape van siempre todo lo rápido que puede la
consola, diga lo que diga Speed. Vuelve a 1x para jugar.

## El icono de carga

Mientras carga un disco (con la luz de la unidad encendida o el motor en
marcha) sale un disquete pequeño en la esquina de abajo a la derecha de la
pantalla, sobre el borde del C64; mientras se mueve una cinta, un casete.
Desaparece en cuanto termina la carga. En la pantalla *Top*, que no deja
borde abajo, sale en la esquina de arriba a la derecha. Activado al
principio; **Load icon** en el menú de pausa lo quita (se recuerda).

Algunas demos y juegos cargan mientras se juega: entonces el icono sale
también durante la partida, porque la unidad de verdad está leyendo.
