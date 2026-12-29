# ESPectrum para Game & Watch (Retro-Go SD)

[English](README.md) | **Español**

Un emulador de ZX Spectrum para la Nintendo Game & Watch con el firmware
[Retro-Go SD](https://github.com/sylverb/game-and-watch-retro-go-sd) de sylverb, versión
2.0.0-rc1 o posterior (o su rama `external_cores`). La versión 1.4.1 y anteriores no pueden
cargar cores desde `/cores/`.

Es [ESPectrum](https://github.com/EremusOne/ESPectrum), de Víctor Iborra (Eremus) y David
Crespo, llevado del ESP32 a la Game & Watch como core de Retro-Go: la emulación es la de
ESPectrum, con sus tiempos exactos (memoria contendida, efectos de borde, multicolor, bus
flotante) y el chip de sonido AY-3-8912, y este proyecto añade la parte de la consola:
pantalla, sonido, botones, un teclado en pantalla, menús y save states.

No incluye juegos, ni los incluirá: pon los tuyos.

**Contenido:** [Cómo se usa](#cómo-se-usa) · [Guías](#guías) ·
[Compatibilidad](#compatibilidad) · [Versión actual](#versión-actual-v030) ·
[ESPectrum 1.5](#espectrum-15) · [¿Has encontrado un fallo?](#has-encontrado-un-fallo) ·
[Créditos](#créditos) · [Licencia](#licencia)

## Cómo se usa

1. **El core y las ROM:** descomprime la
   [última release](https://github.com/julenvitoria/ESPectrum-retro-go-sd/releases/latest)
   en la raíz de la SD. Las ROM del Spectrum ya vienen dentro.
2. **Los juegos:** ponlos en `/roms/zxspectrum/`. Pueden ir en subcarpetas.
3. Abre la pestaña nueva **ZX Spectrum** del menú de Retro-Go.

| Botón | En el juego |
|---|---|
| Cruceta y B | Joystick y disparo |
| A | ENTER |
| TIME | ESPACIO |
| GAME | El menú del core: teclado, cinta, disco, modelo, joystick, POKE |
| PAUSE/SET | Menú de Retro-Go: guardar, cargar, opciones |

En la Zelda, **SELECT** también abre el menú del core y **START** el teclado en pantalla.
Si los controles no hacen nada o un juego no arranca, mira
[Si un juego no arranca](docs/problems.es.md).

## Guías

| Página | Qué hay |
|---|---|
| [Instalación](docs/install.es.md) | Paso a paso, cómo actualizar, los ficheros de las ROM y las carpetas de la SD |
| [Controles](docs/controls.es.md) | Todos los botones, el teclado en pantalla, los tipos de joystick |
| [Menú y opciones](docs/menus.es.md) | El menú del core, las opciones, lo que se guarda para cada juego |
| [Cintas, discos y partidas guardadas](docs/tapes-and-disks.es.md) | Cómo carga cada fichero, juegos de 128K, varias cintas o discos, save states |
| [Si un juego no arranca](docs/problems.es.md) | Qué probar, según lo que veas |
| [Detalles técnicos](docs/technical.es.md) | Cómo está hecho el port y cómo se compila |

## Compatibilidad

✅ probado en la consola · 🟡 debería funcionar, aún sin probar en la consola · ❌ no soportado

| Máquina o fichero | Estado | Notas |
|---|:-:|---|
| ZX Spectrum 48K | ✅ | |
| ZX Spectrum 128K | ✅ | con el chip de sonido AY |
| ZX Spectrum +2 | ✅ | el gris: un 128K con su propia ROM y pantalla de inicio |
| ZX Spectrum +2A | ✅ | |
| ZX Spectrum +3 | ✅ | el +2A con su disquetera |
| Pentagon 128 | ✅ | con la Beta Disk para TR-DOS |
| Snapshots `.z80` | ✅ | se abren al momento, en el modelo con el que se hicieron |
| Snapshots `.sna` | ✅ | los de 128K se abren en el Pentagon, como en ESPectrum (el formato no dice el modelo) |
| Snapshots `.sp` | 🟡 | el core los abre, pero la lista de juegos no los muestra: el firmware tiene sitio para 29 caracteres de extensiones, y `.dsk` ocupó su lugar |
| Snapshots `.szx` | ❌ | |
| Cintas `.tap` | ✅ | cargan al instante; ver [Cintas y discos](docs/tapes-and-disks.es.md) |
| Cintas `.tzx` | ✅ | suenan como una cinta de verdad, aceleradas mientras cargan |
| Discos TR-DOS `.trd`, `.scl` | ✅ | arrancan solos en el Pentagon |
| Discos de +3 `.dsk` | ✅ | arrancan solos en el +3; solo lectura (el disco está protegido contra escritura) |

Probados en la consola, entre otros: Manic Miner, Jet Set Willy, Dizzy, Myth: History in
the Making, SWIV, Navy Moves, RoboCop, Double Dragon III, NARC, Light Force, la aventura de
texto Buckaroo Banzai, la demo Mescaline (versiones de 48K, 128K y Pentagon) y, en disco de
+3, Feud. En un PC se abrieron uno a uno 20.469 ficheros de una colección grande: arranca el 99,5 %.

## Versión actual: v0.3.0

| Fichero | Qué es |
|---|---|
| `/cores/espectrum.bin` | El core |
| `/bios/zxspectrum/*.rom` | Las ROM del Spectrum: 48K, 128K, +2, +2A/+3, Pentagon y TR-DOS |

Qué cambia en cada versión: [CHANGELOG.md](CHANGELOG.md).

## ESPectrum 1.5

Este port parte de ESPectrum 1.4.15, la última versión que hay en GitHub.
ESPectrum 1.5 ya ha salido, pero su código todavía no está publicado. Cuando lo esté, se
traerán aquí sus novedades que encajen en la Game & Watch. También lee discos de +3, así que
se comparará su disquetera con la de este port (el controlador de Caprice32) y se quedará la
que funcione mejor.

## ¿Has encontrado un fallo?

Abre un [issue](https://github.com/julenvitoria/ESPectrum-retro-go-sd/issues) en GitHub
con el nombre del juego y fotos.

## Créditos

- [ESPectrum](https://github.com/EremusOne/ESPectrum): Víctor Iborra (Eremus), David
  Crespo y todas las personas a las que dan las gracias allí. Su Z80 viene de
  [z80cpp](https://github.com/jsanchezv/z80cpp), de José Luis Sánchez, y su AY de
  libayemu, de Alexander Sashnov.
- Plantilla de cores y firmware: [sylverb](https://github.com/sylverb).
- Port a la Game & Watch: julenvitoria.

## Licencia

GPL-3.0, como ESPectrum ([LICENSE](LICENSE)). El SDK de `sdk/` es MIT
([sdk/LICENSE](sdk/LICENSE)).
