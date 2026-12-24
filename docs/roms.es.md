# Las ROM

[English](roms.md) | **Español** · [Volver al README](../README.es.md)

El núcleo necesita las ROM del propio C64, las que un C64 de verdad lleva en
sus chips. Son de Commodore y no forman parte de este núcleo: usa tus propias
copias, de una máquina tuya o de un paquete de C64 que tengas derecho a usar.

| En la tarjeta | Qué es | Para qué |
|---|---|---|
| `/bios/c64/basic.rom` | BASIC (8 KB) | todo |
| `/bios/c64/kernal.rom` | KERNAL (8 KB) | todo |
| `/bios/c64/chargen.rom` | juego de caracteres (4 KB) | todo |
| `/bios/c64/1541.rom` | el DOS de la unidad 1541 (16 KB) | solo discos |

El núcleo también acepta los nombres que les da VICE: `basic-901226-01.bin`,
`kernal-901227-03.bin`, `chargen-901225-01.bin`,
`dos1541-325302-01+901229-05.bin` y `dos1541ii-251968-03.bin` (y también
`c64basic.rom`, `c64kernal.rom`, `c64chargen.rom`, `basic`, `kernal`,
`chargen` y `dos1541`). Si faltan, avisa con *C64 ROMs missing*, o *1541 ROM
missing* con un disco.

## Comprueba las tuyas

