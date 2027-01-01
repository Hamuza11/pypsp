import _pypsp


def ticks_ms():
    return _pypsp.ticks_ms()


def sleep(seconds):
    if seconds < 0:
        raise ValueError("sleep duration cannot be negative")
    _pypsp.sleep_ms(int(seconds * 1000))


class Clock:
    def __init__(self):
        self._last = _pypsp.ticks_ms()
        self._started = self._last
        self.delta = 0.0

    def tick(self):
        now = _pypsp.ticks_ms()
        self.delta = (now - self._last) / 1000.0
        self._last = now
        return self.delta

    def elapsed(self):
        return (_pypsp.ticks_ms() - self._started) / 1000.0

    def reset(self):
        self._last = _pypsp.ticks_ms()
        self._started = self._last
        self.delta = 0.0
