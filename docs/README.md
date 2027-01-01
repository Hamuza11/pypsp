# PyPSP documentation

PyPSP turns ordinary Python source and project assets into a native PSP
`EBOOT.PBP` using MicroPython and PSPSDK. The Python runtime, modules, and
assets are embedded in the executable; the PSP does not need a Python install.

- [Installation and toolchain](installation.md)
- [Getting started and CLI](getting-started.md)
- [Python API](api.md)
- [Assets and conversion](assets.md)
- [Running on PPSSPP or a PSP](running.md)
- [Architecture and memory](architecture.md)
- [Troubleshooting](troubleshooting.md)
- [Examples](../examples/README.md)

## Verification status

The host build, non-editable wheel install, native cross-compilation, and
PPSSPP smoke tests are implemented and exercised. PPSSPP tests use the software
renderer; audio tests use a dummy host audio driver, so they verify native
playback execution and error handling, not audible sound quality.

Physical PSP hardware has not been tested. A successful build or PPSSPP run is
not a claim of physical-hardware validation. See [running](running.md) for the
deployment procedure and [troubleshooting](troubleshooting.md) for diagnostics.
