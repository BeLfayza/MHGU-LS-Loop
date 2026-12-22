# LS Loop

A Forge plugin for **Monster Hunter Generations Ultimate 1.4.0** (Switch / Ryujinx / Eden / MHGU Recomp) that makes Long Sword play like the newer games when you tap the attack buttons.

**Tested in Online with un-modded Player, works and damage inputted on server**

## Features

Look below dawg, I'm not explaining twice.

## Settings (Purple-lib, optional)

Install [Purple-lib](https://gamebanana.com/mods/740376) r34 or newer (API v5). Then open:

**Options > Mod Options > Long Sword Loop**

| Row | Default | Meaning |
| --- | --- | --- |
| X Loop | On | Tap X loops Overhead > Thrust > Rising |
| A Loop | On | Tap A loops Thrust > Rising > Thrust |
| 3 Hunter Arts | Off | Allow bringing 3 Hunter Arts in all style |
| Allow Diff Lv Hunter Arts | Off | Allow bringing different Hunter Arts Level at once (for example Sakura Slash I + II + III) |
| Newgen Drawn Control | Off | While drawn: R = sheathe (Y), ZR = Spirit (R). While sheathed: ZR = Special Draw (R+X+A). Sheathed R (sprint) is unchanged |
| Valor Spirit Roundslash | Off | Valor style: unlock Spirit Roundslash on non-Valor Spirit Combo |
| Valor always Fade Slash | Off | Valor style: allows Fade Slash (X+A) before Valor state |
| Adept Reckoning to Roundslash | Off | Adept style: change Spirit Reckoning to Spirit Roundslash for easier hit |
| Adept Spirit Moves after Evade | Off | Adept style: in the just-evade window, press Spirit (R, or ZR / R+X+A while sheathed) to force Spirit Reckoning / Roundslash without X first; works both drawn and sheathed |

Changes apply immediately and are saved to `ls_loop.ini` in the save folder when the page closes. Without Purple-lib the plugin still works with the defaults (both loops On, optional features Off).

## Install

1. Build or download from [releases](https://github.com/BeLfayza/MHGU-LS-Loop/releases)
2. Copy the `LS-loop` folder from `out/` if you Build or from inside the .zip if you download into your mods folder:

```
<mods folder>/LS-loop/romfs/nativeNX/plugins/ls_loop.nro
```

- **Ryujinx / Eden / Atmosphère:** `<MHGU mods folder>/LS-loop/romfs/nativeNX/plugins/ls_loop.nro`
- **MHGU Recomp (PC/Android):** `mods/LS-loop/romfs/nativeNX/plugins/ls_loop.nro`

3. Start the game. Go to a Quest and start Hunting (I guess bro).

Please report issues with the `[ls-loop]` log lines.

## Notes

- Built for MHGU 1.4.0 (build `FB08F1D20FD1204FE7070672777F869B`).
- Might conflict with other input mods that rewrite gameplay controls.

## Build

Needs Python 3 and Zig 0.17 (or Clang + LLD for ARM):

```powershell
python build.py --zig C:\path\to\zig.exe
```

Output default: `out/LS-loop/romfs/nativeNX/plugins/ls_loop.nro`.
