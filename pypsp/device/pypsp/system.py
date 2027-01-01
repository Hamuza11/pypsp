import _pypsp


class _Memory:
    def available(self):
        return _pypsp.memory_available()


memory = _Memory()


def available_memory():
    return memory.available()
