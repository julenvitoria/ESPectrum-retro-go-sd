# ESPectrum for Game & Watch (Retro-Go SD)

**English** | [Español](README.es.md)

A ZX Spectrum emulator for the Nintendo Game & Watch running sylverb's
[Retro-Go SD](https://github.com/sylverb/game-and-watch-retro-go-sd) firmware, version
2.0.0-rc1 or later (or its `external_cores` branch). Version 1.4.1 and earlier cannot load
cores from `/cores/`.

It is [ESPectrum](https://github.com/EremusOne/ESPectrum), by Víctor Iborra (Eremus) and
David Crespo, brought from the ESP32 to the Game & Watch as a Retro-Go core: the emulation
is ESPectrum's, with its accurate timing (contended memory, border effects, multicolour,
floating bus) and the AY-3-8912 sound chip, and this project adds the console side: screen,
sound, buttons, an on-screen keyboard, menus and save states.

No games are included, nor will they be: bring your own.

## Current version: v0.3.0

| File | What |
|---|---|
| `/cores/espectrum.bin` | The core |
| `/bios/zxspectrum/*.rom` | The Spectrum ROMs: 48K, 128K, +2, +2A/+3, Pentagon and TR-DOS |

What changed in each version: [CHANGELOG.md](CHANGELOG.md).

**ESPectrum 1.5.** This port is based on ESPectrum 1.4.15, the latest version on GitHub.
ESPectrum 1.5 is out, but its source code is not published yet. When it is, its new features
will be brought here where they fit the Game & Watch. It also reads +3 disks, so its drive
will be compared with this port's (Caprice32's controller), and the better one kept.

## Compatibility

✅ tested on the console · 🟡 should work, not tested on the console yet · ❌ not supported

| Machine or file | Status | Notes |
|---|:-:|---|
| ZX Spectrum 48K | ✅ | |
| ZX Spectrum 128K | ✅ | with the AY sound chip |
| ZX Spectrum +2 | ✅ | the grey one: a 128K with its own ROM and start screen |
| ZX Spectrum +2A | ✅ | |
| ZX Spectrum +3 | ✅ | the +2A with its disk drive |
| Pentagon 128 | ✅ | with the Beta Disk for TR-DOS |
| Snapshots `.z80` | ✅ | open at once, on the model they were made on |
| Snapshots `.sna` | ✅ | 128K ones open on the Pentagon, as in ESPectrum (the format does not say the model) |
| Snapshots `.sp` | 🟡 | the core opens them, but the game list does not show them: the firmware has room for 29 characters of extensions, and `.dsk` took the place |
| Snapshots `.szx` | ❌ | |
| Tapes `.tap` | ✅ | loaded instantly; see *Tapes and disks* |
| Tapes `.tzx` | ✅ | played as a real tape, sped up while they load |
| TR-DOS disks `.trd`, `.scl` | ✅ | start by themselves on the Pentagon |
| +3 disks `.dsk` | ✅ | start by themselves on the +3; read only (the disk is write protected) |

Tried on the console, among others: Manic Miner, Jet Set Willy, Dizzy, Myth: History in
the Making, SWIV, Navy Moves, RoboCop, Double Dragon III, NARC, Light Force, the text
adventure Buckaroo Banzai, the demo Mescaline (48K, 128K and Pentagon versions) and, on +3
disk, Feud. On a
PC, 20,469 files of a large collection were opened one by one: 99.5% of them start.

Open a section:

<details>
<summary><b>Installation</b></summary>

1. Unzip the release zip onto the root of the SD card. It puts `espectrum.bin` in
   `/cores/` and the Spectrum ROMs in `/bios/zxspectrum/`. When updating, the new files
   replace the old ones: delete nothing by hand.
2. Put your games in `/roms/zxspectrum/`. Subfolders are fine. Retro-Go shows up to 1,000
   files per folder, so split a large collection into several folders.
3. The launcher shows a new **ZX Spectrum** tab.

