# Technical details

[Español](technical.es.md) · [Back to the README](../README.md)

How the port is made and how to build it.

## How it is made

- `src/espectrum/` is ESPectrum's emulation (upstream commit `2a2c335`, v1.4.15): Z80,
  memory, ports, ULA drawing, AY, snapshots, tapes and the WD1793 of the Beta Disk. The few
  changes are marked `GW_PORT`.
- `src/compat/` stands in for ESP-IDF, FreeRTOS, FabGL and ESP32Lib, so the emulation
  builds without them.
- `src/gw/` is the console side: the frame loop, the picture in 8-bit palette mode (half
  the memory of RGB565), the sound, the buttons, the keyboard, the menu and the save
  states. The Z80 and the drawing run from ITCM, the processor's fastest memory.
- `host/zx_host` is the same emulation on a PC, without a window: it writes pictures and a
  WAV, and was used to test the 20,469 files of the compatibility check.

## Building

Needs `arm-none-eabi-gcc` (the template's toolchain) and Python 3.

```sh
make                 # espectrum.bin (toolchain on the PATH, or GCC_PATH=...)
make ITCM=0          # without the ITCM segment
make -C host         # host/zx_host: the emulation on a PC, for testing
```

`host/zx_host --root SDDIR [--model 128K] [--frames N] [--every N]
[--keys "100:J:4,200:FIRE:5"] GAME` runs a game with no window and writes PPM pictures
and a WAV of the sound.
