import _pypsp


class File:
    def __init__(self, path, mode="r"):
        self.path = path
        self.mode = mode
        self.closed = False
        if "w" in mode or "a" in mode:
            if not _pypsp.file_exists(path):
                _pypsp.file_write(path, b"")

    def read(self):
        if self.closed:
            raise ValueError("file is closed")
        return _pypsp.file_read(self.path)

    def write(self, data):
        if self.closed:
            raise ValueError("file is closed")
        if isinstance(data, str):
            data = data.encode()
        if "a" in self.mode:
            _pypsp.file_append(self.path, data)
        else:
            _pypsp.file_write(self.path, data)
        return len(data)

    def exists(self):
        return _pypsp.file_exists(self.path)

    def remove(self):
        return _pypsp.file_remove(self.path)

    def close(self):
        self.closed = True


def make_dir(path):
    return _pypsp.file_mkdir(path)
