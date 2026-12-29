# Cintas, discos y partidas guardadas

[English](tapes-and-disks.md) · [Volver al README](../README.es.md)

Cómo carga cada tipo de fichero, los juegos en varias cintas o discos y los save states.

## Cintas `.tap`

Las cintas **`.tap`** cargan al instante: la carga rápida de ESPectrum teclea `LOAD ""`
sola y lee cada bloque directamente a la memoria. Si el juego carga el resto con un
cargador propio, la cinta se pone a sonar sola.

## Cintas `.tzx`

Las cintas **`.tzx`** suenan como una cinta de verdad, con sus cargadores turbo y sus
protecciones, aceleradas mientras cargan. Si un bloque de «parar la cinta» la detiene,
sigue sola cuando el juego espera la parte siguiente.

## Juegos de 128K

Una cinta con "128" en el nombre se abre en un 128K, y un juego que
reinicia el 48K porque necesita un 128K se vuelve a abrir solo en un 128K. Si no, elige
el modelo en el menú del core (*Máquina*) o en las opciones.

## Juegos en varias cintas

**Juegos multicarga** (un nivel nuevo desde la cinta): siguen leyendo la misma cinta,
déjala puesta. Para un juego en dos cintas o dos caras, *Cinta → Meter otra cinta*.

## Discos TR-DOS (`.trd`, `.scl`)

Los **discos TR-DOS** se abren en un Pentagon con la Beta Disk, que arranca el disco
solo (`RUN`, o `RUN "nombre"` con su primer programa en BASIC si el disco no tiene
`boot`).

## Discos de +3 (`.dsk`)

Los **discos de +3** (`.dsk`, normales o extendidos) se abren en un +3, y el core elige
*Loader* en su menú, que arranca el disco (su sector de arranque o su programa `DISK`). Un
disco que Loader no puede arrancar (utilidades, datos) se abre en +3 BASIC con `CAT`, la
lista de sus ficheros: carga uno con `LOAD "nombre"` desde el teclado. El disco está protegido contra escritura: un
juego que guarda en disco lo avisa, y para guardar la partida están los save states.

## Partidas guardadas

**Save states de Retro-Go**: PAUSE/SET → Guardar / Cargar, con los huecos del firmware y
sus vistas previas, como en los demás cores. Son snapshots propios de ESPectrum (`.esp`)
y guardan también la cinta (cuál, por dónde va, si está sonando) y el disco que hay en
la unidad, así que un juego que carga de cinta o de disco sigue después de cargar la
partida.
