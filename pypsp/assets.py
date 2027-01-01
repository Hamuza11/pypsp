"""Host-side asset conversion for the PSP runtime.

The PSP receives raw RGBA images and 44.1 kHz signed 16-bit PCM.  PNG decoding
is implemented with the standard library for common non-interlaced images;
Pillow is used as an optional fallback for other image formats.
"""
from __future__ import annotations

import array
import shutil
import struct
import subprocess
import sys
import wave
import zlib
from pathlib import Path
from typing import Any


class AssetError(RuntimeError):
    pass


PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
IMAGE_SUFFIXES = {".png", ".jpg", ".jpeg", ".bmp", ".gif"}
AUDIO_SUFFIXES = {".wav", ".ogg", ".mp3"}


def _paeth(a: int, b: int, c: int) -> int:
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def _decode_png(data: bytes) -> tuple[bytes, int, int]:
    if not data.startswith(PNG_SIGNATURE):
        raise AssetError("invalid PNG signature")
    offset = 8
    header = None
    palette = b""
    transparency = b""
    compressed = bytearray()
    while offset + 12 <= len(data):
        length = struct.unpack_from(">I", data, offset)[0]
        kind = data[offset + 4 : offset + 8]
        start = offset + 8
        end = start + length
        if end + 4 > len(data):
            raise AssetError("truncated PNG chunk")
        chunk = data[start:end]
        offset = end + 4
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", chunk)
        elif kind == b"PLTE":
            palette = chunk
        elif kind == b"tRNS":
            transparency = chunk
        elif kind == b"IDAT":
            compressed.extend(chunk)
        elif kind == b"IEND":
            break
    if header is None:
        raise AssetError("PNG has no IHDR")
    width, height, depth, color_type, compression, filter_method, interlace = header
    if depth != 8 or compression != 0 or filter_method != 0 or interlace != 0:
        raise AssetError("only non-interlaced 8-bit PNG images are supported without Pillow")
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(color_type)
    if channels is None:
        raise AssetError("unsupported PNG color type")
    try:
        raw = zlib.decompress(bytes(compressed))
    except zlib.error as exc:
        raise AssetError("invalid PNG compressed data") from exc
    stride = width * channels
    expected = (stride + 1) * height
    if len(raw) != expected:
        raise AssetError("unexpected PNG scanline length")
    rows = []
    previous = bytearray(stride)
    position = 0
    for _ in range(height):
        filter_type = raw[position]
        position += 1
        source = raw[position : position + stride]
        position += stride
        row = bytearray(stride)
        for index, value in enumerate(source):
            left = row[index - channels] if index >= channels else 0
            up = previous[index]
            upper_left = previous[index - channels] if index >= channels else 0
            if filter_type == 0:
                predictor = 0
            elif filter_type == 1:
                predictor = left
            elif filter_type == 2:
                predictor = up
            elif filter_type == 3:
                predictor = (left + up) // 2
            elif filter_type == 4:
                predictor = _paeth(left, up, upper_left)
            else:
                raise AssetError("unsupported PNG filter")
            row[index] = (value + predictor) & 255
        rows.append(row)
        previous = row

    rgba = bytearray(width * height * 4)
    output = 0
    for row in rows:
        for x in range(width):
            if color_type == 6:
                red, green, blue, alpha = row[x * 4 : x * 4 + 4]
            elif color_type == 2:
                red, green, blue = row[x * 3 : x * 3 + 3]
                alpha = 255
            elif color_type == 0:
                red = green = blue = row[x]
                alpha = 255
            elif color_type == 4:
                red = green = blue = row[x * 2]
                alpha = row[x * 2 + 1]
            else:
                index = row[x]
                if index * 3 + 2 >= len(palette):
                    raise AssetError("PNG palette index out of range")
                red, green, blue = palette[index * 3 : index * 3 + 3]
                alpha = transparency[index] if index < len(transparency) else 255
            rgba[output : output + 4] = bytes((red, green, blue, alpha))
            output += 4
    return bytes(rgba), width, height


def _image_with_pillow(path: Path) -> tuple[bytes, int, int]:
    try:
        from PIL import Image
    except ImportError as exc:
        raise AssetError(
            f"{path.suffix} input requires Pillow; install pypsp[images] or use PNG"
        ) from exc
    try:
        with Image.open(path) as image:
            converted = image.convert("RGBA")
            return converted.tobytes(), converted.width, converted.height
    except Exception as exc:
        raise AssetError(f"could not decode image {path}: {exc}") from exc


