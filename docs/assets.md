# Assets and conversion

Put project assets below `assets/`. Paths used by the API are relative to the
project directory, for example `assets/player.png`.

Every file below `assets/` is included in the EBOOT. Images and audio are
converted to native-friendly representations; other files are embedded as raw
bytes. The resulting application does not read the host project directory or
require external asset files on the PSP.

## Images

| Input | Conversion | Requirement |
| --- | --- | --- |
| Common non-interlaced 8-bit PNG | RGBA8 | Standard library decoder |
| Other PNG variants | RGBA8 | Pillow fallback |
| JPEG, BMP, GIF | RGBA8 | Pillow fallback |

The built-in PNG decoder handles the usual color types 0, 2, 3, 4, and 6 and
the standard scanline filters. Palette transparency is supported. For other
PNG variants, install `pypsp[images]`; otherwise a clear error is reported.
GIF input is treated as a still image, not as an animation.

Textures are uploaded by the native GU renderer. The renderer handles texture
memory, cache writeback, scaling, rotation, and alpha blending.

## Audio

| Input | Conversion | Requirement |
| --- | --- | --- |
| Uncompressed mono/stereo WAV, 8/16/32-bit PCM | 44.1 kHz signed 16-bit PCM | Standard library |
| OGG or MP3 | 44.1 kHz stereo signed 16-bit PCM | `ffmpeg` on `PATH` |

WAV input is resampled on the host when necessary. The native audio engine
plays the converted PCM stream; it does not decode OGG or MP3 itself.

## Raw files

Files with other suffixes are embedded unchanged. They can be read through
`File.read("assets/data.bin")` when needed. Embedded assets are read-only;
use the storage API for save data instead.

Asset conversion output is regenerated during each build. Distinct nested
asset names are kept distinct, including names that would collide if path
separators were simply flattened.
