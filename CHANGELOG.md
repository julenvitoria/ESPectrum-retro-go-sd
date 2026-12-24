# Changelog

All notable changes to this project are documented in this file. The format
follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); release
tags match a section heading (CI uses that section as the release notes).

## [Unreleased]

## [v0.3.0] - 2026-12-24

### Added

- Load icon: a small cassette (tapes) or floppy (+3 and TR-DOS disks) at the bottom right
  while the game loads. PAUSE/SET → Options → *Load icon* turns it off.

## [v0.2.1] - 2026-12-14

### Changed

- New logos in the launcher: the Sinclair ZX Spectrum logo with its four stripes on the
  left, and the keyboard of the original 48K, at an angle, on the right.

## [v0.2.0] - 2026-12-14

### Added

- +2 model: the grey +2, a 128K with its own ROMs (`plus2-0.rom`, `plus2-1.rom`, now in
  the zip, as ESPectrum includes them) and start screen. `.z80` snapshots made on a +2
  open on it.
- +3 model with its disk drive: `.dsk` images (standard and extended) open on the +3 and
  start by themselves (the core chooses *Loader*; a disk without a boot sector or a
  `DISK` program opens in +3 BASIC with `CAT`); *Disk (+3)* in the core's menu puts
  another one in. The controller is Caprice32's uPD765A, reading a track at a time from
  the card. The disk is write protected. Save states keep the disk and the controller,
  even in the middle of a load.

### Changed

- The game list no longer shows `.sp` snapshots, to make room for `.dsk`: the
  launcher keeps 29 characters of extensions (`pack_core.py` allows 31).

### Fixed

- Save states on the +2A/+3 made while ROM 2 (+3DOS) was paged came back with ROM 3, and
  the machine crashed (ESPectrum's snapshot kept the ROM number in a single bit).

## [v0.1.0] - 2026-12-09

### Added

- The core's own menu, in the style of ESPectrum's (GAME; SELECT on a
  Zelda unit): keyboard, tape (play/stop, rewind, go to a block, another
  tape of the folder, most alike first), disk, machine (model, open the
  game again, reset to BASIC), joystick and buttons, POKE. The game waits
  while it is open and the screen does not flicker. START on a Zelda unit
  opens the keyboard at once.
- Holding a direction of the D-pad repeats it in the menu and on the
  on-screen keyboard, like a computer's keys.
- A tape with "128" in its name opens on a 128K; one opened on a 48K whose
  game resets it (it needs a 128K) opens again on a 128K by itself.
- `.tzx` tapes stopped by a "stop the tape" block go on by themselves when
  a loader waits for the next part; a block with no pause before that stop
  keeps its last edge (ESPectrum dropped it, and the ROM gave "Tape
  loading error").
- `.z80` snapshots marked SamRam open as 48K, and TR-DOS disks whose
  catalogue has no disk type open by their size (ESPectrum refuses both).
- The release zip also carries the Pentagon and TR-DOS 5.03 ROMs (as
  ESPectrum includes them), so every ROM the core uses is in it.

### Changed

- Buttons. In the game B is the joystick's fire and A the key chosen (ENTER
  unless changed), as on an arcade; the menu item is now "A button" and a
  `.cfg` saved by v0.0.2 keeps its key. In the menu B goes in and A goes
  back; on the keyboard B presses the key and A is DELETE (both held like a
  real key).
- Joystick, buttons, tape and restart moved from Retro-Go's options to the
  core's menu; Retro-Go's options keep the model for tapes, the screen and
  fast tape loading.
- The per-game settings go to `/data/zxspectrum/cfg/` and the tape's index to
  `/data/zxspectrum/tmp/`, next to the save states, instead of a
  `/retro-go/` folder the firmware does not use (settings left in
  `/retro-go/espectrum/` by v0.0.2 are still read).

## [v0.0.2] - 2026-12-07

### Added

- ESPectrum's emulation (EremusOne/ESPectrum `2a2c335`) as a Retro-Go SD
  core: ZX Spectrum 48K, 128K, +2A and Pentagon 128.
- The release zip carries the 48K, 128K and +2A/+3 ROMs in
  `bios/zxspectrum/` (Amstrad's permission, `ROMS-COPYRIGHT.txt`); the
  Pentagon and TR-DOS ROMs are not included.
- Snapshots `.z80`, `.sna`, `.sp`; tapes `.tap` (instant) and `.tzx` (real
  time, sped up while loading). A `.tap` whose game has a loader of its
  own starts playing when that loader waits for it (ESPectrum leaves that
  to the player's play key).
- Retro-Go save states (ESPectrum's own snapshot format).
- TR-DOS disks `.trd` and `.scl` on the Pentagon: reset into TR-DOS and
  RUN typed by the core once the editor is up (`RUN "name"` with the
  first BASIC program when the disk has no `boot`); the disk goes back in after a save state.
- On-screen keyboard (GAME); joystick as Kempston, Sinclair, Cursor or
  QAOP + Space; B = ENTER, TIME = SPACE.
- Options: model for tapes, joystick type, the keys of B and TIME (per
  game), fast tape loading.
- Restart option (opens the game again).
- Screen option: with the border, or stretched without it (x1.25).
- Option to put another tape in (side B, next part), from the game's folder.
- Save states keep the tape (name, position, player state), in the ESP
  snapshot's reserved header.
- ROMs read from `/bios/zxspectrum/` (Fuse names).
- The Z80 and the ULA drawing run from ITCM.
- `host/zx_host`: the emulation on a PC, for testing.
