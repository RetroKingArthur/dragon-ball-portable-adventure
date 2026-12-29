"""PNG files with a palette, written and read with Python's own library."""
import struct
import zlib


def _part(name, data):
    return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data))


def to_eight_bits(colour):
    """Red, green, blue of a colour of the GBA"""
    return tuple((part << 3 | part >> 2) for part in (colour & 31, colour >> 5 & 31, colour >> 10 & 31))


def to_fifteen_bits(red, green, blue):
    return red >> 3 | blue >> 3 << 10 | green >> 3 << 5


def write(path, width, pixels, colours, see_through=None):
    """`pixels`: a number of a colour each; `colours`: up to 256, as the GBA has them; `see_through`: a colour that programs shall not show"""
    height = len(pixels) // width
    rows = b"".join(b"\0" + bytes(pixels[y * width:(y + 1) * width]) for y in range(height))
    palette = b"".join(bytes(to_eight_bits(colour)) for colour in colours)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + _part(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 3, 0, 0, 0)) + _part(b"PLTE", palette)
                     + (b"" if see_through is None else _part(b"tRNS", b"\xff" * see_through + b"\0"))
                     + _part(b"IDAT", zlib.compress(rows, 9)) + _part(b"IEND", b""))


def read(path):
    """Width, pixels, colours. Only for files that `write` has made."""
    data = path.read_bytes()
    at = 8
    packed = b""
    width = colours = None
    while at < len(data):
        size, name = struct.unpack_from(">I4s", data, at)
        part = data[at + 8:at + 8 + size]
        at += 12 + size
        if name == b"IHDR":
            width = struct.unpack_from(">I", part)[0]
        elif name == b"PLTE":
            colours = [to_fifteen_bits(*part[i:i + 3]) for i in range(0, len(part), 3)]
        elif name == b"IDAT":
            packed += part
    rows = zlib.decompress(packed)
    return width, b"".join(rows[y + 1:y + 1 + width] for y in range(0, len(rows), width + 1)), colours
