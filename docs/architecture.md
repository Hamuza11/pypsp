# Architecture and memory

## Build flow

```text
project Python + assets
        |
        v
pypsp host CLI
  - read pypsp.toml
  - collect/freeze Python modules
  - convert and embed assets
        |
        v
generated app_content.c
        |
        v
psp-gcc + MicroPython + PSPSDK native bindings
        |
        v
psp-fixup-imports -> strip -> PARAM.SFO -> pack-pbp
        |
        v
build/EBOOT.PBP
```

The host package carries the native port and vendored MicroPython sources so
an installed wheel can perform the same build. No host CPython runtime is
embedded in the PSP executable.

## Native modules

- `main.c` / `hal.c`: MicroPython startup, heap, timers, and shutdown.
- `bindings.c`: Python-facing native functions.
- `graphics.c`: GU framebuffers, shapes, font, textures, transforms, and alpha.
- `input.c`: digital and analog controller polling and transitions.
- `audio.c`: native PCM streaming threads and channel lifecycle.
- `storage.c`: confined save-file access under the memory stick.
- `assets.c`: lookup of frozen asset data.

Expensive drawing, texture upload, audio buffering, and file I/O stay in C.
The high-level `pypsp` package remains ordinary Python.

## PSP-1000 baseline

The baseline target assumes a 32 MB PSP-1000, a 480x272 display, and limited
VRAM. The port uses a fixed-size MicroPython heap and fixed GU buffer layout;
`large_memory` changes the EBOOT memory metadata for larger models. Texture
slots and audio streams have explicit limits so resource exhaustion produces
an error instead of an unbounded allocation.

## Supported Python subset

The port enables MicroPython's compiler, garbage collector, core builtins,
classes/functions/exceptions, frozen source imports, and selected modules such
as `math` and `struct`. Runtime loading of external `.py` files and native
extension modules is not supported; freeze all required modules at build time.
The built-in font is ASCII-oriented. Consult the source and error messages for
the exact MicroPython version's feature set.

## Licensing

PyPSP is distributed under the repository's MIT license. Vendored MicroPython
and PSPSDK/font materials retain their respective licenses; see
`third_party/micropython/LICENSE` and `native/psp/PSPSDK-LICENSE.txt`.
