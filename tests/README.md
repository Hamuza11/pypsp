# Tests

Run the fast host suite from the repository root:

```bash
PYTHONPATH=. python3 -m unittest discover -s tests -v
```

The host suite covers configuration validation, PNG/WAV conversion, asset
packaging, source collection and freezing, project creation, and CLI cleanup.
It does not need a PSP SDK.

To include the native cross-build smoke test when a PSP toolchain is installed:

```bash
PYPSP_NATIVE_TEST=1 PYTHONPATH=. python3 -m unittest discover -s tests -v
```

That test creates a temporary project, builds an EBOOT, checks its PBP header,
and inspects the ELF for 32-bit little-endian Allegrex output. PPSSPP rendering,
controller automation, audio execution, and physical-hardware checks are
integration tests performed separately; they are not replaced by this host
test.
