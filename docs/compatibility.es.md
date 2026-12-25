# Compatibilidad

[English](compatibility.md) | **Español** · [Volver al README](../README.es.md)

Qué funciona: los juegos de la tarjeta del autor (18-12-2026, núcleo 991b4c3
y v0.1.1, la misma emulación; las versiones posteriores se han vuelto a
probar donde se indica).

Dos pasadas por los 81 archivos de `/roms/c64` de la tarjeta:

- **PC** (`build/crop/cbm_host`, la emulación tal como va en la consola):
  cada archivo arrancado como lo arranca el núcleo (discos: `LOAD"*",8,1` y
  `RUN` cuando el BASIC espera con la unidad parada; cintas: `LOAD` y PLAY),
  200 s (las cintas 420 s), ESPACIO y disparo pulsados tras el arranque, una
  captura cada 10 s.
- **Consola** (Game & Watch de Zelda, el núcleo desde la tarjeta): el mismo
  arranque, luego 20 s de ESPACIO y disparo, contando fotogramas por segundo,
  cortes de sonido y fallos de memoria. Los discos de día (volumen 4); los
  cartuchos, programas y cintas de noche (v0.1.1, volumen 0 y la pantalla
  apagada: el sonido se sigue generando y sus cortes se cuentan).

En la consola todos los juegos medidos fueron a 50,0-50,7 fotogramas por
segundo sin cortes de sonido ni fallos de memoria, salvo donde Fast disk
hacía una carga en ese momento (bajan los fotogramas que se ven mientras
corren los de más, en silencio a propósito): Honeybee, Maniac Mansion, Quod
Init Exit, Summer Games, Trolley Follies, Turrican II.

| Juego | PC | Consola |
|---|---|---|
| algol.d64, atomheart.d64, captaincloudberry.d64, electricwarrior.d64, explodingfish.d64, gruniozerca.d64, gulp-disco.d64, icebloxplus.d64, joegunngold.d64, lumberjack.d64, mayhem-in-monsterland.d64, mazeofdeath.d64, nanakoincastle.d64, sentence.d64, sirababol.d64, snafu.d64 | título o partida | 50 f/s |
| honeybee.d64, maniac-mansion-a.d64, quodinitexit.d64, summer-games.d64 | título o partida | 50 f/s, carga con Fast disk |
| edge-of-disgrace-0.d64 (+1a, 1b con D8 del teclado) | demo; en 1a (metido cuando lo pide, sin pulsar tecla) sus partes siguen pasados los 13 minutos (hasta el 19-12-2026 una parte hacia el minuto 9 colgaba la CPU: los fotogramas duraban unos ciclos de más y el temporizador de la CIA 1 se desfasaba del raster; comprobado contra VICE 3.9) | 50 f/s en sus partes de sprites; en 1a (19-12-2026) casi todas las partes a 50 f/s y unas pocas pesadas a 45-48; y (19-12-2026, tras el arreglo) pasa de los 13 minutos a 50 f/s |
| robocop2.crt | partida | 50 f/s; guardar, cargar, y apagar y encender, comprobados |
| itsmagic.d64 | pregunta «use the fastloader? (Y/N)» | espera esa tecla (teclado en pantalla) |
| last-ninja-a.d64 | título, y luego falla la protección | necesita el .g64 del original |
| winter-games.d64 | pregunta «PAL/NTSC fastload (Y/N)» | Y (escrita con el teclado en pantalla): su cargador rápido y luego la ceremonia a 50 f/s sin cortes de sonido; N también funciona |
| zak-mckracken-boot.d64 (+ zak-mckracken-1 con D8 del teclado) | la intro del cracker y luego «Put in side 1»; cara 1: la intro del juego | joystick en el puerto 1 (menú de pausa). Disparo para pasar la intro, D8 solo cuando sale «Put in side 1» (un disco cambiado mientras carga el arranque deja una pantalla azul), disparo: la intro del juego a 50 f/s, sin cortes de sonido (19-12-2026) |
| maniac-mansion-a.d64 (+ maniac-mansion-b con D8) | elegidos los chicos, START, la intro, «Put in side 2»; cara 2: el juego, sus verbos | no probado en la consola (el mismo cambio que el de Zak); joystick en el puerto 1 |
| last-ninja-b, turrican2-b, edge-of-disgrace-1a/1b, zak-mckracken-2 | segundas caras | con D8 del teclado |
| thevicesquad.d64, tombstones.d64, uwolquestformoney.d64, zilspleef.d64 | título o partida | 50 f/s |
| trolleyfollies.d64, turrican2-a.d64 | título o partida | 50 f/s, carga con Fast disk |
| fleetfoot, gulp, gumdrop, jetdash, nighthold, prince-of-persia, shadow-of-the-beast, skyhop, sunrush, swarm, thorn, vexor, zyron (.crt) | título o partida | 50 f/s |
| los 24 .prg (100box ... wtf) | título, menú o partida | 50 f/s |
| lsstrilogy, tai-pan-a, v, zyron-cinta, great-escape (.tap) | carga y título o partida | 50 f/s una vez cargado, sin cortes de sonido. Lo que tardan en cargar: [Cargar juegos](loading.es.md) |

