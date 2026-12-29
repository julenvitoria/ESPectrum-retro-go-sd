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

**Contents:** [How to use it](#how-to-use-it) · [Guides](#guides) ·
[Compatibility](#compatibility) · [Current version](#current-version-v030) ·
[ESPectrum 1.5](#espectrum-15) · [Found a bug?](#found-a-bug) · [Credits](#credits) ·
[Licence](#licence)

## How to use it

1. **The core and the ROMs:** unzip the
   [latest release](https://github.com/julenvitoria/ESPectrum-retro-go-sd/releases/latest)
   onto the root of the SD card. The Spectrum ROMs are already in it.
2. **The games:** put them in `/roms/zxspectrum/`. Subfolders are fine.
3. Open the new **ZX Spectrum** tab in the launcher.

| Button | In the game |
|---|---|
| D-pad and B | Joystick and fire |
| A | ENTER |
| TIME | SPACE |
| GAME | The core's menu: keyboard, tape, disk, model, joystick, POKE |
| PAUSE/SET | Retro-Go menu: save, load, options |

On a Zelda unit, **SELECT** also opens the core's menu and **START** the on-screen
keyboard. If the controls do nothing or a game does not start, see
[When a game does not start](docs/problems.md).

## Guides

| Page | What is in it |
|---|---|
| [Installation](docs/install.md) | Step by step, updating, the ROM files and the folders on the SD card |
| [Controls](docs/controls.md) | Every button, the on-screen keyboard, the joystick types |
| [Menu and options](docs/menus.md) | The core's menu, the options, what is kept for each game |
| [Tapes, disks and saved games](docs/tapes-and-disks.md) | How each file loads, 128K games, several tapes or disks, save states |
| [When a game does not start](docs/problems.md) | What to try, by what you see |
| [Technical details](docs/technical.md) | How the port is made and how to build it |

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
| Tapes `.tap` | ✅ | loaded instantly; see [Tapes and disks](docs/tapes-and-disks.md) |
| Tapes `.tzx` | ✅ | played as a real tape, sped up while they load |
| TR-DOS disks `.trd`, `.scl` | ✅ | start by themselves on the Pentagon |
| +3 disks `.dsk` | ✅ | start by themselves on the +3; read only (the disk is write protected) |

Tried on the console, among others: Manic Miner, Jet Set Willy, Dizzy, Myth: History in
the Making, SWIV, Navy Moves, RoboCop, Double Dragon III, NARC, Light Force, the text
adventure Buckaroo Banzai, the demo Mescaline (48K, 128K and Pentagon versions) and, on +3
disk, Feud. On a PC, 20,469 files of a large collection were opened one by one: 99.5% of them start.

## Current version: v0.3.0

| File | What |
|---|---|
| `/cores/espectrum.bin` | The core |
| `/bios/zxspectrum/*.rom` | The Spectrum ROMs: 48K, 128K, +2, +2A/+3, Pentagon and TR-DOS |

What changed in each version: [CHANGELOG.md](CHANGELOG.md).

## ESPectrum 1.5

This port is based on ESPectrum 1.4.15, the latest version on GitHub.
ESPectrum 1.5 is out, but its source code is not published yet. When it is, its new features
will be brought here where they fit the Game & Watch. It also reads +3 disks, so its drive
will be compared with this port's (Caprice32's controller), and the better one kept.

## Found a bug?

Please open an [issue](https://github.com/julenvitoria/ESPectrum-retro-go-sd/issues) on
GitHub with the name of the game and photos.

## Credits

- [ESPectrum](https://github.com/EremusOne/ESPectrum): Víctor Iborra (Eremus), David
  Crespo and everyone thanked there. Its Z80 comes from José Luis Sánchez's
  [z80cpp](https://github.com/jsanchezv/z80cpp), its AY from Alexander Sashnov's libayemu.
- Core template and firmware: [sylverb](https://github.com/sylverb).
- Game & Watch port: julenvitoria.

## Licence

GPL-3.0, as ESPectrum ([LICENSE](LICENSE)). The SDK under `sdk/` is MIT
([sdk/LICENSE](sdk/LICENSE)).
