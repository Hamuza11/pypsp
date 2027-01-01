import _pypsp


class Color:
    @staticmethod
    def rgba(red, green, blue, alpha=255):
        return ((alpha & 255) << 24) | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255)

    @staticmethod
    def rgb(red, green, blue):
        return Color.rgba(red, green, blue, 255)


Color.BLACK = Color.rgb(0, 0, 0)
Color.WHITE = Color.rgb(255, 255, 255)
Color.RED = Color.rgb(255, 0, 0)
Color.GREEN = Color.rgb(0, 255, 0)
Color.BLUE = Color.rgb(0, 0, 255)
Color.YELLOW = Color.rgb(255, 255, 0)
Color.CYAN = Color.rgb(0, 255, 255)
Color.MAGENTA = Color.rgb(255, 0, 255)
Color.TRANSPARENT = Color.rgba(0, 0, 0, 0)


class Screen:
    def __init__(self, width=480, height=272):
        if width != 480 or height != 272:
            raise ValueError("the PSP native renderer uses a 480x272 screen")
        _pypsp.init()
        self.width, self.height = _pypsp.screen_size()

    def begin_frame(self):
        _pypsp.begin_frame()

    def clear(self, color=Color.BLACK):
        _pypsp.screen_clear(color)

    def present(self):
        _pypsp.screen_present()

    def text(self, text, x, y, color=Color.WHITE, scale=1):
        _pypsp.draw_text(str(text), int(x), int(y), color, int(scale))

    draw_text = text

    def rect(self, x, y, width, height, color=Color.WHITE):
        _pypsp.draw_rect(int(x), int(y), int(width), int(height), color)

    def fill_rect(self, x, y, width, height, color=Color.WHITE):
        _pypsp.draw_fill_rect(int(x), int(y), int(width), int(height), color)

    def line(self, x1, y1, x2, y2, color=Color.WHITE):
        _pypsp.draw_line(int(x1), int(y1), int(x2), int(y2), color)


class Texture:
    def __init__(self, source):
        self._handle = -1
        self._freed = True
        _pypsp.init()
        info = _pypsp.asset_info(source)
        if info is None:
            raise OSError("image asset not found: " + str(source))
        self.width, self.height, kind = info
        if kind != 1:
            raise ValueError("texture asset was not converted to RGBA")
        self.source = source
        self._handle = _pypsp.texture_load(source)
        self._freed = False

    @classmethod
    def load(cls, source):
        return cls(source)

    def draw(self, screen=None, x=0, y=0, scale=1.0, scale_x=None, scale_y=None,
             rotation=0.0, alpha=255):
        if self._freed:
            raise ValueError("texture has been freed")
        if scale_x is None:
            scale_x = scale
        if scale_y is None:
            scale_y = scale
        _pypsp.texture_draw(self._handle, float(x), float(y), float(scale_x),
                            float(scale_y), float(rotation), int(alpha))

    def free(self):
        if not self._freed:
            _pypsp.texture_free(self._handle)
            self._freed = True

    def __del__(self):
        try:
            self.free()
        except Exception:
            # The native runtime may already be shutting down.
            pass


class Sprite:
    def __init__(self, texture, x=0, y=0, scale=1.0, rotation=0.0, alpha=255):
        self.texture = texture if isinstance(texture, Texture) else Texture(texture)
        self.x = x
        self.y = y
        self.scale = scale
        self.rotation = rotation
        self.alpha = alpha

    @property
    def width(self):
        return self.texture.width

    @property
    def height(self):
        return self.texture.height

    def draw(self, screen=None):
        self.texture.draw(screen, self.x, self.y, self.scale, rotation=self.rotation,
                          alpha=self.alpha)


class Animation:
    def __init__(self, frames, fps=10, x=0, y=0, scale=1.0):
        if fps <= 0:
            raise ValueError("fps must be positive")
        self.frames = [frame if isinstance(frame, Texture) else Texture(frame) for frame in frames]
        if not self.frames:
            raise ValueError("animation needs at least one frame")
        self.frame_duration = 1.0 / fps
        self.x = x
        self.y = y
        self.scale = scale
        self.index = 0
        self.elapsed = 0.0

    def update(self, delta):
        self.elapsed += delta
        while self.elapsed >= self.frame_duration:
            self.elapsed -= self.frame_duration
            self.index = (self.index + 1) % len(self.frames)

    def draw(self, screen=None):
        self.frames[self.index].draw(screen, self.x, self.y, self.scale)
