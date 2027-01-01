# Running on PPSSPP or a PSP

## PPSSPP

Build first:

```bash
pypsp build
```

Then launch the EBOOT with PPSSPP, or use `pypsp run`. If the emulator is not
on `PATH`:

```bash
export PYPSP_PPSSPP=/path/to/PPSSPPSDL
pypsp run
```

A Flatpak installation can be launched directly when its filesystem
permissions allow access to the project:

```bash
flatpak run org.ppsspp.PPSSPP build/EBOOT.PBP
```

PPSSPP's default Linux keyboard mapping is commonly:

| PSP action | Keyboard |
| --- | --- |
| D-pad | Arrow keys |
| Cross | Z |
| Circle | X |
| Square | A |
| Triangle | S |
| L / R | Q / W |
| Start | Space |
| Select | Enter |

Mappings can be changed in PPSSPP's Controls settings; check the mapping if a
button does not respond. The examples use START to quit and, where applicable,
CROSS for play/retry.

## Physical PSP

Use `pypsp package` to create the memory-stick layout:

```text
build/PSP/GAME/MyGame/EBOOT.PBP
```

Copy that `EBOOT.PBP` to the corresponding location on the PSP memory stick:

```text
PSP/GAME/MyGame/EBOOT.PBP
```

Then launch it from the PSP XMB. The EBOOT contains the MicroPython runtime,
frozen modules, and converted assets; do not copy a separate Python installation
or the host `assets` directory.

Keep `large_memory = false` for PSP-1000 compatibility. Enable it only after
confirming the target model has the larger memory configuration. Physical PSP
testing has not been performed in the current verification environment.

## Troubleshooting launch problems

If PPSSPP cannot open the file, check the path and Flatpak filesystem access.
If the PSP does not show the game, verify the exact `PSP/GAME/<name>` directory,
the EBOOT filename, and that the memory stick is connected. See
[troubleshooting](troubleshooting.md) for build and runtime diagnostics.
