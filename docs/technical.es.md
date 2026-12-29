# Detalles técnicos

[English](technical.md) · [Volver al README](../README.es.md)

Cómo está hecho el port y cómo se compila.

## Cómo está hecho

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

## Compilar

Hace falta `arm-none-eabi-gcc` (el de la plantilla) y Python 3.

```sh
make                 # espectrum.bin (el compilador en el PATH, o GCC_PATH=...)
make ITCM=0          # sin el segmento en ITCM
make -C host         # host/zx_host: la emulación en un PC, para probar
```

`host/zx_host --root CARPETA_SD [--model 128K] [--frames N] [--every N]
[--keys "100:J:4,200:FIRE:5"] JUEGO` ejecuta un juego sin ventana y guarda imágenes PPM y
un WAV con el sonido.
