"""Figures: sheets of drawings as PNG, and beside each a JSON file with the frames that are put together from them and the animations.

A drawing is a row of tiles that an animation loads at once. In the sheet it stands as its first frame shows it. "drawings" says which rectangles of the sheet
it consists of and which of its tiles is the first in each: [x, y, width, height, tile].

"frames": size, the point that is put at the figure's place ("middle"), and the pieces: [x, y, width, height, tile], and where needed the palette behind the
figure's own and "h" (mirrored) or "v" (upside down).

"animations": by number, each has several variants. The steps of a variant:
    ["draw", drawing]         loads its tiles
    ["colours", row]          loads a row of colours.json, or ["colours", row, palettes further on]
    ["box", kind, left, top, right, bottom]    where the figure hits or can be hit
    ["show", frame, time]     time in 1/60 seconds; frame null: nothing
    ["repeat", step]          goes on from the step with this number (the first one is 0)
    ["end"]

A language has a folder like that for the sheets with something of its own, "animations" and "colours" there go on from those of all languages.
"""
import itertools

import png
from files import read_json, write_json

SIZES = {(shape, size): one for shape, sizes in enumerate((
    ((8, 8), (16, 16), (32, 32), (64, 64)),
    ((16, 8), (32, 8), (32, 16), (64, 32)),
    ((8, 16), (8, 32), (16, 32), (32, 64)),
)) for size, one in enumerate(sizes)}
SHEET_WIDTH = 512
TILE_BYTES = 32
NOTHING = 0xFFFFFFFF
VIEW_ROWS = 16  # of colours, more do not fit into a PNG


def _signed(value, bits):
    return value - (1 << bits) if value >> (bits - 1) else value


