# Changelog

All notable changes to this project are documented in this file. The format
follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); release
tags match a section heading (CI uses that section as the release notes).

## [Unreleased]

### Fixed

- `.z80` snapshots of versions 2 and 3 (most of them, and every 128K one)
  failed with "unknown version": ESPectrum read the header's length with
  two reads as the arguments of one call, whose order the ESP32's compiler
  and GCC for ARM do not agree on.

### Added

- ESPectrum's emulation (EremusOne/ESPectrum `2a2c335`) as a Retro-Go SD
  core: ZX Spectrum 48K, 128K, +2A and Pentagon 128.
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
