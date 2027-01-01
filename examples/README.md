# PyPSP examples

Each directory is a complete project. With PyPSP installed, run `pypsp build`
inside it. From a source checkout, use:

```bash
cd examples/hello
PYTHONPATH=../.. python3 -m pypsp build
```

Then copy `build/EBOOT.PBP` to `PSP/GAME/<example>/EBOOT.PBP` or launch it with
PPSSPP.

| Example | Demonstrates | Controls |
| --- | --- | --- |
| `hello` | Text, colors, frame presentation | START quits |
| `controller` | Digital buttons and analog stick | Hold buttons to see them; START quits |
| `sprite` | Texture loading, sprites, D-pad/analog movement | D-pad or analog moves; START quits |
| `animation` | Multiple textures and frame timing | START quits |
| `audio` | PCM music playback, play/stop, volume path | CROSS toggles playback; START quits |
| `mini_game` | A small game loop with shapes, input, timing, score, lives, and catch audio | Move with D-pad/analog; CROSS retries; START quits |

The mini-game is implemented using only the public Python API. Its falling
objects are native-filled rectangles and its catch sound is an embedded WAV;
no hidden C game logic is required.

PPSSPP keyboard mappings vary by configuration. On a typical Linux default,
Cross is Z and Start is Space; see [the running guide](../docs/running.md).
