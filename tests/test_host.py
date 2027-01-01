from __future__ import annotations

import binascii
from pathlib import Path
import struct
import tempfile
import unittest
import wave
import zlib

from pypsp.assets import decode_audio, decode_image, prepare_assets
from pypsp.builder import BuildError, collect_sources, framework_root
from pypsp.cli import main as cli_main
from pypsp.cli import new_project
from pypsp.config import ConfigError, load_config
from tools.freeze_sources import generate


def png_chunk(kind: bytes, data: bytes) -> bytes:
    return (struct.pack(">I", len(data)) + kind + data
            + struct.pack(">I", binascii.crc32(kind + data) & 0xFFFFFFFF))


def make_rgba_png(width: int, height: int, pixels: bytes) -> bytes:
    rows = b"".join(b"\0" + pixels[y * width * 4:(y + 1) * width * 4]
                    for y in range(height))
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", header)
            + png_chunk(b"IDAT", zlib.compress(rows)) + png_chunk(b"IEND", b""))


def make_wav(path: Path, rate: int = 8000, channels: int = 1) -> None:
    with wave.open(str(path), "wb") as output:
        output.setnchannels(channels)
        output.setsampwidth(2)
        output.setframerate(rate)
        output.writeframes(struct.pack("<hhhh", 100, -100, 200, -200) * channels)


class HostTests(unittest.TestCase):
    def test_png_decodes_rgba(self) -> None:
        pixels = bytes((255, 0, 0, 255, 0, 255, 0, 128))
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "pixel.png"
            path.write_bytes(make_rgba_png(2, 1, pixels))
            decoded, width, height = decode_image(path)
        self.assertEqual((width, height), (2, 1))
        self.assertEqual(decoded, pixels)

    def test_wav_is_normalized_to_pcm16_44100(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "tone.wav"
            make_wav(path)
            pcm, rate, channels = decode_audio(path)
        self.assertEqual((rate, channels), (44100, 1))
        self.assertGreater(len(pcm), 8)
        self.assertEqual(len(pcm) % 2, 0)

    def test_prepare_assets_converts_images_audio_and_raw_files(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            assets = root / "assets"
            assets.mkdir()
            (assets / "pixel.png").write_bytes(make_rgba_png(1, 1, b"\x01\x02\x03\x04"))
            make_wav(assets / "tone.wav")
            (assets / "note.txt").write_bytes(b"embedded")
            (assets / "a").mkdir()
            (assets / "a" / "b.png").write_bytes(make_rgba_png(1, 1, b"\x01\x01\x01\x01"))
            (assets / "a__b.png").write_bytes(make_rgba_png(1, 1, b"\x02\x02\x02\x02"))
            build = root / "build"
            result = prepare_assets(root, build)
            by_name = {item["name"]: item for item in result}
            self.assertEqual(by_name["assets/pixel.png"]["kind"], 1)
            self.assertEqual(by_name["assets/tone.wav"]["kind"], 2)
            self.assertEqual(by_name["assets/note.txt"]["kind"], 0)
            self.assertEqual(Path(by_name["assets/note.txt"]["path"]).read_bytes(), b"embedded")
            self.assertNotEqual(by_name["assets/a/b.png"]["path"], by_name["assets/a__b.png"]["path"])
            self.assertEqual(Path(by_name["assets/a/b.png"]["path"]).read_bytes(), b"\x01\x01\x01\x01")
            self.assertEqual(Path(by_name["assets/a__b.png"]["path"]).read_bytes(), b"\x02\x02\x02\x02")

    def test_collect_sources_freezes_project_and_device_modules(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "src").mkdir()
            (root / "src" / "start.py").write_text("VALUE = 1\n", encoding="utf-8")
            (root / "helper.py").write_text("VALUE = 2\n", encoding="utf-8")
            (root / "build").mkdir()
            (root / "build" / "ignored.py").write_text("bad\n", encoding="utf-8")
            sources = collect_sources(root, "src/start.py")
            names = {source["name"] for source in sources}
            self.assertIn("src/start.py", names)
            self.assertIn("helper.py", names)
            self.assertIn("pypsp/graphics.py", names)
            self.assertNotIn("build/ignored.py", names)
            with self.assertRaises(BuildError):
                collect_sources(root, "missing.py")

    def test_config_normalizes_entry_and_rejects_unsafe_values(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            config = root / "pypsp.toml"
            config.write_text(
                '[project]\nname = "demo"\nentry = "./src/start.py"\n'
                '[build]\nfirmware = "600"\nlarge_memory = false\n', encoding="utf-8")
            loaded = load_config(root)
            self.assertEqual(loaded["entry"], "src/start.py")
            for text in (
                '[project]\nname = ".."\n',
                '[project]\nname = "demo"\nentry = "../main.py"\n',
                '[project]\nname = "demo"\n[build]\nfirmware = "0"\n',
            ):
                config.write_text(text, encoding="utf-8")
                with self.assertRaises(ConfigError):
                    load_config(root)

    def test_new_project_and_clean_command(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            project = new_project("Demo", parent=root)
            self.assertTrue((project / "main.py").is_file())
            self.assertTrue((project / "pypsp.toml").is_file())
            (project / "build").mkdir()
            (project / "build" / "old").write_text("old", encoding="utf-8")
            self.assertEqual(cli_main(["clean", "--project", str(project)]), 0)
            self.assertFalse((project / "build").exists())

    def test_freeze_generator_includes_entry_and_binary_assets(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "main.py"
            asset = root / "asset.bin"
            source.write_bytes(b"VALUE = '\x00'\n")
            asset.write_bytes(b"\x00\xff\x10")
            manifest = {
                "entry": "main.py",
                "sources": [{"name": "main.py", "path": str(source)}],
                "assets": [{"name": "assets/a.bin", "path": str(asset), "kind": 0,
                            "width": -1, "height": -1}],
            }
            generated = generate(manifest)
        self.assertIn('const char pypsp_entry[] = "main.py', generated)
        self.assertIn("pypsp_asset_data_0", generated)
        self.assertIn("0, 255, 16", generated)

    def test_framework_resources_are_present(self) -> None:
        root = framework_root()
        self.assertTrue((root / "native" / "psp" / "Makefile").is_file())
        self.assertTrue((root / "third_party" / "micropython" / "py" / "runtime.c").is_file())
        self.assertTrue((root / "tools" / "freeze_sources.py").is_file())


if __name__ == "__main__":
    unittest.main()
