# ESPectrum para Game & Watch (Retro-Go SD)

[English](README.md) | **Español**

Un emulador de ZX Spectrum para la Nintendo Game & Watch con el firmware
[Retro-Go SD](https://github.com/sylverb/game-and-watch-retro-go-sd) de sylverb, versión
2.0.0-rc1 o posterior (o su rama `external_cores`). La versión 1.4.1 y anteriores no pueden
cargar cores desde `/cores/`.

Es [ESPectrum](https://github.com/EremusOne/ESPectrum), de Víctor Iborra (Eremus) y David
Crespo, llevado del ESP32 a la Game & Watch como core de Retro-Go: la emulación es la de
ESPectrum, con sus tiempos exactos (memoria contendida, efectos de borde, multicolor, bus
flotante) y el chip de sonido AY-3-8912, y este proyecto añade la parte de la consola:
pantalla, sonido, botones, un teclado en pantalla, menús y save states.

No incluye juegos, ni los incluirá: pon los tuyos.

## Versión actual: v0.2.1

| Fichero | Qué es |
|---|---|
| `/cores/espectrum.bin` | El core |
| `/bios/zxspectrum/*.rom` | Las ROM del Spectrum: 48K, 128K, +2, +2A/+3, Pentagon y TR-DOS |

Qué cambia en cada versión: [CHANGELOG.md](CHANGELOG.md).

**ESPectrum 1.5.** Este port parte de ESPectrum 1.4.15, la última versión que hay en GitHub.
ESPectrum 1.5 ya ha salido, pero su código todavía no está publicado. Cuando lo esté, se
traerán aquí sus novedades que encajen en la Game & Watch. También lee discos de +3, así que
se comparará su disquetera con la de este port (el controlador de Caprice32) y se quedará la
que funcione mejor.

## Compatibilidad

✅ probado en la consola · 🟡 debería funcionar, aún sin probar en la consola · ❌ no soportado

| Máquina o fichero | Estado | Notas |
|---|:-:|---|
| ZX Spectrum 48K | ✅ | |
| ZX Spectrum 128K | ✅ | con el chip de sonido AY |
| ZX Spectrum +2 | ✅ | el gris: un 128K con su propia ROM y pantalla de inicio |
| ZX Spectrum +2A | ✅ | |
| ZX Spectrum +3 | ✅ | el +2A con su disquetera |
| Pentagon 128 | ✅ | con la Beta Disk para TR-DOS |
| Snapshots `.z80` | ✅ | se abren al momento, en el modelo con el que se hicieron |
| Snapshots `.sna` | ✅ | los de 128K se abren en el Pentagon, como en ESPectrum (el formato no dice el modelo) |
| Snapshots `.sp` | 🟡 | el core los abre, pero la lista de juegos no los muestra: el firmware tiene sitio para 29 caracteres de extensiones, y `.dsk` ocupó su lugar |
| Snapshots `.szx` | ❌ | |
| Cintas `.tap` | ✅ | cargan al instante; ver *Cintas y discos* |
| Cintas `.tzx` | ✅ | suenan como una cinta de verdad, aceleradas mientras cargan |
| Discos TR-DOS `.trd`, `.scl` | ✅ | arrancan solos en el Pentagon |
| Discos de +3 `.dsk` | ✅ | arrancan solos en el +3; solo lectura (el disco está protegido contra escritura) |

Probados en la consola, entre otros: Manic Miner, Jet Set Willy, Dizzy, Myth: History in
the Making, SWIV, Navy Moves, RoboCop, Double Dragon III, NARC, Light Force, la aventura de
texto Buckaroo Banzai, la demo Mescaline (versiones de 48K, 128K y Pentagon) y, en disco de
+3, Feud. En un PC se
abrieron uno a uno 20.469 ficheros de una colección grande: arranca el 99,5 %.

Abre una sección:

<details>
<summary><b>Instalación</b></summary>

1. Descomprime el zip de la release en la raíz de la SD. Deja `espectrum.bin` en `/cores/`
   y las ROM del Spectrum en `/bios/zxspectrum/`. Al actualizar, los ficheros nuevos
   sustituyen a los antiguos: no borres nada a mano.
2. Pon tus juegos en `/roms/zxspectrum/`. Pueden ir en subcarpetas. Retro-Go muestra como
   mucho 1.000 ficheros por carpeta, así que reparte una colección grande en varias.
3. El menú muestra una pestaña nueva, **ZX Spectrum**.

**ROM.** El core las lee de la tarjeta, con los nombres que usa
[Fuse](https://fuse-emulator.sourceforge.net/). El zip de la release ya las trae todas:

| Modelo | Fichero(s) en `/bios/zxspectrum/` |
|---|---|
| 48K | `48.rom` |
| 128K | `128-0.rom` y `128-1.rom` (o `128.rom`, las dos en un fichero de 32 KB) |
| +2 | `plus2-0.rom` y `plus2-1.rom` (o `plus2.rom`); sin ellas, las del 128K |
| +2A y +3 | `plus3-0.rom` … `plus3-3.rom` (o `plus3.rom`, 64 KB) |
| Pentagon 128 | `128p-0.rom` y `128p-1.rom` (o `pentagon.rom`) |
| TR-DOS (Pentagon) | `trdos.rom` |

Las de Amstrad (48K, 128K, +2, +2A/+3 y las del Pentagon, que son las del 128K) se distribuyen con
su [permiso](http://www.worldofspectrum.org/permits/amstrad-roms.txt) para usarlas con
emuladores; la de TR-DOS es de Technology Research y va incluida igual que en ESPectrum.
Ver `ROMS-COPYRIGHT.txt`.

**Carpetas de la SD**

| Carpeta | Qué hay |
|---|---|
| `/cores/espectrum.bin` | El core |
| `/bios/zxspectrum/` | Las ROM del Spectrum |
| `/roms/zxspectrum/` | Tus juegos |
| `/data/zxspectrum/` | Los save states, que guarda ahí el firmware (`<juego>-N.sav`) |
| `/data/zxspectrum/cfg/` | Los ajustes de cada juego: joystick y teclas de A y TIME (`<juego>.cfg`) |
| `/data/zxspectrum/tmp/` | El índice de la cinta que esté cargada; se puede borrar |

</details>

<details>
<summary><b>Controles</b></summary>

| Botón | En el juego | Con el teclado abierto |
|---|---|---|
| Cruceta | Joystick (el tipo, en el menú) | Moverse por las teclas |
| B | Disparo | Pulsar la tecla elegida (se mantiene mientras sujetas B) |
| A | ENTER (cualquier tecla: ver el menú) | BORRAR (mantenido, repite) |
| TIME | ESPACIO (cualquier tecla: ver el menú) | — |
| GAME | Abrir el menú del core | Cerrar el teclado (START también) |
| PAUSE/SET | Menú de Retro-Go | Menú de Retro-Go |

En la Zelda, **SELECT** también abre el menú del core y **START** abre el teclado
directamente.

**Teclado en pantalla**: las 40 teclas del Spectrum. **CAP** (Caps Shift) y **SYM** (Symbol
Shift) se quedan pulsadas para la siguiente tecla: eliges CAP y luego la tecla. Al mantener
una dirección de la cruceta sigue moviéndose, como las teclas de un ordenador.

**Joysticks**: Kempston, Sinclair (6 7 8 9, disparo 0), Cursor (5 6 7 8, disparo 0) o QAOP
con Espacio para disparar. Las instrucciones del juego o su primer menú suelen decir cuál
lee: elige el mismo en el menú del core.

</details>

<details>
<summary><b>El menú del core (GAME)</b></summary>

Un menú al estilo del de ESPectrum; el juego espera mientras está abierto. Arriba y abajo
eligen, B entra o lo hace, A vuelve atrás (o lo cierra en el primer nivel), ← → cambian un
valor o pasan página en una lista, GAME lo cierra.

- **Teclado**: el teclado en pantalla.
- **Cinta**: *Play / Stop* (y el bloque por el que va), *Rebobinar*, *Ir a un bloque* (los
  bloques de la cinta: programas, datos, pausas…), *Meter otra cinta* (los `.tap`/`.tzx` de
  la carpeta del juego, primero los de nombre más parecido: la cara B, la siguiente parte).
- **Disco (+3)** o **Disco (TR-DOS)**: mete otro disco de la carpeta en la unidad A (`.dsk`
  en el +3, `.trd`/`.scl` en el Pentagon), para juegos de varios discos o caras.
- **Máquina**: el *Modelo* (48K, 128K, +2, +2A, +3, Pentagon), *Abrir el juego otra vez* (las cintas, en ese modelo) y *Reset
  a BASIC* en ese modelo.
- **Joystick y botones**: el tipo de joystick y la tecla que pulsan A y TIME (← → recorren
  las 40 teclas).
- **POKE**: una dirección y un valor (B sobre uno de ellos: ← → eligen la cifra, ↑ ↓ la
  cambian) y *Hacer el POKE*: vidas infinitas y similares.

El tipo de joystick y las teclas de A y TIME se guardan para cada juego, en
`/data/zxspectrum/cfg/<juego>.cfg`. El último joystick elegido es también el que usa un
juego nuevo.

</details>

<details>
<summary><b>Opciones (PAUSE/SET → Opciones)</b></summary>

- **Modelo (cintas)**: el Spectrum con el que se abren los `.tap` y `.tzx` (48K por
  defecto). Los snapshots y los discos eligen el suyo.
- **Pantalla**: *Con borde* (la imagen entera, 1:1) o *Ampliada* (la pantalla de 256x192
  sin el borde, 1,25 veces más grande).
- **Carga rápida de cintas**: un `.tzx` va todo lo rápido que puede la consola mientras
  suena la cinta (Sí por defecto).
- **Icono de carga**: una casete o un disquete pequeño abajo a la derecha mientras carga
  una cinta o un disco (Sí por defecto).

Estas cuatro son las mismas para todos los juegos.

</details>

<details>
<summary><b>Cintas y discos</b></summary>

- Las cintas **`.tap`** cargan al instante: la carga rápida de ESPectrum teclea `LOAD ""`
  sola y lee cada bloque directamente a la memoria. Si el juego carga el resto con un
  cargador propio, la cinta se pone a sonar sola.
- Las cintas **`.tzx`** suenan como una cinta de verdad, con sus cargadores turbo y sus
  protecciones, aceleradas mientras cargan. Si un bloque de «parar la cinta» la detiene,
  sigue sola cuando el juego espera la parte siguiente.
- **Juegos de 128K**: una cinta con "128" en el nombre se abre en un 128K, y un juego que
  reinicia el 48K porque necesita un 128K se vuelve a abrir solo en un 128K. Si no, elige
  el modelo en el menú del core (*Máquina*) o en las opciones.
- **Juegos multicarga** (un nivel nuevo desde la cinta): siguen leyendo la misma cinta,
  déjala puesta. Para un juego en dos cintas o dos caras, *Cinta → Meter otra cinta*.
- Los **discos TR-DOS** se abren en un Pentagon con la Beta Disk, que arranca el disco
  solo (`RUN`, o `RUN "nombre"` con su primer programa en BASIC si el disco no tiene
  `boot`).
- Los **discos de +3** (`.dsk`, normales o extendidos) se abren en un +3, y el core elige
  *Loader* en su menú, que arranca el disco (su sector de arranque o su programa `DISK`). Un
  disco que Loader no puede arrancar (utilidades, datos) se abre en +3 BASIC con `CAT`, la
  lista de sus ficheros: carga uno con `LOAD "nombre"` desde el teclado. El disco está protegido contra escritura: un
  juego que guarda en disco lo avisa, y para guardar la partida están los save states.

</details>

<details>
<summary><b>Partidas guardadas</b></summary>

- **Save states de Retro-Go**: PAUSE/SET → Guardar / Cargar, con los huecos del firmware y
  sus vistas previas, como en los demás cores. Son snapshots propios de ESPectrum (`.esp`)
  y guardan también la cinta (cuál, por dónde va, si está sonando) y el disco que hay en
  la unidad, así que un juego que carga de cinta o de disco sigue después de cargar la
  partida.

</details>

<details>
<summary><b>Si un juego no arranca</b></summary>

- **Se queda en la pantalla de título**: muchos juegos esperan una tecla, a menudo
  ESPACIO. Pulsa TIME (ESPACIO si no la cambias) o A (ENTER), o abre el teclado.
- **Vuelve a la pantalla de Sinclair o se cuelga al cargar**: puede que necesite un 128K.
  Elige *Máquina → Modelo → 128K* en el menú del core y luego *Abrir el juego otra vez*.
- **La cinta se para y no pasa nada**: abre *Cinta* en el menú del core y elige *Play*. Si
  el juego quiere un bloque que no es el siguiente, *Ir a un bloque*.
- **Los controles no hacen nada**: elige otro tipo de joystick en *Joystick y botones*; el
  juego puede leer Sinclair o el teclado, no Kempston. Algunos juegos piden los controles
  en su primera pantalla.
- Las **aventuras de texto** se juegan con el teclado en pantalla: escribe la orden y pulsa
  A (ENTER).

</details>

<details>
<summary><b>Cómo está hecho</b></summary>

- `src/espectrum/` es la emulación de ESPectrum (commit `2a2c335` del original, la
  v1.4.15): Z80, memoria, puertos, dibujo de la ULA, AY, snapshots, cintas y el WD1793 de
  la Beta Disk. Los pocos cambios están marcados con `GW_PORT`.
- `src/compat/` sustituye a ESP-IDF, FreeRTOS, FabGL y ESP32Lib, para que la emulación
  compile sin ellos.
- `src/gw/` es la parte de la consola: el bucle de cada imagen, la imagen en modo de paleta
  de 8 bits (la mitad de memoria que RGB565), el sonido, los botones, el teclado, el menú y
  los save states. El Z80 y el dibujo van en ITCM, la memoria más rápida del procesador.
- `host/zx_host` es la misma emulación en un PC, sin ventana: guarda imágenes y un WAV, y
  es con lo que se probaron los 20.469 ficheros de la comprobación de compatibilidad.

</details>

<details>
<summary><b>Compilar</b></summary>

Hace falta `arm-none-eabi-gcc` (el de la plantilla) y Python 3.

```sh
make                 # espectrum.bin (el compilador en el PATH, o GCC_PATH=...)
make ITCM=0          # sin el segmento en ITCM
make -C host         # host/zx_host: la emulación en un PC, para probar
```

`host/zx_host --root CARPETA_SD [--model 128K] [--frames N] [--every N]
[--keys "100:J:4,200:FIRE:5"] JUEGO` ejecuta un juego sin ventana y guarda imágenes PPM y
un WAV con el sonido.

</details>

<details>
<summary><b>Créditos y licencia</b></summary>

- [ESPectrum](https://github.com/EremusOne/ESPectrum): Víctor Iborra (Eremus), David
  Crespo y todas las personas a las que dan las gracias allí. Su Z80 viene de
  [z80cpp](https://github.com/jsanchezv/z80cpp), de José Luis Sánchez, y su AY de
  libayemu, de Alexander Sashnov.
- Plantilla de cores y firmware: [sylverb](https://github.com/sylverb).
- Port a la Game & Watch: julenvitoria.

GPL-3.0, como ESPectrum (`LICENSE`). El SDK de `sdk/` es MIT (`sdk/LICENSE`).

</details>

¿Has encontrado un fallo? Abre un issue en GitHub con el nombre del juego y fotos.
