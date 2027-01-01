import _pypsp
from .graphics import Screen
from .time import Clock


class PSPApp:
    def __init__(self, title="PyPSP Application"):
        self.title = title
        self._running = True
        self.screen = Screen()
        self.clock = Clock()
        self.config = {}

    @property
    def running(self):
        return self._running and _pypsp.running()

    @running.setter
    def running(self, value):
        self._running = bool(value)
        if not value:
            _pypsp.request_exit()

    def stop(self):
        self.running = False

    def run(self, frame):
        while self.running:
            delta = self.clock.tick()
            frame(self, delta)
        _pypsp.shutdown()