- **En el navegador:** la sección *ROM del C64* de
  [G&W Game Prep](https://julenvitoria.github.io/game-prep-retro-go-sd/).
  Elige tus archivos y te dice qué ROM es cada uno, si vale y qué nombre
  ponerle. No se sube nada.
- **En un ordenador con Python:** [`tools/check_roms.py`](../tools/check_roms.py).

  ```
  python3 tools/check_roms.py mis-roms/
  python3 tools/check_roms.py --make /ruta/a/la/sd/bios/c64 mis-roms/
  ```

  La segunda línea además escribe las que valen en la tarjeta con su nombre.
  Divide el chip combinado del C64C y une las dos mitades de la 1541.

## Qué revisiones hay

Hay un solo BASIC, varias KERNAL y varias revisiones del DOS de la 1541.
**Recomendadas: KERNAL rev. 3, BASIC 901226-01, CHARGEN 901225-01 y el DOS de
la 1541 325302-01 + 901229-05.** Son las últimas revisiones del C64 y de la
1541 normales, con las que se hicieron y probaron la mayoría de los juegos, y
las que usa VICE.

«Probada» quiere decir que las pruebas del núcleo pasaron con ella (pantalla,
guardar y cargar en disco, cartuchos, cinta), y que discos, cintas,
programas y cartuchos arrancan solos. «MAME» quiere decir que el hash sale de
las listas de MAME: debería funcionar igual, pero no se ha probado aquí.

### BASIC (8 KB)

| ROM | CRC32 | SHA-1 | Funciona | |
|---|---|---|---|---|
| 901226-01 | `f833d117` | `79015323128650c742a3694c9429aa91f355905e` | sí, es la única | probada |

### KERNAL (8 KB)

| ROM | CRC32 | SHA-1 | Funciona | |
|---|---|---|---|---|
| rev. 3, 901227-03 | `dbe3e7c7` | `1d503e56df85a62fee696e7618dc5b4e781df1bb` | **sí, recomendada** | probada |
| rev. 2, 901227-02 | `a5c687b3` | `0e2e4ee3f2d41f00bed72f9ab588b83e306fdb13` | sí | probada |
| rev. 1, 901227-01 (1982, NTSC) | `dce782fa` | `87cc04d61fc748b82df09856847bb5c2754a2033` | no aconsejada: las cintas no cargan | probada |
| SX-64, 251104-04 | `2c5965d4` | `aa136e91ecf3c5ac64f696b3dbcbfc5ba0871c98` | no aconsejada: sin cinta, pantalla blanca | probada |
| Educator 64 (4064), 901246-01 | `789c8cc5` | `6c4fa9465f6091b174df27dfe679499df447503c` | no aconsejada: pantalla en blanco y negro | probada |
| Japonesa, 906145-02 | `3a9ef6f1` | `4ff0f11e80f4b57430d8f0c3799ed0f0e0f4565d` | no aconsejada: teclado japonés | probada |
| C64 Games System, 390852-01 | `505365d4` | `3ad6cc1837c679a11f551ad1cf1a32dd84ace719` | **no**: no tiene BASIC, así que discos, cintas y programas no arrancan | probada |
| Sueca | `f10c2c25` | `e4f52d9b36c030eb94524eb49f6f0774c1d02e5e` | no aconsejada | MAME |

### CHARGEN, el juego de caracteres (4 KB)

| ROM | CRC32 | SHA-1 | Funciona | |
|---|---|---|---|---|
| 901225-01 | `ec4272ee` | `adc7c31e18c7c7413d54802ef2f4193da14711aa` | **sí, recomendada** | probada |
| Japonesa, 906143-02 | `1604f6c1` | `0fad19dbcdb12461c99657b2979dbb5c2e47b527` | no aconsejada: caracteres japoneses | probada |
| C64C española, 325056-03 | `c890c175` | `4f57259fff9ef1963a4e87165a6f35ca23864c76` | no aconsejada: cambian algunos caracteres | MAME |
| Sueca | `bee9b3fd` | `446ae58f7110d74d434301491209299f66798d8a` | no aconsejada: cambian algunos caracteres | MAME |
| Sueca (alt.) | `377a382b` | `20df25e0ba1c88f31689c1521397c96968967fac` | no aconsejada: cambian algunos caracteres | MAME |

### Chip combinado del C64C (16 KB)

Los C64C más modernos llevan BASIC y KERNAL en un solo chip. Divídelo en dos:
sus primeros 8 KB son `basic.rom` y el resto `kernal.rom` (lo hacen
`check_roms.py --make` y la página web).

| ROM | CRC32 | SHA-1 | Funciona | |
|---|---|---|---|---|
| 251913-01 (BASIC + KERNAL rev. 3) | `0010ec31` | `765372a0e16cbb0adf23a07b80f6b682b39fbf88` | sí, una vez dividido | probada |

### DOS de la 1541 (16 KB)

| ROM | CRC32 | SHA-1 | Funciona | |
|---|---|---|---|---|
| 325302-01 + 901229-05 (también la 355640-01 de la 1541-II) | `57224cde` | `ab16f56989b27d89babe5f89c5a8cb3da71a82f0` | **sí, recomendada** | probada |
| 1541-II, 251968-03 | `899fa3c5` | `d3b78c3dbac55f5199f33f3fe0036439811f7fb3` | sí | probada |
| 1541C, 251968-01 | `1b3ca08d` | `8e893932de8cce244117fcea4c46b7c39c6a7765` | debería | MAME |
| 1541C, 251968-02 | `2d862d20` | `38a7a489c7bbc8661cf63476bf1eb07b38b1c704` | debería | MAME |

La 1541 original lleva su DOS en dos chips de 8 KB: el 325302-01 (la mitad de
abajo, `$C000`) y uno del 901229-01 al -06 (la mitad de arriba, `$E000`).
Únelos, primero la mitad de abajo, en un solo `1541.rom` de 16 KB.

| Mitad | CRC32 | SHA-1 | |
|---|---|---|---|
| 325302-01 (abajo) | `29ae9752` | `8e0547430135ba462525c224e76356bd3d430f11` | probada |
| 901229-01 (arriba) | `9a48d3f0` | `7a1054c6156b51c25410caec0f609efb079d3a77` | MAME |
| 901229-02 (arriba) | `b29bab75` | `91321142e226168b1139c30c83896933f317d000` | MAME |
| 901229-03 (arriba) | `9126e74a` | `03d17bd745066f1ead801c5183ac1d3af7809744` | MAME |
| 901229-04 (arriba) | `102457cd` | `c67f13f13305e4e2100b7f79b6ca2089af07289f` | MAME |
| 901229-05 (arriba) | `361c9f37` | `f5d60777440829e46dc91285e662ba072acd2d8b` | probada |
| 901229-06 (arriba) | `3a235039` | `c7f94f4f51d6de4cdc21ecbb7e57bb209f0530c0` | MAME |

Las ROM de sustitución como JiffyDOS necesitan el mismo cambio en el C64 y en
la unidad, y el núcleo no las admite.
