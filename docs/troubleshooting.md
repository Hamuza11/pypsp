# Troubleshooting

## `pypsp doctor` reports missing tools

Install GNU Make and the PSP cross-toolchain, then ensure `psp-gcc`,
`psp-config`, `psp-fixup-imports`, `mksfoex`, `pack-pbp`, and `psp-strip` are on
`PATH`. Set `PSPDEV`/`PSPSDK` if they are installed in a nonstandard location.

## Build fails with compiler or import errors

Run `pypsp build --clean --verbose`. Use a consistent PSPSDK/toolchain
installation. The build must run `psp-fixup-imports` before stripping and
packaging; do not replace that step with a manual strip of the ELF. A clean
rebuild is important after changing native sources.

## `PyPSP: Python application failed`

The native program keeps a diagnostic screen visible instead of silently
returning to the XMB. Check:

- `project.entry` names an existing frozen Python file.
- Every imported project module is inside the project and was collected.
- A top-level project package is not named `pypsp` (the framework owns that
  name).
- The EBOOT was rebuilt after the latest source changes.

Runtime external imports are intentionally unsupported; freeze modules during
the build.

## An image or audio asset is not found

Use the project-relative path, including `assets/`, and rebuild so the asset is
in the freeze manifest. Image conversion errors may mean an unsupported PNG
variant; install Pillow. OGG/MP3 conversion requires `ffmpeg`; WAV is the
dependency-free alternative.

## Audio does not start or no sound is heard

Check `Audio.playing()`, volume, and the four-stream limit. Close streams when
they are no longer needed. PPSSPP tests in the current environment use a dummy
host audio driver, so they do not establish audible sound quality or physical
PSP audio behavior. Try a short WAV first to isolate conversion issues.

## Save files are missing or rejected

Files live below `ms0:/PSP/GAME/PyPSP/`. Use a relative path without
backslashes or `..`; parent directories are created automatically. The root is
shared by PyPSP applications, so choose unique filenames. Embedded assets are
read-only.

## PPSSPP cannot open the EBOOT

Check that the file exists and is readable by the emulator. Flatpak may need
additional filesystem permission; placing the test EBOOT in an accessible home
directory can help. Use `pypsp run` with `PYPSP_PPSSPP` pointing to the actual
emulator executable if automatic discovery fails.

## Physical PSP testing

No physical PSP verification is claimed by the current test results. Test a
backup or disposable memory stick first, confirm the PSP model and memory
setting, and check graphics, controller input, audio, save files, and shutdown
on the actual device.
