"""Full pictures: a PNG of what is seen, and beside it a JSON file that says how it is made of tiles.

A cell of the map is a number of a tile, 0x400 for mirrored, 0x800 for upside down, and a palette above that. In the PNG the number of a pixel is
(palette - first palette of the picture) * 16 + colour.
"""
import struct

import png
from files import read_json, write_json
from unpack import unpack

MIRRORED, UPSIDE_DOWN = 0x400, 0x800
TILE = 64  # pixels


class Stripes:
    """A picture that the original draws itself: stripes from dark in the middle to bright at both edges."""

    def __init__(self, rom):
        stripes = rom.places.OPENING["stripes"]
        address, count = stripes["blues"]
        blues = rom.read(f"{count}B", address)
        address, count = stripes["fills"]  # colour and how many half rows of a tile
        pixels = bytes(rom.byte(address + 2 * i) for i in range(count) for _ in range(rom.byte(address + 2 * i + 1) * 8))
        address, count = stripes["cells"]
        rows = rom.read(f"{count}B", address)
        self.width, self.height = 32, 2 * count
        self.tiles = [pixels[i:i + TILE] for i in range(0, len(pixels), TILE)]
        self.colours = [blue << 10 for blue in blues] + [0] * (16 - len(blues))
        self.cells = [tile for tile in rows for _ in range(self.width)] + [tile | UPSIDE_DOWN for tile in reversed(rows) for _ in range(self.width)]


class Picture:
    def __init__(self, rom, number):
        self.width, self.height, tiles, count, cells, colours = _entry(rom, number)
        self.tiles = _unpack_tiles(rom, tiles)
        self.colours = list(rom.read(f"{count}H", colours)) if count else []
        first = rom.places.FIRST_TILES.get(number, 0)
        self.cells = [cell - first for cell in rom.read(f"{self.width * self.height}H", cells)]
        if max(cell & 0x3FF for cell in self.cells) >= len(self.tiles):
            raise ValueError(f"picture {number} names tiles that it does not have")


