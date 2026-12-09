# Changelog

All notable changes to this project are documented in this file. The format
follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); release
tags match a section heading (CI uses that section as the release notes).

## [Unreleased]

### Added

- The core's own menu, in the style of ESPectrum's (GAME; SELECT on a
  Zelda unit): keyboard, tape (play/stop, rewind, go to a block, another
  tape of the folder, most alike first), disk, machine (model, open the
  game again, reset to BASIC), joystick and buttons, POKE. The game waits
  while it is open. The keyboard is in it (START on a Zelda unit opens it
  at once); joystick, buttons, tape and restart left Retro-Go's options.
- Holding a direction of the D-pad repeats it in the menu and on the
  on-screen keyboard, like a computer's keys.
- In the menu B goes in and A goes back; on the keyboard B presses the key
  and A is DELETE (both held like a real key).

### Changed

- In the game B is the joystick's fire and A the key chosen (ENTER unless
  changed), as on an arcade: the first button is the fire. The menu item is
  now "A button"; a `.cfg` saved by v0.0.2 keeps its key.
- The per-game settings go to `/data/zxspectrum/cfg/` and the tape's index to
  `/cache/espectrum/`, the firmware's folders for them, instead of a
  `/retro-go/` folder the firmware does not use (settings left in
  `/retro-go/espectrum/` by v0.0.2 are still read).

### Added

- ESPectrum's emulation (EremusOne/ESPectrum `2a2c335`) as a Retro-Go SD
  core: ZX Spectrum 48K, 128K, +2A and Pentagon 128.
- The release zip carries every ROM the core uses in `bios/zxspectrum/`:
  48K, 128K, +2A/+3 and Pentagon (Amstrad's permission) and TR-DOS 5.03
  (as ESPectrum includes it); see `ROMS-COPYRIGHT.txt`.
- Snapshots `.z80`, `.sna`, `.sp`; tapes `.tap` (instant) and `.tzx` (real
  time, sped up while loading). A `.tap` whose game has a loader of its
  own starts playing when that loader waits for it (ESPectrum leaves that
  to the player's play key).
- A tape with "128" in its name opens on a 128K; one opened on a 48K whose
  game resets it (it needs a 128K) opens again on a 128K by itself.
- `.tzx` tapes stopped by a "stop the tape" block go on by themselves when
  a loader waits for the next part; a block with no pause before that stop
  keeps its last edge (ESPectrum dropped it, and the ROM gave "Tape
  loading error").
- Retro-Go save states (ESPectrum's own snapshot format).
- `.z80` snapshots marked SamRam open as 48K, and TR-DOS disks whose
  catalogue has no disk type open by their size (ESPectrum refuses both).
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