def decode_image(path: Path) -> tuple[bytes, int, int]:
    if path.suffix.lower() == ".png":
        try:
            return _decode_png(path.read_bytes())
        except AssetError:
            # Pillow can handle interlaced and lower-bit-depth PNGs when it is
            # installed.  If it is not, preserve the useful original error.
            try:
                from PIL import Image  # noqa: F401
            except ImportError:
                raise
            return _image_with_pillow(path)
    return _image_with_pillow(path)


def _pcm16_samples(data: bytes, sample_width: int) -> array.array:
    result = array.array("h")
    if sample_width == 2:
        result.frombytes(data)
    elif sample_width == 1:
        result.extend((value - 128) << 8 for value in data)
    elif sample_width == 4:
        for (value,) in struct.iter_unpack("<i", data):
            result.append(max(-32768, min(32767, value >> 16)))
    else:
        raise AssetError(f"unsupported WAV sample width: {sample_width}")
    if sys.byteorder != "little":
        result.byteswap()
    return result


def _resample_pcm(samples: array.array, channels: int, source_rate: int) -> bytes:
    if source_rate == 44100:
        output = array.array("h", samples)
    else:
        source_frames = len(samples) // channels
        output_frames = (source_frames * 44100) // source_rate
        output = array.array("h")
        for frame in range(output_frames):
            position = frame * source_rate / 44100
            left = min(int(position), max(0, source_frames - 1))
            right = min(left + 1, max(0, source_frames - 1))
            fraction = position - left
            for channel in range(channels):
                a = samples[left * channels + channel]
                b = samples[right * channels + channel]
                output.append(int(a + (b - a) * fraction))
    if sys.byteorder != "little":
        output.byteswap()
    return output.tobytes()


def _decode_wav(path: Path) -> tuple[bytes, int, int]:
    try:
        with wave.open(str(path), "rb") as source:
            channels = source.getnchannels()
            sample_width = source.getsampwidth()
            source_rate = source.getframerate()
            if source.getcomptype() != "NONE" or channels not in (1, 2):
                raise AssetError("only uncompressed mono/stereo WAV is supported")
            data = source.readframes(source.getnframes())
    except (wave.Error, EOFError) as exc:
        raise AssetError(f"could not decode WAV {path}: {exc}") from exc
    samples = _pcm16_samples(data, sample_width)
    return _resample_pcm(samples, channels, source_rate), 44100, channels


def _decode_with_ffmpeg(path: Path) -> tuple[bytes, int, int]:
    executable = shutil.which("ffmpeg")
    if executable is None:
        raise AssetError(
            f"{path.suffix} audio requires ffmpeg; install ffmpeg or convert to WAV"
        )
    command = [
        executable, "-v", "error", "-i", str(path), "-f", "s16le",
        "-acodec", "pcm_s16le", "-ar", "44100", "-ac", "2", "pipe:1",
    ]
    result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if result.returncode != 0:
        raise AssetError(f"ffmpeg could not decode {path}: {result.stderr.decode(errors='replace')}")
    return result.stdout, 44100, 2


def decode_audio(path: Path) -> tuple[bytes, int, int]:
    if path.suffix.lower() == ".wav":
        return _decode_wav(path)
    return _decode_with_ffmpeg(path)


def prepare_assets(project_dir: Path, build_dir: Path) -> list[dict[str, Any]]:
    assets_dir = project_dir / "assets"
    if not assets_dir.exists():
        return []
    converted_dir = build_dir / "converted-assets"
    if converted_dir.exists():
        shutil.rmtree(converted_dir)
    converted_dir.mkdir(parents=True, exist_ok=True)
    result = []
    for path in sorted(p for p in assets_dir.rglob("*") if p.is_file()):
        relative = path.relative_to(project_dir).as_posix()
        suffix = path.suffix.lower()
        if suffix in IMAGE_SUFFIXES:
            data, width, height = decode_image(path)
            kind = 1
        elif suffix in AUDIO_SUFFIXES:
            data, width, height = decode_audio(path)
            kind = 2
        else:
            data = path.read_bytes()
            width = height = -1
            kind = 0
        # Preserve the relative directory structure.  Flattening with "__"
        # can make distinct names such as a/b.png and a__b.png collide.
        converted = converted_dir / (relative + ".bin")
        converted.parent.mkdir(parents=True, exist_ok=True)
        converted.write_bytes(data)
        result.append(
            {
                "name": relative,
                "path": str(converted.resolve()),
                "kind": kind,
                "width": width,
                "height": height,
            }
        )
    return result