**ROMs.** The core reads them from the card, with the names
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
with Amstrad's [permission](http://www.worldofspectrum.org/permits/amstrad-roms.txt) for
use with emulators; TR-DOS's is Technology Research's, included as ESPectrum includes it.
See `ROMS-COPYRIGHT.txt`.

**Folders on the SD card**

| Folder | What |
|---|---|
| `/cores/espectrum.bin` | The core |
| `/bios/zxspectrum/` | The Spectrum ROMs |
| `/roms/zxspectrum/` | Your games |
| `/data/zxspectrum/` | Save states, kept there by the firmware (`<game>-N.sav`) |
| `/data/zxspectrum/cfg/` | Each game's settings: joystick, A and TIME keys (`<game>.cfg`) |
| `/data/zxspectrum/tmp/` | The tape's index while one is loaded; can be deleted |

</details>

<details>
<summary><b>Controls</b></summary>

| Button | In the game | With the keyboard open |
|---|---|---|
| D-pad | Joystick (its type, in the menu) | Move over the keys |
| B | Fire | Press the key chosen (held while B is held) |
| A | ENTER (any key: see the menu) | DELETE (held: it repeats) |
| TIME | SPACE (any key: see the menu) | — |
| GAME | Open the core's menu | Close the keyboard (START too) |
| PAUSE/SET | Retro-Go menu | Retro-Go menu |

On a Zelda unit, **SELECT** also opens the core's menu and **START** opens the keyboard at
once.

**On-screen keyboard**: the Spectrum's 40 keys. **CAP** (Caps Shift) and **SYM** (Symbol
Shift) stay pressed for the next key: choose CAP, then the key. Holding a direction of the
D-pad keeps moving, like a computer's keys.

**Joysticks**: Kempston, Sinclair (6 7 8 9, fire 0), Cursor (5 6 7 8, fire 0) or QAOP with
Space to fire. A game's instructions or its first menu usually say which one it reads:
choose the same one in the core's menu.

</details>

<details>
<summary><b>The core's menu (GAME)</b></summary>

A menu in the style of ESPectrum's; the game waits while it is open. Up and down choose,
B goes in or does it, A goes back (or closes it at the top), ← → change a value or turn a
page of a list, GAME closes it.

- **Keyboard**: the on-screen keyboard.
- **Tape**: *Play / Stop* (and the block it is at), *Rewind*, *Go to a block* (the tape's
  blocks: programs, data, pauses…), *Put in another tape* (the `.tap`/`.tzx` files of the
  game's folder, the ones whose name is most like the game's first: side B, the next part).
- **Disk (+3)** or **Disk (TR-DOS)**: puts another disk of the folder in drive A (`.dsk` on
  the +3, `.trd`/`.scl` on the Pentagon), for games on several disks or sides.
- **Machine**: the *Model* (48K, 128K, +2, +2A, +3, Pentagon), *Open the game again* (tapes on that model) and *Reset to
  BASIC* on that model.
- **Joystick and buttons**: the joystick type and the keys A and TIME press (← → go
  through the 40 keys).
- **POKE**: an address and a value (B on one of them: ← → choose a digit, ↑ ↓ change it),
  then *Do the POKE*: infinite lives and the like.

The joystick type and the keys of A and TIME are kept for each game, in
`/data/zxspectrum/cfg/<game>.cfg`. The joystick type chosen last is also the one a new
game starts with.

</details>

<details>
<summary><b>Options (PAUSE/SET → Options)</b></summary>

- **Model (tapes)**: the Spectrum `.tap` and `.tzx` files are opened on (48K by default).
  Snapshots and disks choose their own.
- **Screen**: *With border* (the whole picture, 1:1) or *Stretched* (the 256x192 screen
  without the border, 1.25 times bigger).
- **Fast tape loading**: a `.tzx` runs as fast as the console can while the tape plays
  (Yes by default).
- **Load icon**: a small cassette or floppy at the bottom right while a tape or a disk
  loads (Yes by default).

These four are the same for every game.

