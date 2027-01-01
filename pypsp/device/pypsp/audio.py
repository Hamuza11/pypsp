import _pypsp


class Audio:
    def __init__(self, source):
        self.source = source
        self._handle = -1
        self.volume = 32768
        self._handle = _pypsp.audio_load(source)

    @classmethod
    def load(cls, source):
        return cls(source)

    def _check_open(self):
        if self._handle < 0:
            raise ValueError("audio is closed")

    def play(self):
        self._check_open()
        _pypsp.audio_play(self._handle)

    def stop(self):
        self._check_open()
        _pypsp.audio_stop(self._handle)

    def playing(self):
        self._check_open()
        return _pypsp.audio_playing(self._handle)

    def set_volume(self, volume):
        self._check_open()
        if volume < 0 or volume > 1.0:
            raise ValueError("volume must be between 0.0 and 1.0")
        self.volume = int(volume * 32768)
        _pypsp.audio_set_volume(self._handle, self.volume)

    def close(self):
        if self._handle < 0:
            return
        handle = self._handle
        self._handle = -1
        _pypsp.audio_free(handle)

    def __enter__(self):
        self._check_open()
        return self

    def __exit__(self, exc_type, exc_value, traceback):
        self.close()

    def __del__(self):
        try:
            self.close()
        except Exception:
            # Destructors can run while the native runtime is shutting down.
            pass
