# Menú y opciones

[English](menus.md) · [Volver al README](../README.es.md)

El menú propio del core, en GAME, y las opciones del menú de Retro-Go.

## El menú del core (GAME)

Un menú al estilo del de ESPectrum; el juego espera mientras está abierto. Arriba y abajo
eligen, B entra o lo hace, A vuelve atrás (o lo cierra en el primer nivel), ← → cambian un
valor o pasan página en una lista, GAME lo cierra.

### Teclado

El teclado en pantalla.

### Cinta

*Play / Stop* (y el bloque por el que va), *Rebobinar*, *Ir a un bloque* (los
bloques de la cinta: programas, datos, pausas…), *Meter otra cinta* (los `.tap`/`.tzx` de
la carpeta del juego, primero los de nombre más parecido: la cara B, la siguiente parte).

### Disco (+3) o Disco (TR-DOS)

Mete otro disco de la carpeta en la unidad A (`.dsk`
en el +3, `.trd`/`.scl` en el Pentagon), para juegos de varios discos o caras.

### Máquina

El *Modelo* (48K, 128K, +2, +2A, +3, Pentagon), *Abrir el juego otra vez* (las cintas, en ese modelo) y *Reset
a BASIC* en ese modelo.

### Joystick y botones

El tipo de joystick y la tecla que pulsan A y TIME (← → recorren
las 40 teclas).

### POKE

Una dirección y un valor (B sobre uno de ellos: ← → eligen la cifra, ↑ ↓ la
cambian) y *Hacer el POKE*: vidas infinitas y similares.

### Lo que se guarda

El tipo de joystick y las teclas de A y TIME se guardan para cada juego, en
`/data/zxspectrum/cfg/<juego>.cfg`. El último joystick elegido es también el que usa un
juego nuevo.

## Opciones (PAUSE/SET → Opciones)

- **Modelo (cintas)**: el Spectrum con el que se abren los `.tap` y `.tzx` (48K por
  defecto). Los snapshots y los discos eligen el suyo.
- **Pantalla**: *Con borde* (la imagen entera, 1:1) o *Ampliada* (la pantalla de 256x192
  sin el borde, 1,25 veces más grande).
- **Carga rápida de cintas**: un `.tzx` va todo lo rápido que puede la consola mientras
  suena la cinta (Sí por defecto).
- **Icono de carga**: una casete o un disquete pequeño abajo a la derecha mientras carga
  una cinta o un disco (Sí por defecto).

Estas cuatro son las mismas para todos los juegos.
