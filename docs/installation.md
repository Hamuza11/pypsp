# Installation and toolchain

## Requirements

- Python 3.11 or newer on the development computer.
- GNU Make.
- A PSP cross-toolchain providing `psp-gcc`, `psp-config`, PSPSDK,
  `psp-fixup-imports`, `mksfoex`, `pack-pbp`, and `psp-strip`.
- Optional: Pillow for additional image formats and `ffmpeg` for OGG/MP3 audio.

The PSP port targets the Allegrex/MIPS CPU used by the PSP. PSP-1000 is the
baseline target; `large_memory = true` is intended only for PSP-2000 and later
models with 64 MB RAM.

## Install from a checkout

```bash
python3 -m pip install .
pypsp doctor
```

For development without installing, run from the repository root:

```bash
PYTHONPATH=. python3 -m pypsp doctor
```

A built wheel contains the PSP port, vendored MicroPython sources, and freeze
tools under `pypsp/_framework`. An editable or source-tree installation uses
the repository files directly. You do not need to copy MicroPython or PSPSDK
into each project.

When installing from a published package, the equivalent command is:

```bash
python3 -m pip install pypsp
```

## PSPDEV environment

If the tools are not already on `PATH`, point to the PSPDEV installation:

```bash
export PSPDEV=/path/to/pspdev
export PSPSDK="$PSPDEV/psp/sdk"
export PATH="$PSPDEV/bin:$PATH"
```

`psp-config --pspsdk-path` can be used to discover the SDK location. PyPSP uses
`psp-config` for the SDK and PSP include/library paths.

## Optional asset dependencies

```bash
python3 -m pip install 'pypsp[images]'  # Pillow fallback
# Install ffmpeg with your system package manager for OGG/MP3 input.
```

Common non-interlaced 8-bit PNG and uncompressed WAV files work without these
optional dependencies. See [assets](assets.md) for exact limitations.

## Check the installation

```bash
pypsp doctor
```

A required-tool failure returns a nonzero status. PPSSPP and `ffmpeg` are
reported as optional. If PPSSPP is installed only as a Flatpak, it may not be
on the host `PATH`; launch it directly or set `PYPSP_PPSSPP` as described in
[running](running.md).
