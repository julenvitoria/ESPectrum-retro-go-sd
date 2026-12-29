# Installation

[Español](install.es.md) · [Back to the README](../README.md)

Putting the core on the SD card, the Spectrum ROMs it needs and the folders it uses.

## Steps

1. Unzip the release zip onto the root of the SD card. It puts `espectrum.bin` in
   `/cores/` and the Spectrum ROMs in `/bios/zxspectrum/`. When updating, the new files
   replace the old ones: delete nothing by hand.
2. Put your games in `/roms/zxspectrum/`. Subfolders are fine. Retro-Go shows up to 1,000
   files per folder, so split a large collection into several folders.
3. The launcher shows a new **ZX Spectrum** tab.

## The Spectrum ROMs

The core reads them from the card, with the names
[Fuse](https://fuse-emulator.sourceforge.net/) uses. The release zip already has all of
them:

| Model | File(s) in `/bios/zxspectrum/` |
|---|---|
| 48K | `48.rom` |
| 128K | `128-0.rom` and `128-1.rom` (or `128.rom`, both in one 32 KB file) |
| +2 | `plus2-0.rom` and `plus2-1.rom` (or `plus2.rom`); without them, the 128K's |
| +2A and +3 | `plus3-0.rom` … `plus3-3.rom` (or `plus3.rom`, 64 KB) |
| Pentagon 128 | `128p-0.rom` and `128p-1.rom` (or `pentagon.rom`) |
| TR-DOS (Pentagon) | `trdos.rom` |

Amstrad's ROMs (48K, 128K, +2, +2A/+3 and the Pentagon's, which are the 128K's) are distributed
with Amstrad's [permission](../sd/bios/zxspectrum/AMSTRAD-PERMISSION.txt)
([archived original](https://web.archive.org/web/20200225104906/http://www.worldofspectrum.org:80/permits/amstrad-roms.txt))
for use with emulators; TR-DOS's is Technology Research's, included as ESPectrum includes it.
See [ROMS-COPYRIGHT.txt](../sd/bios/zxspectrum/ROMS-COPYRIGHT.txt).

## Folders on the SD card

| Folder | What |
|---|---|
| `/cores/espectrum.bin` | The core |
| `/bios/zxspectrum/` | The Spectrum ROMs |
| `/roms/zxspectrum/` | Your games |
| `/data/zxspectrum/` | Save states, kept there by the firmware (`<game>-N.sav`) |
| `/data/zxspectrum/cfg/` | Each game's settings: joystick, A and TIME keys (`<game>.cfg`) |
| `/data/zxspectrum/tmp/` | The tape's index while one is loaded; can be deleted |
