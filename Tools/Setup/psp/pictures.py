"""What the menu of the PSP shows, made from the converted pictures of the game: the hero with the title as the icon, the map of the world behind it."""
import struct
import zlib

from work import parts

ICON_SIZE = (144, 80)
SCREEN = (480, 272)
HERO, TITLE = "028", "000"
HERO_FROM, HERO_WIDTH = 8, 173  # this part of the picture has the shape of the icon
TITLE_ROOM = (104, 34)  # below the eyes
MAP_TOP = 24  # the map is higher than the screen


class Image:
    """Rows of (red, green, blue, how much is seen of it), each from 0 to 1 and the colours already weakened by the last"""

    def __init__(self, rows):
        self.rows = rows
        self.width, self.height = len(rows[0]), len(rows)

    def part(self, x, y, width, height):
        return Image([row[x:x + width] for row in self.rows[y:y + height]])

    def resized(self, width, height):
        """Every new pixel is the mean of what lies under it"""
        across = Image([_mean(row, width) for row in self.rows])
        columns = [_mean(column, height) for column in zip(*across.rows)]
        return Image([list(row) for row in zip(*columns)])

    def put(self, other, x, y):
        for row, over in zip(self.rows[y:], other.rows):
            for i, (red, green, blue, seen) in enumerate(over, x):
                row[i] = tuple(new + old * (1 - seen) for new, old in zip((red, green, blue, seen), row[i]))

    def png(self):
        pixels = [[bytes(round(255 * min(1, part)) for part in pixel[:3]) for pixel in row] for row in self.rows]
        colours = sorted({pixel for row in pixels for pixel in row})
        kind = 2
        if len(colours) <= 256:
            kind, number = 3, {colour: bytes([i]) for i, colour in enumerate(colours)}
            pixels = [[number[pixel] for pixel in row] for row in pixels]
        head = struct.pack(">IIBBBBB", self.width, self.height, 8, kind, 0, 0, 0)
        content = zlib.compress(b"".join(b"\0" + b"".join(row) for row in pixels), 9)
        named = [(b"IHDR", head), *([(b"PLTE", b"".join(colours))] if kind == 3 else []), (b"IDAT", content), (b"IEND", b"")]
        return b"\x89PNG\r\n\x1a\n" + b"".join(struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data)) for name, data in named)


def _mean(line, count):
    step = len(line) / count
    found = []
    for i in range(count):
        at, end = i * step, (i + 1) * step
        total = [0.0] * 4
        while at < end - 1e-9:
            here = min(int(at + 1e-9), len(line) - 1)
            part = min(here + 1, end) - at
            for channel, value in enumerate(line[here]):
                total[channel] += part * value
            at += part
        found.append(tuple(value / step for value in total))
    return found


def _read(folder, name, see_through=False):
    parts.converter()  # so that its modules are found
    import png
    width, pixels, colours = png.read(folder / "pictures" / f"{name}.png")
    shown = [(*(part / 255 for part in png.to_eight_bits(colour)), 1.0) for colour in colours]
    if see_through:
        shown[::16] = [(0.0, 0.0, 0.0, 0.0)] * len(shown[::16])  # the first of each row of sixteen
    return Image([[shown[pixel] for pixel in pixels[at:at + width]] for at in range(0, len(pixels), width)])


def _without_edge(image):
    rows = [y for y, row in enumerate(image.rows) if any(pixel[3] for pixel in row)]
    columns = [x for x, column in enumerate(zip(*image.rows)) if any(pixel[3] for pixel in column)]
    return image.part(columns[0], rows[0], columns[-1] - columns[0] + 1, rows[-1] - rows[0] + 1)


def icon(folder):
    width, height = ICON_SIZE
    image = _read(folder, HERO).part(HERO_FROM, 0, HERO_WIDTH, 96).resized(width, height)
    title = _without_edge(_read(folder, TITLE, see_through=True))
    share = min(room / size for room, size in zip(TITLE_ROOM, (title.width, title.height)))
    title = title.resized(round(title.width * share), round(title.height * share))
    image.put(title, (width - title.width) // 2, height - title.height - 1)
    return image.png()


def background(folder):
    """The game keeps the upper and the lower half of the map in two pictures"""
    upper, lower = _read(folder, "world-map/land"), _read(folder, "world-map/middle")
    half = upper.height // 2
    return Image(upper.rows[:half] + lower.rows[half:]).part(0, MAP_TOP, *SCREEN).png()
