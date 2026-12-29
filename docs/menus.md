# Menu and options

[Español](menus.es.md) · [Back to the README](../README.md)

The core's own menu, on GAME, and the options in Retro-Go's menu.

## The core's menu (GAME)

A menu in the style of ESPectrum's; the game waits while it is open. Up and down choose,
B goes in or does it, A goes back (or closes it at the top), ← → change a value or turn a
page of a list, GAME closes it.

### Keyboard

The on-screen keyboard.

### Tape

*Play / Stop* (and the block it is at), *Rewind*, *Go to a block* (the tape's
blocks: programs, data, pauses…), *Put in another tape* (the `.tap`/`.tzx` files of the
game's folder, the ones whose name is most like the game's first: side B, the next part).

### Disk (+3) or Disk (TR-DOS)

Puts another disk of the folder in drive A (`.dsk` on
the +3, `.trd`/`.scl` on the Pentagon), for games on several disks or sides.

### Machine

The *Model* (48K, 128K, +2, +2A, +3, Pentagon), *Open the game again* (tapes on that model) and *Reset to
BASIC* on that model.

### Joystick and buttons

The joystick type and the keys A and TIME press (← → go
through the 40 keys).

### POKE

An address and a value (B on one of them: ← → choose a digit, ↑ ↓ change it),
then *Do the POKE*: infinite lives and the like.

### What is kept

The joystick type and the keys of A and TIME are kept for each game, in
`/data/zxspectrum/cfg/<game>.cfg`. The joystick type chosen last is also the one a new
game starts with.

## Options (PAUSE/SET → Options)

- **Model (tapes)**: the Spectrum `.tap` and `.tzx` files are opened on (48K by default).
  Snapshots and disks choose their own.
- **Screen**: *With border* (the whole picture, 1:1) or *Stretched* (the 256x192 screen
  without the border, 1.25 times bigger).
- **Fast tape loading**: a `.tzx` runs as fast as the console can while the tape plays
  (Yes by default).
- **Load icon**: a small cassette or floppy at the bottom right while a tape or a disk
  loads (Yes by default).

These four are the same for every game.
