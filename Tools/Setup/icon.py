"""Draws the program's icon, an arrow into a tray, and writes it as the systems want it: both kinds of file may hold a PNG."""
import struct
import zlib

SIZE = 256
FINER = 3  # so many samples in each direction, for smooth edges
BACK = (31, 111, 99)
FRONT = (246, 246, 244)


def _in_round_box(x, y, left, top, right, bottom, radius):
    near_x = min(max(x, left + radius), right - radius)
    near_y = min(max(y, top + radius), bottom - radius)
    return left <= x <= right and top <= y <= bottom and (x - near_x) ** 2 + (y - near_y) ** 2 <= radius ** 2


def _in_drawing(x, y):
    shaft = 116 <= x <= 140 and 58 <= y <= 122
    point = 112 <= y <= 158 and abs(x - 128) <= 158 - y
    tray = _in_round_box(x, y, 62, 134, 194, 200, 14) and not (84 <= x <= 172 and y <= 178)
    return shaft or point or tray


def _pixel(x, y):
    seen = drawn = 0
    for i in range(FINER * FINER):
        at = x + (i % FINER + 0.5) / FINER, y + (i // FINER + 0.5) / FINER
        if _in_round_box(*at, 22, 22, 234, 234, 48):
            seen += 1
            drawn += _in_drawing(*at)
    share = drawn / seen if seen else 0
    colour = (round(back + (front - back) * share) for back, front in zip(BACK, FRONT))
    return bytes((*colour, 255 * seen // (FINER * FINER)))


def png_of(pixel):
    """`pixel` gives the four bytes of the place x, y"""
    def part(name, data):
        return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data))

    rows = b"".join(b"\0" + b"".join(pixel(x, y) for x in range(SIZE)) for y in range(SIZE))
    head = struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + part(b"IHDR", head) + part(b"IDAT", zlib.compress(rows, 9)) + part(b"IEND", b"")


def icns_of(png):
    """For macOS"""
    return b"icns" + struct.pack(">I", len(png) + 16) + b"ic08" + struct.pack(">I", len(png) + 8) + png


def ico_of(png):
    """For Windows, with one picture; 0 stands for 256 pixels"""
    return struct.pack("<HHHBBBBHHII", 0, 1, 1, 0, 0, 0, 0, 1, 32, len(png), 22) + png


def write_icons(folder, name="setup", pixel=_pixel):
    """NAME.icns for macOS, .ico for Windows, .png for a window on Windows and Linux"""
    png = png_of(pixel)
    folder.mkdir(parents=True, exist_ok=True)
    (folder / f"{name}.png").write_bytes(png)
    (folder / f"{name}.icns").write_bytes(icns_of(png))
    (folder / f"{name}.ico").write_bytes(ico_of(png))