class Sheet:
    """All that shares one list of frames"""

    def __init__(self, sprites, animations):
        """`animations`: for each the number in this ROM and its name everywhere"""
        self.rom = sprites.rom
        self.sprites = sprites
        self.runs = {}  # (first tile, how many): number of the drawing
        self.shown = {}  # drawing: first frame that shows it, row of colours
        self.animations = {number: [self._variant(at) for at in sprites.variants(here)] for here, number in animations}
        count = 1 + max((step[1] for variants in self.animations.values() for steps in variants for step in steps
                         if step[0] == "show" and step[1] is not None), default=-1)
        first, _ = animations[0]
        self.frames = [self._frame(sprites.frames[first], sprites.pieces[first], number) for number in range(count)]

    def _variant(self, start):
        steps, places_of_steps = [], {}
        at, drawing, colours = start, None, 0
        while True:
            places_of_steps[at] = len(steps)
            command, first, second = self.rom.read("iii", at)
            if command >= 0:
                frame = first & 0xFFFFFFFF
                steps.append(["show", None if frame == NOTHING else frame, command])
                if frame != NOTHING and drawing is not None:
                    self.shown.setdefault(drawing, (frame, colours))
                at += 8
            elif command == -1:
                drawing = self.runs.setdefault((first, second), len(self.runs))
                steps.append(["draw", drawing])
                at += 12
            elif command == -2:
                if second & 0xFFFF != 16 or second >> 16 & 15:
                    raise ValueError("a part of a palette")
                colours = self.sprites.row(first)
                steps.append(["colours", colours, *([second >> 20] if second >> 20 else [])])
                at += 12
            elif command == -3:
                return [*steps, ["repeat", places_of_steps[at - 4 * first]]]
            elif command == -4:
                return [*steps, ["end"]]
            elif command == -6:
                steps.append(["box", first, *(_signed(second >> 8 * i & 255, 8) for i in range(4))])
                at += 12
            else:
                raise ValueError(f"unknown command {command} in an animation")

    def _frame(self, frames, pieces, number):
        first, count, width, height, x, y = self.rom.read("HHHHhh", frames + 12 * number)
        frame = {"size": [width, height], "middle": [x, y]}
        if first & 0x4000:
            frame["mirrored"] = True
        if first & 0x8000:
            frame["upside_down"] = True
        frame["pieces"] = [self._piece(pieces + 6 * ((first & 0x3FFF) + i)) for i in range(count)]
        return frame

    def _piece(self, at):
        row, column, tile = self.rom.read("HHH", at)
        if row & 0x3F00 or column & 0x0E00 or tile & 0x0C00:
            raise ValueError("a piece of a frame with something unknown")
        turns = "h" * bool(column & 0x1000) + "v" * bool(column & 0x2000)
        palette = tile >> 12
        return [_signed(column & 511, 9), _signed(row & 255, 8), *SIZES[row >> 14, column >> 14], tile & 0x3FF, *([palette, turns] if palette or turns else [])]

    def tiles(self, run):
        """Each as 64 pixels"""
        data = self.sprites.tiles_at(run)
        pixels = bytes(half for byte in data for half in (byte & 15, byte >> 4))
        return [pixels[i:i + 64] for i in range(0, len(pixels), 64)]

    def rectangles(self, drawing, count):
        """Where the parts of a drawing stand, from its upper left corner: as in the frame, as far as nothing covers anything else"""
        left = set(range(count))
        result = []
        frame = self.frames[self.shown[drawing][0]]["pieces"] if drawing in self.shown else []
        for x, y, width, height, tile, *_ in frame:
            its_tiles = set(range(tile, tile + width * height // 64))
            if its_tiles <= left and not any(x < a + w and a < x + width and y < b + h and b < y + height for a, b, w, h, _ in result):
                left -= its_tiles
                result.append([x, y, width, height, tile])
        x0 = min((one[0] for one in result), default=0)
        y0 = min((one[1] for one in result), default=0)
        result = [[x - x0, y - y0, *rest] for x, y, *rest in result]
        # The others below, side by side
        y = max((one[1] + one[3] for one in result), default=0)
        for _, row in itertools.groupby(enumerate(sorted(left)), lambda one: one[1] - one[0]):
            numbers = [number for _, number in row]
            for i in range(0, len(numbers), 8):
                part = numbers[i:i + 8]
                result.append([0, y, 8 * len(part), 8, part[0]])
                y += 8
        return result

    def layout(self):
        """The rectangles of all drawings in the sheet, and its height"""
        result = []
        x = y = highest = 0
        for run, drawing in self.runs.items():
            parts = self.rectangles(drawing, run[1])
            width = max(one[0] + one[2] for one in parts)
            height = max(one[1] + one[3] for one in parts)
            if x + width > SHEET_WIDTH:
                x, y, highest = 0, y + highest + 1, 0
            result.append([[x + a, y + b, *rest] for a, b, *rest in parts])
            x += width + 1
            highest = max(highest, height)
        return result, y + highest

    def meaning(self, number):
        """What the variants of an animation show, whatever the numbers of drawings, frames and rows of colours"""
        runs = list(self.runs)

        def of(step):
            if step[0] == "draw":
                return "draw", self.sprites.tiles_at(runs[step[1]])
            if step[0] == "show" and step[1] is not None:
                return "show", self.frames[step[1]], step[2]
            if step[0] == "colours":
                return "colours", self.sprites.rows[step[1]], *step[2:]
            return step

        return [[of(step) for step in steps] for steps in self.animations[number]]

    def view_rows(self):
        """The rows of colours for the PNG: only to look at, the program takes them from colours.json"""
        rows = dict.fromkeys(colours for _, colours in self.shown.values())
        return list(rows)[:VIEW_ROWS] or [0]


class Sprites:
    def __init__(self, rom, all_rows=()):
        """`all_rows`: colours that are there already. Rows that are among them get their numbers, new ones come behind them"""
        self.rom = rom
        scripts, frames, pieces, self.colour_rows, self.tiles, _ = rom.read("6I", rom.places.SPRITES)
        count = rom.places.ANIMATION_COUNT
        self.frames = rom.read(f"{count}I", frames)
        self.pieces = rom.read(f"{count}I", pieces)
        self._variants = rom.read(f"{count}I", scripts)
        self._variants_end = [*self._variants[1:], scripts]
        rows = [list(rom.read("16H", self.colour_rows + 32 * i)) for i in range((self.tiles - self.colour_rows) // 32)]
        self.rows = [*all_rows, *(row for row in rows if row not in all_rows)] if all_rows else rows
        self._row_numbers = [self.rows.index(row) for row in rows] if all_rows else range(len(rows))
        self.sheets = {}
        sharing = {}
        for here, number in rom.places.ANIMATIONS:
            sharing.setdefault(self.frames[here], []).append((here, number))
        for animations in sharing.values():
            self.sheets[f"{animations[0][1]:03}"] = Sheet(self, animations)

    def row(self, number):
        return self._row_numbers[number]

    def tiles_at(self, run):
        first, count = run
        return self.rom.bytes(self.tiles + first * TILE_BYTES, count * TILE_BYTES)

    def meanings(self):
        return {number: sheet.meaning(number) for sheet in self.sheets.values() for number in sheet.animations}

    def variants(self, number):
        """The addresses of its scripts. The last list may be followed by something else."""
        start, end = self._variants[number], self._variants_end[number]
        all_of_them = itertools.takewhile(lambda address: address >> 24 == 8, self.rom.read(f"{(end - start) // 4}I", start))
        return self.rom.places.ANIMATIONS.variants(number, list(all_of_them))


def _colour_text(rows):
    return [["#%02x%02x%02x" % png.to_eight_bits(colour) for colour in row] for row in rows]


def _tile_places(parts):
    """Number and upper left corner of every tile in a drawing's rectangles"""
    for x, y, width, height, tile in parts:
        for row, column in itertools.product(range(0, height, 8), range(0, width, 8)):
            yield tile, x + column, y + row
            tile += 1


def _write(sprites, folder):
    write_json(folder / "colours.json", _colour_text(sprites.rows))
    write_json(folder / "animations.json", {str(number): name for name, sheet in sprites.sheets.items() for number in sheet.animations})
    for name, sheet in sprites.sheets.items():
        drawings, height = sheet.layout()
        rows = sheet.view_rows()
        pixels = bytearray(SHEET_WIDTH * height)
        for run, drawing in sheet.runs.items():
            tiles = sheet.tiles(run)
            colours = sheet.shown.get(drawing, (0, rows[0]))[1]
            add = (rows.index(colours) if colours in rows else 0) << 4
            for tile, x, y in _tile_places(drawings[drawing]):
                for line in range(8):
                    at = (y + line) * SHEET_WIDTH + x
                    pixels[at:at + 8] = bytes(pixel + add if pixel else 0 for pixel in tiles[tile][line * 8:line * 8 + 8])
        png.write(folder / f"{name}.png", SHEET_WIDTH, bytes(pixels), [colour for row in rows for colour in sprites.rows[row]], see_through=0)
        write_json(folder / f"{name}.json", {"drawings": drawings, "frames": sheet.frames, "animations": sheet.animations})
    return f"{len(sprites.sheets)} sheets of sprites, {sum(len(sheet.runs) for sheet in sprites.sheets.values())} drawings"


def _check(sprites, folder):
    assert read_json(folder / "colours.json") == _colour_text(sprites.rows)
    for name, sheet in sprites.sheets.items():
        width, pixels, _ = png.read(folder / f"{name}.png")
        file = read_json(folder / f"{name}.json")
        assert file["frames"] == sheet.frames, name
        assert file["animations"] == {str(number): variants for number, variants in sheet.animations.items()}, name
        for run, drawing in sheet.runs.items():
            back = {}
            for tile, x, y in _tile_places(file["drawings"][drawing]):
                back[tile] = b"".join(bytes(pixel & 15 for pixel in pixels[at:at + 8]) for at in range(y * width + x, (y + 8) * width + x, width))
            assert [back[i] for i in range(len(back))] == sheet.tiles(run), name


def write(rom, folder):
    return _write(Sprites(rom), folder / "sprites")


def check(rom, folder):
    _check(Sprites(rom), folder / "sprites")


def _of_language(rom, base):
    """Only the sheets where this ROM shows something else than `base`, the ROM that all languages share. Each has the language in its name."""
    all_sprites = Sprites(base)
    sprites = Sprites(rom, all_sprites.rows)
    known = all_sprites.meanings()
    sprites.sheets = {f"{name}-{rom.language}": sheet for name, sheet in sprites.sheets.items() if any(sheet.meaning(number) != known.get(number) for number in sheet.animations)}
    return sprites


def write_language(rom, base, folder):
    sprites = _of_language(rom, base)
    told = _write(sprites, folder / "sprites")
    _check(sprites, folder / "sprites")
    return told