Notas:
- shinobidenzero.prg: al acabar la partida, el disparo («rewind time»)
  reinicia el C64 al BASIC; en el PC también, así que por lo que se ve es
  cosa del propio juego.
- Muchos de los PRG pequeños (las entradas de 4 KB de concurso de Cout Games)
  se quedan en un menú de texto esperando una tecla; el teclado en pantalla
  (GAME) la escribe.

Apagar en un juego (POWER) y volver a encender: comprobado en la consola de
las dos maneras. Desde el modo de espera, el juego sigue desde la memoria;
desde un arranque en frío, el núcleo carga `/data/off.sav` (171 KB para
Robocop 2, 0,2 s) y sigue donde estaba.

Ya están medidos en la consola todos los archivos de la tarjeta menos las
segundas caras (a las que se llega con D8).

v0.1.4 (20-12-2026, el icono de carga): Summer Games y la cinta de ZYRON,
vueltos a probar en la consola: las mismas velocidades y las cargas igual
de rápidas que antes.

v0.1.5 (20-12-2026, el disquete del icono redibujado): las mismas dos, a las
mismas velocidades. v0.1.6 (la misma emulación, compilada por GitHub): igual.

v0.1.7 (23-12-2026, los estados guardados nuevos): en la consola, Summer
Games y la cinta de ZYRON van a las mismas velocidades. Guardar y cargar
desde el menú de Retro-Go: un disco (Summer Games, 522 ms al guardar y 332 ms
al cargar), una cinta (ZYRON, 141 y 90 ms) y un cartucho (Fleet Foot, 141 y
91 ms). «Apagar» («Power off» en inglés) en Atom Heart, abierto desde la
lista, y luego POWER: la partida sigue donde estaba, y vuelve a guardar y
cargar. Un estado de la v0.1.6 se rechaza con el aviso, el juego sigue y el
archivo se queda como estaba.

La misma v0.1.7 en la consola con un Retro-Go SD más nuevo (v2.0.0-rc2-8):
Summer Games se guardó y se cargó desde el menú de Retro-Go en plena carga
del disco; después terminó de cargar y fue a 50 fotogramas por segundo. La
cinta de ZYRON, igual, a media carga; Fleet Foot (cartucho) guardó y cargó; y
«Apagar» en Bapple-Ships, abierto desde la lista, y luego POWER: la misma
pantalla, punto por punto. Con la v2.0.0-rc2 oficial solo se ha probado en el
emulador (gwemu): la lista, el menú, guardar y cargar.

v0.1.8 (24 y 25-12-2026, la opción Speed y cargas más rápidas), en la consola
a volumen 0. A 3x, jugando: Robocop 2, Mayhem in Monsterland, Prince of
Persia, Shadow of the Beast, ZYRON, Fleet Foot, Swarm y Vexor la mantienen, y
Sunrush llega a 2.9x; Turrican II llega a 2.1x. La demo Edge of Disgrace se
queda entre 1.1x y 1.4x. Los ligeros muestran 50 imágenes por segundo y los
pesados, de 27 a 34. 0.5x y 0.75x se probaron en Robocop 2, Turrican II y
Edge of Disgrace. Ni un corte de sonido a ninguna velocidad, ni cambiando de
velocidad una y otra vez en un juego (Robocop 2) y en plena carga de un disco
y de una cinta (Turrican II, ZYRON).

Cargas a 1x, v0.1.7 y v0.1.8, desde el arranque del C64 hasta el mismo
fotograma del C64: Maniac Mansion 29,8 y 21,1 s, Summer Games 63,3 y 49,8 s,
Turrican II 57,9 y 45,5 s, y Last Ninja, hasta un punto de su presentación,
que tiene música, 56,0 y 54,1 s (34,9 s a 2x). Hasta que la cinta ha cargado:
ZYRON 37,9 y 30,4 s, Little Sara Sister 37,0 y 24,9 s; solo con la v0.1.8,
Tai-Pan 91 s, V 115 s y The Great Escape 160 s.

Estados guardados y cargados con la sonda de pruebas, no desde el menú, a 3x
(Robocop 2) y en plena carga de una cinta (ZYRON) y de un disco (Maniac
Mansion), que después cargaron hasta el final. Un estado guardado con la
v0.1.7 (ZYRON) carga en la v0.1.8 y el juego sigue. Speed en el menú de
pausa, PAUSE/SET + TIME, y 1x con el teclado abierto: como deben.

Con Retro-Go v2.0.0 (25-12-2026): los estados guardados desde el menú de pausa
muestran el juego en su miniatura (Gulp), el disparo en B (Sunrush, Gulp),
ZYRON a 3,0x y Sunrush a 2,8x, sin huecos de sonido.
