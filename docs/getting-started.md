# Getting started

## Create a project

```bash
pypsp new MyGame
cd MyGame
```

The initial layout is:

```text
MyGame/
├── main.py
├── assets/
│   └── README.txt
├── pypsp.toml
└── build/                 # created by the build
```

Edit `main.py` using the public API:

```python
from pypsp import *

app = PSPApp("My First PSP Game")
screen = Screen()
pad = Controller()
player_x = 100

while app.running:
    app.clock.tick()
    screen.clear(Color.BLACK)
    if pad.pressed(Button.START):
        app.stop()
    if pad.held(Button.RIGHT):
        player_x += 2
    if pad.held(Button.LEFT):
        player_x -= 2
    screen.fill_rect(player_x, 120, 24, 24, Color.CYAN)
    screen.text("Hello PSP!", 20, 20, Color.WHITE, 2)
    screen.present()
```

## Build

```bash
pypsp build
```

The build collects project `.py` files, freezes the `pypsp` device modules,
converts and embeds assets, cross-compiles the native runtime, and creates:

```text
build/EBOOT.PBP
```

Use `pypsp build --clean` for a full rebuild or `--verbose` to see compiler and
packager output. A project can have additional Python modules and a custom
entry point:

```toml
[project]
name = "MyGame"
title = "My Game"
version = "01.00"
entry = "src/start.py"

[build]
firmware = "600"
large_memory = false
```

All project modules are frozen at build time. External `.py` files and native
modules are not loaded from the PSP filesystem at runtime.

## Package and run

```bash
pypsp package
pypsp run
```

`package` creates the deployable layout under
`build/PSP/GAME/MyGame/EBOOT.PBP`. `run` builds and launches PPSSPP with the
resulting EBOOT. Set `PYPSP_PPSSPP` to the emulator executable
if it is not on `PATH`.

Remove generated build output with:

```bash
pypsp clean
```

See [running](running.md) for copying the package to a memory stick and for
PPSSPP keyboard controls.
