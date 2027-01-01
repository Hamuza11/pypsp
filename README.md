# PyPSP

PyPSP is a Python development framework for native PlayStation Portable
homebrew. It cross-compiles a small MicroPython runtime and PSPSDK bindings,
freezes Python modules and converted assets into the application, and packages
the result as `build/EBOOT.PBP`.

The goal is to let a developer write ordinary Python, run `pypsp build`, and
copy one EBOOT to `PSP/GAME/<name>/EBOOT.PBP` without writing C wrappers or
managing PSP hardware details.

## Quick start

Requirements are Python 3.11+, GNU Make, and a PSP cross-toolchain. From a
checkout:

```bash
python3 -m pip install .
pypsp doctor
pypsp new MyGame
cd MyGame
pypsp build
```

For source-tree development without installing:

```bash
PYTHONPATH=. python3 -m pypsp doctor
```

The wheel contains the native port, vendored MicroPython, and build tools, so a
non-editable installation can cross-compile projects too. The resulting EBOOT
contains the Python runtime, frozen modules, and assets; it does not require a
Python installation or external asset directory on the PSP.

## Commands

```bash
pypsp new MyGame       # create a project
pypsp build            # produce build/EBOOT.PBP
pypsp build --clean    # full rebuild
pypsp package          # create build/PSP/GAME/MyGame/EBOOT.PBP
pypsp run              # build and launch PPSSPP
pypsp clean            # remove build output
pypsp doctor           # check the local toolchain
```

Copy `build/EBOOT.PBP` to `PSP/GAME/MyGame/EBOOT.PBP` on a memory stick, or use
the directory created by `pypsp package`.

## Examples

Complete projects are provided for Hello PSP, controller input, sprite
movement, animation, audio, and the Star Catcher mini-game:

```bash
cd examples/mini_game
pypsp build
```

See [examples/README.md](examples/README.md) for controls and descriptions.

## Documentation

- [Installation](docs/installation.md)
- [Getting started](docs/getting-started.md)
- [Python API](docs/api.md)
- [Assets and conversion](docs/assets.md)
- [PPSSPP and physical PSP deployment](docs/running.md)
- [Architecture](docs/architecture.md)
- [Troubleshooting](docs/troubleshooting.md)

## Current status and limitations

- The native MicroPython port, GU renderer, controller input, timing, save
  files, and PCM audio bindings are implemented.
- Common non-interlaced 8-bit PNG and uncompressed WAV conversion work without
  optional dependencies. Pillow handles additional image formats; `ffmpeg`
  handles OGG/MP3 input.
- The built-in font is ASCII-oriented. Runtime external Python imports and
  native extension loading are not supported; freeze required modules at build
  time.
- Host tests, non-editable wheel installation, native cross-builds, and
  PPSSPP smoke tests have been exercised. PPSSPP audio tests use a dummy host
  audio driver and do not verify audible sound quality.
- Physical PSP hardware has **not** been tested. PPSSPP success is not a claim
  of physical-hardware validation.

Run host tests with:

```bash
PYTHONPATH=. python3 -m unittest discover -s tests -v
```

PyPSP is distributed under the MIT license. Vendored MicroPython and PSPSDK
materials retain their respective licenses.
