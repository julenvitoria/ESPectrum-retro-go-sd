# Instalación

[English](install.md) · [Volver al README](../README.es.md)

Cómo poner el core en la SD, las ROM del Spectrum que necesita y las carpetas que usa.

## Pasos

1. Descomprime el zip de la release en la raíz de la SD. Deja `espectrum.bin` en `/cores/`
   y las ROM del Spectrum en `/bios/zxspectrum/`. Al actualizar, los ficheros nuevos
   sustituyen a los antiguos: no borres nada a mano.
2. Pon tus juegos en `/roms/zxspectrum/`. Pueden ir en subcarpetas. Retro-Go muestra como
   mucho 1.000 ficheros por carpeta, así que reparte una colección grande en varias.
3. El menú muestra una pestaña nueva, **ZX Spectrum**.

## Las ROM del Spectrum

El core las lee de la tarjeta, con los nombres que usa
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
su [permiso](../sd/bios/zxspectrum/AMSTRAD-PERMISSION.txt), en inglés
([original archivado](https://web.archive.org/web/20200225104906/http://www.worldofspectrum.org:80/permits/amstrad-roms.txt)),
para usarlas con emuladores; la de TR-DOS es de Technology Research y va incluida igual que en ESPectrum.
Ver [ROMS-COPYRIGHT.txt](../sd/bios/zxspectrum/ROMS-COPYRIGHT.txt).

## Carpetas de la SD

| Carpeta | Qué hay |
|---|---|
| `/cores/espectrum.bin` | El core |
| `/bios/zxspectrum/` | Las ROM del Spectrum |
| `/roms/zxspectrum/` | Tus juegos |
| `/data/zxspectrum/` | Los save states, que guarda ahí el firmware (`<juego>-N.sav`) |
| `/data/zxspectrum/cfg/` | Los ajustes de cada juego: joystick y teclas de A y TIME (`<juego>.cfg`) |
| `/data/zxspectrum/tmp/` | El índice de la cinta que esté cargada; se puede borrar |
