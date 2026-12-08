# ESPectrum for Game & Watch (Retro-Go SD)

**English** | [Español](README.es.md)

A ZX Spectrum emulator for the Nintendo Game & Watch running
[Retro-Go SD](https://github.com/sylverb/game-and-watch-retro-go-sd). It is
[ESPectrum](https://github.com/EremusOne/ESPectrum), by Víctor Iborra
(Eremus) and David Crespo, brought from the ESP32 to the Game & Watch as a
Retro-Go core: the emulation is ESPectrum's, and this project adds the
console side (screen, sound, buttons, keyboard, menus and save states).

> Status: first version, not yet tried on the console.

## What it does

- ZX Spectrum **48K**, **128K**, **+2A** and **Pentagon 128**, with
  ESPectrum's accurate timing (contended memory, border effects, multicolour,
  floating bus) and the AY-3-8912 sound chip.
- **Snapshots** `.z80`, `.sna`, `.sp`: open at once, on the model they were
  made on.
- **Tapes** `.tap`: loaded instantly (ESPectrum's flash load types
  `LOAD ""` by itself); when the game loads the rest with a loader of its
  own, the tape starts playing by itself. `.tzx`: played as a real tape, sped up while it
  loads (see the options).
- **TR-DOS disks** `.trd`, `.scl`: opened on a Pentagon with the Beta Disk,
  which starts the disk by itself (TR-DOS, `RUN`, or `RUN "name"` with its
  first BASIC program when the disk has no `boot`).
- **Retro-Go save states**, with previews. They keep the tape's position
  and the disk in the drive.
- An **on-screen keyboard** with the Spectrum's 40 keys.
- Joystick: **Kempston**, **Sinclair**, **Cursor** or **QAOP + Space**.

## Installing

1. Unzip the release zip onto the root of the SD card: it puts
   `espectrum.bin` in `/cores/` and the Spectrum ROMs in `/bios/zxspectrum/`.
2. Put your games in `/roms/zxspectrum/`.

The launcher shows a new **ZX Spectrum** tab.

### ROMs

The core reads the ROMs from the card, with the names
[Fuse](https://fuse-emulator.sourceforge.net/) uses:

| Model | File(s) in `/bios/zxspectrum/` |
| ----- | ------------------------------ |
| 48K | `48.rom` |
| 128K | `128-0.rom` and `128-1.rom` (or `128.rom`, both in one 32 KB file) |
| +2A | `plus3-0.rom` … `plus3-3.rom` (or `plus3.rom`, 64 KB) |
| Pentagon 128 | `128p-0.rom` and `128p-1.rom` (or `pentagon.rom`) |
| TR-DOS (Pentagon) | `trdos.rom` |

The release zip already has all of them. Amstrad's (48K, 128K, +2A and the
Pentagon's, which are the 128K's) are distributed with Amstrad's permission
for use with emulators
([permission](http://www.worldofspectrum.org/permits/amstrad-roms.txt));
TR-DOS's is Technology Research's, included as ESPectrum includes it. See
`ROMS-COPYRIGHT.txt`.

### Folders on the SD card

| Folder | What |
| ------ | ---- |
| `/cores/espectrum.bin` | The core |
| `/bios/zxspectrum/` | The Spectrum ROMs |
| `/roms/zxspectrum/` | Your games (subfolders are fine) |
| `/data/zxspectrum/` | Save states, kept there by the firmware (`<game>-N.sav`) |
| `/data/zxspectrum/cfg/` | Each game's settings: joystick, B and TIME keys (`<game>.cfg`) |
| `/cache/espectrum/` | The tape's index while one is loaded; can be deleted |

## Controls

| Button | In the game | With the keyboard open |
| ------ | ----------- | ---------------------- |
| D-pad | Joystick (type in the options) | Move over the keys |
| A | Fire | Press the key (held while A is held) |
| B | ENTER (any key: see the options) | Close the keyboard |
| TIME | SPACE (any key: see the options) | — |
| GAME | Open the keyboard | Close the keyboard |
| PAUSE/SET | Retro-Go menu | Retro-Go menu |

On the keyboard, **CAP** (Caps Shift) and **SYM** (Symbol Shift) stay
pressed for the next key: choose CAP, then the key.

## Options (PAUSE/SET → Options)

- **Model (tapes)**: the Spectrum `.tap` and `.tzx` files are opened on
  (48K by default; a game that resets the 48K because it needs a 128K is
  opened again on a 128K by itself). Snapshots choose their own.
- **Screen**: *With border* (the whole picture, 1:1) or *Stretched* (the
  256x192 screen without the border, 1.25 times bigger).
- **D-pad + A**: Kempston, Sinclair (6 7 8 9, fire 0), Cursor (5 6 7 8,
  fire 0) or QAOP with Space to fire.
- **Tape (A: insert)**: the `.tap`/`.tzx` files in the game's folder. ← →
  choose one, A puts it in the deck: side B, or the next part of a game
  (a `.tap` is read when the game asks for it, a `.tzx` starts playing).
- **B button**, **TIME button**: the Spectrum key each one presses
  (← → go through the 40 keys).
- **Restart the game**: opens the game again from the start.
- **Fast tape loading**: a `.tzx` runs as fast as the console can while the
  tape plays (Yes by default).

The joystick type and the B and TIME keys are kept for each game (in
`/data/zxspectrum/cfg/<game>.cfg`); the joystick type chosen last is also
the one a new game starts with. The model, the screen and fast loading are the
same for every game.

## Building

Needs `arm-none-eabi-gcc` (the template's toolchain) and Python 3.

```sh
make                 # espectrum.bin
make ITCM=0          # without the ITCM segment
make -C host         # host/zx_host: the emulation on a PC, for testing
```

`host/zx_host --root SDDIR [--model 128K] [--frames N] [--every N]
[--keys "100:J:4,200:FIRE:5"] GAME` runs a game with no window and writes
PPM pictures and a WAV of the sound.

## Credits

- [ESPectrum](https://github.com/EremusOne/ESPectrum): Víctor Iborra
  (Eremus), David Crespo and everyone thanked there. Its Z80 comes from
  José Luis Sánchez's [z80cpp](https://github.com/jsanchezv/z80cpp), its AY
  from Alexander Sashnov's libayemu.
- Core template and firmware: [sylverb](https://github.com/sylverb).
- Game & Watch port: julenvitoria.

## Licence

GPL-3.0, as ESPectrum (`LICENSE`). The SDK under `sdk/` is MIT
(`sdk/LICENSE`).
