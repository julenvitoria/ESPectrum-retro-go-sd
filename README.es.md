# ESPectrum para Game & Watch (Retro-Go SD)

[English](README.md) | **Español**

Un emulador de ZX Spectrum para la Nintendo Game & Watch con
[Retro-Go SD](https://github.com/sylverb/game-and-watch-retro-go-sd). Es
[ESPectrum](https://github.com/EremusOne/ESPectrum), de Víctor Iborra
(Eremus) y David Crespo, llevado del ESP32 a la Game & Watch como core de
Retro-Go: la emulación es la de ESPectrum, y este proyecto añade la parte de
la consola (pantalla, sonido, botones, teclado, menús y save states).

> Estado: primera versión, todavía sin probar en la consola.

## Qué hace

- ZX Spectrum **48K**, **128K**, **+2A** y **Pentagon 128**, con los
  tiempos exactos de ESPectrum (memoria contendida, efectos de borde,
  multicolor, bus flotante) y el chip de sonido AY-3-8912.
- **Snapshots** `.z80`, `.sna`, `.sp`: se abren al momento, en el modelo con
  el que se hicieron.
- **Cintas** `.tap`: cargan al instante (la carga rápida de ESPectrum
  teclea `LOAD ""` sola); si el juego carga el resto con un cargador
  propio, la cinta se pone a sonar sola. `.tzx`: suenan como una cinta de verdad,
  aceleradas mientras cargan (ver las opciones).
- **Discos TR-DOS** `.trd`, `.scl`: se abren en un Pentagon con la Beta
  Disk, que arranca el disco solo (TR-DOS, `RUN`, o `RUN "nombre"` con su primer
  programa en BASIC si el disco no tiene `boot`).
- **Save states de Retro-Go**, con vista previa. Guardan por dónde va la
  cinta y el disco que hay en la unidad.
- Un **menú como el de ESPectrum** (GAME): reproductor de cinta con sus
  bloques, cintas y discos de la carpeta, modelo y reset, joystick y
  botones, POKEs.
- Un **teclado en pantalla** con las 40 teclas del Spectrum.
- Joystick: **Kempston**, **Sinclair**, **Cursor** o **QAOP + Espacio**.

## Instalación

1. Descomprime el zip de la release en la raíz de la SD: deja
   `espectrum.bin` en `/cores/` y las ROM del Spectrum en `/bios/zxspectrum/`.
2. Pon tus juegos en `/roms/zxspectrum/`.

El menú muestra una pestaña nueva, **ZX Spectrum**.

### ROM

El core lee las ROM de la tarjeta, con los nombres que usa
[Fuse](https://fuse-emulator.sourceforge.net/):

| Modelo | Fichero(s) en `/bios/zxspectrum/` |
| ------ | --------------------------------- |
| 48K | `48.rom` |
| 128K | `128-0.rom` y `128-1.rom` (o `128.rom`, las dos en un fichero de 32 KB) |
| +2A | `plus3-0.rom` … `plus3-3.rom` (o `plus3.rom`, 64 KB) |
| Pentagon 128 | `128p-0.rom` y `128p-1.rom` (o `pentagon.rom`) |
| TR-DOS (Pentagon) | `trdos.rom` |

El zip de la release ya las trae todas. Las de Amstrad (48K, 128K, +2A y
las del Pentagon, que son las del 128K) se distribuyen con su permiso para
usarlas con emuladores
([permiso](http://www.worldofspectrum.org/permits/amstrad-roms.txt)); la de
TR-DOS es de Technology Research y va incluida igual que en ESPectrum. Ver
`ROMS-COPYRIGHT.txt`.

### Carpetas de la SD

| Carpeta | Qué hay |
| ------- | ------- |
| `/cores/espectrum.bin` | El core |
| `/bios/zxspectrum/` | Las ROM del Spectrum |
| `/roms/zxspectrum/` | Tus juegos (pueden ir en subcarpetas) |
| `/data/zxspectrum/` | Los save states, que guarda ahí el firmware (`<juego>-N.sav`) |
| `/data/zxspectrum/cfg/` | Los ajustes de cada juego: joystick y teclas de A y TIME (`<juego>.cfg`) |
| `/data/zxspectrum/tmp/` | El índice de la cinta que esté cargada; se puede borrar |

## Controles

| Botón | En el juego | Con el teclado abierto |
| ----- | ----------- | ---------------------- |
| Cruceta | Joystick (el tipo, en el menú) | Moverse por las teclas |
| B | Disparo | Pulsar la tecla elegida (se mantiene mientras sujetas B) |
| A | ENTER (cualquier tecla: ver el menú) | BORRAR (mantenido, repite) |
| TIME | ESPACIO (cualquier tecla: ver el menú) | — |
| GAME | Abrir el menú del core (abajo) | Cerrar el teclado (START también) |
| PAUSE/SET | Menú de Retro-Go | Menú de Retro-Go |

En la Zelda, **SELECT** también abre el menú y **START** abre el teclado
directamente.

En el teclado, **CAP** (Caps Shift) y **SYM** (Symbol Shift) se quedan
pulsadas para la siguiente tecla: eliges CAP y luego la tecla.

## El menú del core (GAME)

Un menú al estilo del de ESPectrum; el juego espera mientras está abierto.
Arriba y abajo eligen, B entra o lo hace, A vuelve atrás (o lo cierra en el
primer nivel), ← → cambian un valor o pasan página en una lista, GAME lo
cierra. Mantener una dirección la repite, aquí y en el teclado.

- **Teclado**: el teclado en pantalla.
- **Cinta**: *Play / Stop* (y el bloque por el que va), *Rebobinar*, *Ir a
  un bloque* (los bloques de la cinta: programas, datos, pausas…), *Meter
  otra cinta* (los `.tap`/`.tzx` de la carpeta del juego, primero los de
  nombre más parecido: la cara B, la siguiente parte).
- **Disco (TR-DOS)**: mete otro `.trd`/`.scl` de la carpeta en la unidad
  A, para juegos de varios discos.
- **Máquina**: el *Modelo*, *Abrir el juego otra vez* (las cintas, en ese
  modelo) y *Reset a BASIC* en ese modelo.
- **Joystick y botones**: Kempston, Sinclair (6 7 8 9, disparo 0), Cursor
  (5 6 7 8, disparo 0) o QAOP con Espacio para disparar; la tecla que pulsan
  A y TIME (← → recorren las 40 teclas).
- **POKE**: una dirección y un valor (B sobre uno de ellos: ← → eligen la
  cifra, ↑ ↓ la cambian) y *Hacer el POKE*: vidas infinitas y similares.

## Opciones (PAUSE/SET → Opciones)

- **Modelo (cintas)**: el Spectrum con el que se abren los `.tap` y `.tzx`
  (48K por defecto; una cinta con "128" en el nombre, o cuyo juego reinicia
  el 48K porque necesita un 128K, se abre sola en un 128K). Los snapshots eligen el suyo.
- **Pantalla**: *Con borde* (la imagen entera, 1:1) o *Ampliada* (la
  pantalla de 256x192 sin el borde, 1,25 veces más grande).
- **Carga rápida de cintas**: un `.tzx` va todo lo rápido que puede la
  consola mientras suena la cinta (Sí por defecto).

El tipo de joystick y las teclas de A y TIME se guardan para cada juego (en
`/data/zxspectrum/cfg/<juego>.cfg`); el último joystick elegido es también el
que usa un juego nuevo. El modelo, la pantalla y la carga rápida son
los mismos para todos los juegos.

## Compilar

Hace falta `arm-none-eabi-gcc` (el de la plantilla) y Python 3.

```sh
make                 # espectrum.bin
make ITCM=0          # sin el segmento en ITCM
make -C host         # host/zx_host: la emulación en un PC, para probar
```

`host/zx_host --root CARPETA_SD [--model 128K] [--frames N] [--every N]
[--keys "100:J:4,200:FIRE:5"] JUEGO` ejecuta un juego sin ventana y guarda
imágenes PPM y un WAV con el sonido.

## Créditos

- [ESPectrum](https://github.com/EremusOne/ESPectrum): Víctor Iborra
  (Eremus), David Crespo y todas las personas a las que dan las gracias
  allí. Su Z80 viene de [z80cpp](https://github.com/jsanchezv/z80cpp), de
  José Luis Sánchez, y su AY de libayemu, de Alexander Sashnov.
- Plantilla de cores y firmware: [sylverb](https://github.com/sylverb).
- Port a la Game & Watch: julenvitoria.

## Licencia

GPL-3.0, como ESPectrum (`LICENSE`). El SDK de `sdk/` es MIT
(`sdk/LICENSE`).
