# Tapes, disks and saved games

[Español](tapes-and-disks.es.md) · [Back to the README](../README.md)

How each kind of file loads, games on several tapes or disks, and save states.

## Tapes: `.tap`

**`.tap`** tapes load instantly: ESPectrum's flash load types `LOAD ""` by itself and
reads each block straight into memory. When the game loads the rest with a loader of its
own, the tape starts playing by itself.

## Tapes: `.tzx`

**`.tzx`** tapes play as a real tape would, with their turbo loaders and protections,
sped up while they load. A tape stopped by a "stop the tape" block goes on by itself when
the game waits for the next part.

## 128K games

A tape with "128" in its name opens on a 128K, and a game that resets the
48K because it needs a 128K opens again on a 128K by itself. Otherwise choose the model
in the core's menu (*Machine*) or in the options.

## Games on several tapes

**Multiload games** (a new level from the tape) keep reading the same tape: leave it in.
For a game on two tapes or two sides, *Tape → Put in another tape*.

## TR-DOS disks (`.trd`, `.scl`)

**TR-DOS disks** open on a Pentagon with the Beta Disk, which starts the disk by itself
(`RUN`, or `RUN "name"` with its first BASIC program when the disk has no `boot`).

## +3 disks (`.dsk`)

**+3 disks** (`.dsk`, standard or extended) open on a +3, and the core chooses *Loader* on
its menu, which starts the disk (its boot sector or its `DISK` program). A disk Loader
cannot start (utilities, data) opens in +3 BASIC with `CAT`, the list of its files: load
one with `LOAD "name"` from the keyboard. The disk is write protected: a game that saves to disk
says so, and save states are the way to keep a game.

## Saved games

**Retro-Go save states**: PAUSE/SET → Save / Load, with the firmware's slots and their
previews, as in the other cores. They are ESPectrum's own snapshots (`.esp`), and they
also keep the tape (which one, where it is, playing or not) and the disk in the drive,
so a game that loads from tape or disk goes on after a load.
