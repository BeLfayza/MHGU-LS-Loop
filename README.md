# LS Loop

A Forge plugin for **Monster Hunter Generations Ultimate 1.4.0** (Switch / Ryujinx / Eden / MHGU Recomp) that makes Long Sword play like the newer games when you tap the attack buttons.

**Tested in Online with un-modded Player, works and damage inputted on server**

## Features

- Triangle loop works from sheathed too: the first tap is the normal draw slash, then the loop continues.
- Circle loop forces Thrust at the Rising Slash next-action window, the same timing Guild style uses for Rising Slash > Overhead Slash (MHGU itself refuses A after Rising Slash).
- Loop only runs for the local Long Sword hunter on the field; menus are untouched.
- Optional drawn controls: while the sword is out, R sheathes (Y) and ZR does Spirit (R). Sheathed controls are unchanged.
- Optional Valor Spirit Roundslash: Valor style can finish Spirit Slash III with Spirit Roundslash even before Valor state, using the same timing as Guild style's Spirit Slash III > Roundslash.

## Settings (Purple-lib, optional)

Install [Purple-lib](https://gamebanana.com/mods/740376) r34 or newer (API v5). Then open:

**Options > Mod Options > LS Loop**

| Row | Default | Meaning |
| --- | --- | --- |
| Triangle loop (X) | On | Tap X loops Overhead > Thrust > Rising (also from sheathed) |
| Circle loop (A) | On | Tap A loops Thrust > Rising > Thrust |
| Drawn controls | Off | While drawn: R = sheathe (Y), ZR = Spirit (R). Sheathed R (sprint) is unchanged. Uses R/ZR swap on the pad word |
| Valor finisher | Off | Valor style: Spirit Roundslash after Spirit Slash III works even before Valor state |
| Valor always Fade Slash | Off | Valor style: allows Fade Slash (X+A) before Valor state |

Changes apply immediately and are saved to `ls_loop.ini` in the save folder when the page closes. Without Purple-lib the plugin still works with the defaults (both loops On, optional features Off).

## Install

1. Install Forge first (1.4.0 or newer; 1.5.1 / 2.0.0 recommended).
2. Copy the `LS-loop` folder from `out/` into your mods folder:

```
<mods folder>/LS-loop/romfs/nativeNX/plugins/ls_loop.nro
```

- **Ryujinx / Eden / Atmosphère:** `<MHGU mods folder>/LS-loop/romfs/nativeNX/plugins/ls_loop.nro`
- **MHGU Recomp (PC):** `mods/LS-loop/romfs/nativeNX/plugins/ls_loop.nro`

3. Start the game. The log should show `[ls-loop] pad hook installed`.

Never tested in-game by the build author — please report issues with the `[ls-loop]` log lines.

## Notes

- Built for MHGU 1.4.0 (build `FB08F1D20FD1204FE7070672777F869B`).
- Might conflict with other input mods that rewrite gameplay X/A (e.g. Type 5 / Better Inputs). Test without them first.

## Build

Needs Python 3 and Zig 0.17 (or Clang + LLD for ARM):

```powershell
python build.py --zig C:\path\to\zig.exe
```

Output default: `out/LS-loop/romfs/nativeNX/plugins/ls_loop.nro`.