</details>

<details>
<summary><b>Tapes and disks</b></summary>

- **`.tap`** tapes load instantly: ESPectrum's flash load types `LOAD ""` by itself and
  reads each block straight into memory. When the game loads the rest with a loader of its
  own, the tape starts playing by itself.
- **`.tzx`** tapes play as a real tape would, with their turbo loaders and protections,
  sped up while they load. A tape stopped by a "stop the tape" block goes on by itself when
  the game waits for the next part.
- **128K games**: a tape with "128" in its name opens on a 128K, and a game that resets the
  48K because it needs a 128K opens again on a 128K by itself. Otherwise choose the model
  in the core's menu (*Machine*) or in the options.
- **Multiload games** (a new level from the tape) keep reading the same tape: leave it in.
  For a game on two tapes or two sides, *Tape → Put in another tape*.
- **TR-DOS disks** open on a Pentagon with the Beta Disk, which starts the disk by itself
  (`RUN`, or `RUN "name"` with its first BASIC program when the disk has no `boot`).
- **+3 disks** (`.dsk`, standard or extended) open on a +3, and the core chooses *Loader* on
  its menu, which starts the disk (its boot sector or its `DISK` program). A disk Loader
  cannot start (utilities, data) opens in +3 BASIC with `CAT`, the list of its files: load
  one with `LOAD "name"` from the keyboard. The disk is write protected: a game that saves to disk
  says so, and save states are the way to keep a game.

</details>

<details>
<summary><b>Saved games</b></summary>

- **Retro-Go save states**: PAUSE/SET → Save / Load, with the firmware's slots and their
  previews, as in the other cores. They are ESPectrum's own snapshots (`.esp`), and they
  also keep the tape (which one, where it is, playing or not) and the disk in the drive,
  so a game that loads from tape or disk goes on after a load.
</details>

<details>
<summary><b>When a game does not start</b></summary>

- **It stays on its title screen**: many games wait for a key, often SPACE. Press TIME
  (SPACE unless changed) or A (ENTER), or open the keyboard.
- **It resets to the Sinclair screen or hangs while loading**: it may need a 128K. Choose
  *Machine → Model → 128K* in the core's menu, then *Open the game again*.
- **The tape stops and nothing happens**: open *Tape* in the core's menu and choose
  *Play*. If the game wants a block that is not the next one, *Go to a block*.
- **The controls do nothing**: choose another joystick type in *Joystick and buttons*; the
  game may read Sinclair or the keyboard, not Kempston. Some games ask for the controls on
  their first screen.
- **Text adventures** are played with the on-screen keyboard: write the order and press A
  (ENTER).

</details>

<details>
<summary><b>How it is made</b></summary>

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

</details>

<details>
<summary><b>Building</b></summary>

Needs `arm-none-eabi-gcc` (the template's toolchain) and Python 3.

```sh
make                 # espectrum.bin (toolchain on the PATH, or GCC_PATH=...)
make ITCM=0          # without the ITCM segment
make -C host         # host/zx_host: the emulation on a PC, for testing
```

`host/zx_host --root SDDIR [--model 128K] [--frames N] [--every N]
[--keys "100:J:4,200:FIRE:5"] GAME` runs a game with no window and writes PPM pictures
and a WAV of the sound.

</details>

<details>
<summary><b>Credits and licence</b></summary>

- [ESPectrum](https://github.com/EremusOne/ESPectrum): Víctor Iborra (Eremus), David
  Crespo and everyone thanked there. Its Z80 comes from José Luis Sánchez's
  [z80cpp](https://github.com/jsanchezv/z80cpp), its AY from Alexander Sashnov's libayemu.
- Core template and firmware: [sylverb](https://github.com/sylverb).
- Game & Watch port: julenvitoria.

GPL-3.0, as ESPectrum (`LICENSE`). The SDK under `sdk/` is MIT (`sdk/LICENSE`).

</details>

Found a bug? Please open an issue on GitHub with the name of the game and photos.
