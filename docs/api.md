# Python API

The device package is frozen into each application. Import it with ordinary
Python syntax:

```python
from pypsp import *
from pypsp.system import memory
from pypsp.time import Clock, sleep
```

## Application lifecycle

`PSPApp(title)` creates the application state, a `Screen`, and a `Clock`.
`app.running` is true while the application should continue. Call `app.stop()`
or assign `app.running = False` to request exit.

A callback-style loop is also available:

```python
pad = Controller()

def frame(app, delta):
    app.screen.clear(Color.BLACK)
    app.screen.text("Hello", 20, 20)
    app.screen.present()
    if pad.pressed(Button.START):
        app.stop()

app.run(frame)
```

`PSPApp.run` calls `clock.tick()` before each callback and shuts down native
resources when the loop ends. A manual `while app.running` loop is also
supported; the native program performs final cleanup after the frozen script
returns.

## Display and colors

`Screen()` targets the PSP's native 480x272 display. Other dimensions are
rejected rather than silently producing a distorted image.

```python
screen.clear(Color.BLACK)       # begin a frame and clear it
screen.fill_rect(x, y, w, h, Color.CYAN)
screen.rect(x, y, w, h, Color.WHITE)
screen.line(x1, y1, x2, y2, Color.WHITE)
screen.text("Hello", x, y, Color.WHITE, scale=1)
screen.present()                # finish and swap the framebuffer
```

Colors can be made with `Color.rgb(r, g, b)` or
`Color.rgba(r, g, b, alpha)`. Named colors include `BLACK`, `WHITE`, `RED`,
`GREEN`, `BLUE`, `YELLOW`, `CYAN`, `MAGENTA`, and `TRANSPARENT`.

`Screen.begin_frame()` is available for custom drawing loops; normal users
should prefer `clear()` followed by `present()`.

## Textures, sprites, and animation

```python
texture = Texture.load("assets/player.png")
sprite = Sprite(texture, x=100, y=100, scale=2, rotation=0.0, alpha=255)

while app.running:
    delta = app.clock.tick()
    sprite.x += 1
    sprite.draw(screen)
    screen.present()
```

`Texture` also accepts an asset path directly through `Sprite` or `Animation`.
`Texture.draw(screen, x, y, scale=..., scale_x=..., scale_y=..., rotation=...,
alpha=...)` supports independent axis scaling, rotation around the texture
center, and 0–255 alpha. `texture.free()` releases its native texture slot;
`close`-style cleanup is also handled by the object destructor where possible.

`Animation(frames, fps=10, x=0, y=0, scale=1)` accepts texture objects or asset
paths. Call `animation.update(delta)` once per frame and then
`animation.draw(screen)`. Frames loop automatically.

## Controller

```python
pad = Controller()
if pad.pressed(Button.CROSS):
    print("Cross pressed")
if pad.released(Button.CROSS):
    print("Cross released")
if pad.held(Button.LEFT):
    print("Left is held")
axis_x, axis_y = pad.analog()
```

`Button` includes SELECT, START, the D-pad, L1/R1, L2/R2 aliases through
`LTRIGGER`/`RTRIGGER`, L3/R3, TRIANGLE, CIRCLE, CROSS, SQUARE, HOME, and HOLD.

`pressed` and `released` report transitions since the previous poll;
`held` reports the current state. `Screen.present()` polls once per frame.
For a custom loop that does not present, call `pad.update()` at a regular
interval. Analog values are normalized to approximately -1.0 through 1.0 with
a small center deadzone.

## Audio

```python
music = Audio.load("assets/music.ogg")
music.set_volume(0.5)
music.play()
if music.playing():
    print("playing")
music.stop()
music.close()
```

Audio assets are converted to 44.1 kHz signed 16-bit PCM, mono or stereo.
WAV works without external tools; OGG and MP3 require `ffmpeg`. There are four
native audio stream slots. `set_volume` accepts 0.0 through 1.0. `close()` is
idempotent and releases the stream; `with Audio.load(...) as sound:` is also
supported. Playback and channel cleanup run in native code.

## Storage

```python
save = File("nested/save.dat")
save.write("Hello PSP")
data = save.read()             # bytes
save.remove()
make_dir("nested")
```

Paths are relative to `ms0:/PSP/GAME/PyPSP/`. Absolute paths, backslashes, and
`..` traversal are rejected. Parent directories are created for writes.
`write` replaces the file contents in normal/write mode and appends when the
file was opened with mode `"a"`; strings are encoded to bytes. Embedded assets
are read-only and cannot be overwritten or removed. The save root is
shared by PyPSP applications, so use game-specific filenames.

## Timing and diagnostics

`Clock.tick()` returns delta time in seconds. `Clock.elapsed()` returns seconds
since creation/reset, and `Clock.reset()` restarts both measurements.
`pypsp.time.sleep(seconds)` sleeps for a nonnegative duration.

```python
from pypsp.system import memory
print(memory.available())       # approximate free kernel memory in bytes
```

This is a diagnostic, not a guarantee of how much memory a particular Python
allocation will have available.
