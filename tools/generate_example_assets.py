#!/usr/bin/env python3
"""Create small, original assets used by the PyPSP examples."""
from __future__ import annotations

import array
import binascii
import math
from pathlib import Path
import struct
import wave
import zlib

ROOT = Path(__file__).resolve().parent.parent


def chunk(kind: bytes, data: bytes) -> bytes:
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", binascii.crc32(kind + data) & 0xFFFFFFFF)


def write_png(path: Path, width: int, height: int, pixel) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    rows = []
    for y in range(height):
        row = bytearray([0])
        for x in range(width):
            row.extend(pixel(x, y))
        rows.append(bytes(row))
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    data = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(b"".join(rows))) + chunk(b"IEND", b"")
    path.write_bytes(data)


def write_tone(path: Path, duration: float, notes: list[float], volume: float = 0.25) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    rate = 44100
    samples = array.array("h")
    count = int(rate * duration)
    for index in range(count):
        time = index / rate
        frequency = notes[int(time * len(notes) / duration) % len(notes)]
        envelope = min(1.0, (count - index) / (rate * 0.03))
        value = int(32767 * volume * envelope * math.sin(2 * math.pi * frequency * time))
        samples.append(value)
    if struct.pack("=H", 1) == b"\x01\x00":
        pass
    else:
        samples.byteswap()
    with wave.open(str(path), "wb") as output:
        output.setnchannels(1)
        output.setsampwidth(2)
        output.setframerate(rate)
        output.writeframes(samples.tobytes())


def config(name: str, title: str) -> None:
    directory = ROOT / "examples" / name
    directory.mkdir(parents=True, exist_ok=True)
    (directory / "pypsp.toml").write_text(
        f'''[project]\nname = "{name}"\ntitle = "{title}"\nversion = "01.00"\nentry = "main.py"\n\n[build]\nfirmware = "600"\nlarge_memory = false\n''',
        encoding="utf-8",
    )
    (directory / "assets").mkdir(exist_ok=True)


def main() -> None:
    for name, title in (("hello", "Hello PSP"), ("controller", "Controller Test"),
                        ("sprite", "Sprite Movement"), ("animation", "Sprite Animation"),
                        ("audio", "Audio Test"), ("mini_game", "Star Catcher")):
        config(name, title)

    def player(x: int, y: int) -> tuple[int, int, int, int]:
        if 3 <= x <= 12 and 3 <= y <= 13:
            if (x in (5, 10) and y in (6, 7)):
                return (20, 20, 20, 255)
            return (40, 220, 240, 255)
        return (0, 0, 0, 0)

    write_png(ROOT / "examples/sprite/assets/player.png", 16, 16, player)
    for frame in range(4):
        def animation_pixel(x: int, y: int, frame=frame) -> tuple[int, int, int, int]:
            cx = 8 + (frame - 1.5) * 0.7
            if (x - cx) ** 2 + (y - 8) ** 2 <= 20:
                return (255, 180 + frame * 20, 40, 255)
            return (0, 0, 0, 0)
        write_png(ROOT / f"examples/animation/assets/frame{frame}.png", 16, 16, animation_pixel)

    write_tone(ROOT / "examples/audio/assets/music.wav", 1.2, [261.63, 329.63, 392.0, 523.25])
    write_tone(ROOT / "examples/mini_game/assets/catch.wav", 0.12, [880.0], volume=0.18)


if __name__ == "__main__":
    main()