class PackedPicture(Picture):
    """Its map is packed as well, and comes in parts of 32 x 32: above on the left and on the right, then below"""
    def __init__(self, rom, address):
        self.width, self.height, tiles, count, cells, colours = _entry_at(rom, address)
        self.tiles = _unpack_tiles(rom, tiles)
        self.colours = list(rom.read(f"{count}H", colours))
        self._read_cells(rom, cells)

    def _read_cells(self, rom, address):
        packed = unpack(rom, address)
        cells = [value[0] for value in struct.iter_unpack("<H", packed)]
        part = 32
        self.cells = [cells[(y // part * (self.width // part) + x // part) * part * part + y % part * part + x % part]
                      for y in range(self.height) for x in range(self.width)]


class FightStage(PackedPicture):
    """One of the two pictures behind a fight. Each has its own palettes, those of the far one come behind those of the near one."""
    def __init__(self, rom, stage, is_far):
        def place(table):
            return rom.word(rom.places.FIGHT_STAGES[table] + 4 * stage)

        near_palettes = rom.byte(rom.places.FIGHT_STAGES["near_palettes"] + stage)
        self.width = self.height = 64
        self.tiles = _unpack_tiles(rom, place("far_tiles" if is_far else "near_tiles"))
        self._read_cells(rom, place("far_cells" if is_far else "near_cells"))
        count = rom.byte(rom.places.FIGHT_STAGES["far_palettes"] + stage) if is_far else near_palettes
        self.colours = list(rom.read(f"{count * 16}H", place("far_colours" if is_far else "near_colours")))
        self.first_palette = 2 + (near_palettes if is_far else 0)


class StatusPicture(Picture):
    """Not packed"""
    def __init__(self, rom, tiles, cells, width, height, row, first, colours, colour_count):
        self.width, self.height = width, height
        self.colours = list(rom.read(f"{colour_count}H", colours))
        if cells is None:
            self.cells = [14 << 12 | number for number in range(width * height)]
        else:
            self.cells = [cell and cell - first for y in range(height) for cell in rom.read(f"{width}H", cells + 2 * row * y)]
        count = 1 + max(cell & 0x3FF for cell in self.cells)
        self.tiles = _tiles_in(rom.bytes(tiles, count * TILE // 2))
        if 0 in self.cells:  # an empty tile that is always there; the Korean version names it
            empty = bytes(TILE)
            if empty not in self.tiles:
                self.tiles.append(empty)
            self.cells = [cell or max(self.cells) >> 12 << 12 | self.tiles.index(empty) for cell in self.cells]


class PauseBox(Picture):
    """A frame, and words that lie in it"""
    def __init__(self, rom, lines):
        box = rom.places.PAUSE_BOX
        address, count = box["frame_tiles"]
        self.tiles = _tiles_in(rom.bytes(address, count * TILE // 2)) + _tiles_in(rom.bytes(box["word_tiles"], box["words"][0] - box["word_tiles"]))
        address, count = box["colours"]
        self.colours = list(rom.read(f"{count}H", address))
        address, self.width, rows = box["frame"]
        self.height = len(rows)
        cells = [cell for row in rows for cell in rom.read(f"{self.width}H", address + 2 * self.width * row)]
        address, width, column, first_row = box["words"]
        for row, line in enumerate(lines, first_row):
            cells[row * self.width + column:row * self.width + column + width] = rom.read(f"{width}H", address + 2 * width * line)
        self.cells = [cell - box["first_tile"] for cell in cells]


def all_pictures(rom):
    for number, name in rom.places.PICTURE_NAMES.items():
        yield number, name, Picture(rom, number)
    yield None, rom.places.OPENING["stripes"]["name"], Stripes(rom)
    for name, address in rom.places.PACKED_PICTURES.items():
        yield None, name, PackedPicture(rom, address)
    for stage in range(rom.places.FIGHT_STAGES["count"]):
        yield None, f"fights/stage-{stage}-near", FightStage(rom, stage, False)
        yield None, f"fights/stage-{stage}-far", FightStage(rom, stage, True)
    for name, where in rom.places.STATUS_PICTURES.items():
        yield None, name, StatusPicture(rom, *where)
    for name, lines in rom.places.PAUSE_LINES.items():
        yield None, name, PauseBox(rom, lines)


def _unpack_tiles(rom, address):
    return _tiles_in(unpack(rom, address))


def _tiles_in(data):
    pixels = bytes(half for byte in data for half in (byte & 15, byte >> 4))
    return [pixels[i:i + TILE] for i in range(0, len(pixels), TILE)]


def _entry(rom, number):
    return _entry_at(rom, rom.word(rom.places.PICTURES + 4 * number))


def _entry_at(rom, address):
    width, height, tiles, colours, _, count, cells = rom.read("HH4xI4xIHHI", address)
    return width, height, tiles, count, cells, colours


def _turned(tile, cell):
    """The pixels of a tile as a cell of the map shows it, or back again"""
    rows = [tile[i:i + 8] for i in range(0, TILE, 8)]
    if cell & UPSIDE_DOWN:
        rows.reverse()
    if cell & MIRRORED:
        rows = [row[::-1] for row in rows]
    return b"".join(rows)


def _sheet(tiles, width):
    """The pixels of tiles that stand side by side, `width` in a row"""
    return b"".join(tile[y * 8:y * 8 + 8] for row in range(0, len(tiles), width) for y in range(8) for tile in tiles[row:row + width])


def _tiles_of(pixels, width):
    """The other way round; `width` in pixels"""
    return [b"".join(pixels[at + y * width:at + y * width + 8] for y in range(8))
            for top in range(0, len(pixels), width * 8) for at in range(top, top + width, 8)]


def _colours_to_look_at(rom, number, picture, first):
    """A few pictures bring no colours: the game shows them with those of another one. The PNG gets them, so that it can be looked at."""
    return picture.colours or Picture(rom, rom.places.COLOURS_FROM[number]).colours[first * 16:]


def write(rom, folder):
    folder = folder / "pictures"
    for number, name, picture in all_pictures(rom):
        first = getattr(picture, "first_palette", rom.places.FIRST_PALETTES.get(number, min(cell >> 12 for cell in picture.cells)))
        colours = _colours_to_look_at(rom, number, picture, first)
        shown = [bytes(pixel + (((cell >> 12) - first) << 4) for pixel in _turned(picture.tiles[cell & 0x3FF], cell)) for cell in picture.cells]
        png.write(folder / f"{name}.png", picture.width * 8, _sheet(shown, picture.width), colours)

        def text(cell):
            return str(cell & 0x3FF) + "h" * bool(cell & MIRRORED) + "v" * bool(cell & UPSIDE_DOWN)

        layout = {
            "first_palette": first,
            "colours": len(picture.colours),  # many programs fill the palette of a PNG up to 256
            "tiles": [" ".join(map(text, picture.cells[i:i + picture.width])) for i in range(0, len(picture.cells), picture.width)],
        }
        unused = sorted(set(range(len(picture.tiles))) - {cell & 0x3FF for cell in picture.cells})
        if unused:
            layout["unused"] = unused  # tiles that are there but not shown, in NAME.unused.png one after the other
            png.write(folder / f"{name}.unused.png", len(unused) * 8, _sheet([picture.tiles[i] for i in unused], len(unused)), colours[:16])
        write_json(folder / f"{name}.json", layout)
    return f"{len(rom.places.PICTURE_NAMES) + len(rom.places.PACKED_PICTURES) + len(rom.places.STATUS_PICTURES) + 2 * rom.places.FIGHT_STAGES['count'] + len(rom.places.PAUSE_LINES) + 1} pictures"


def check(rom, folder):
    folder = folder / "pictures"
    for number, name, picture in all_pictures(rom):
        layout = read_json(folder / f"{name}.json")
        width, pixels, colours = png.read(folder / f"{name}.png")
        assert width == picture.width * 8 and colours[:layout["colours"]] == picture.colours, name
        tiles, cells = {}, []
        for seen, cell in zip(_tiles_of(pixels, width), " ".join(layout["tiles"]).split(), strict=True):
            turns = MIRRORED * ("h" in cell) | UPSIDE_DOWN * ("v" in cell)
            tile = int(cell.rstrip("hv"))
            cells.append(tile | turns | (layout["first_palette"] + (seen[0] >> 4)) << 12)
            tiles[tile] = _turned(bytes(pixel & 15 for pixel in seen), turns)
        if "unused" in layout:
            width, pixels, _ = png.read(folder / f"{name}.unused.png")
            tiles.update(zip(layout["unused"], _tiles_of(pixels, width), strict=True))
        assert cells == picture.cells, name
        assert [tiles[i] for i in range(len(tiles))] == picture.tiles, name
