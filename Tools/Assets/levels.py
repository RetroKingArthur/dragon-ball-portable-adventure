"""The levels: maps of blocks, with the tiles that they are made of, and the far backgrounds.

levels/levels.json         for each level its map, its background and which of their colours it uses
levels/shapes.json         what the ground can be like in a field of 8 x 8 pixels: what it is (the name is not known for all, so it is the original's number),
                           and in each of its eight lines the pixels that are solid ("#")
levels/maps/NNN.json, levels/backs/NN.json      which block is where, and the names of what they are made of
levels/blocks/NAME.json    blocks of 4 x 4 cells for the pictures, and with "ground-" those of the ground: 4 x 4 numbers of shapes
levels/tiles/NAME.K.png    their tiles in three parts, sixteen in a row
levels/maps/NNN.json also has the `things` that stand in the level.
levels/moving/NAME.png     tiles that move: one picture below the other. A few levels name none (null), where the original has forgotten the address

A cell of a picture is written like that of a full picture (pictures.py): number of the tile, "h" and "v" for mirrored and upside down, and "/" with the
palette. A map with "one_picture" has no blocks: its cells stand there line by line.
The highest bit of a colour, which the GBA does not look at, is set for many colours in the ROM. It is not in the files.
Some maps name a block 65535. The original takes for it what lies far behind the blocks, and so does "stray" in the file with the blocks.
"""
import png
from files import read_json, write_json
from unpack import unpack

SIDE = 4  # cells of a block, in each direction
CELLS = SIDE * SIDE
MIRRORED, UPSIDE_DOWN = 0x400, 0x800
MAP_IS_PICTURE, BACK_IS_PICTURE = 0x20000, 0x40000
STRAY = 65535
PART = 8192  # bytes of a part of the tiles
SHEET = 16  # tiles in a row


def _cell(cell):
    return f"{cell & 0x3FF}{'h' * bool(cell & MIRRORED)}{'v' * bool(cell & UPSIDE_DOWN)}/{cell >> 12}"


def _number(text):
    tile, palette = text.split("/")
    return int(tile.rstrip("hv")) | MIRRORED * ("h" in tile) | UPSIDE_DOWN * ("v" in tile) | int(palette) << 12


def _cells(rom, address, count):
    return list(rom.read(f"{count}H", address)) if address else []


class Shared:
    """What several maps use together, by address. The first round finds out how much of it they name, in the second it is complete."""

    def __init__(self):
        self.names, self.sizes, self.pictures = {}, {}, set()

    def name(self, kind, address):
        if not address:
            return None
        known = self.names.setdefault(kind, {})
        return known.setdefault(address, f"{kind}-{len(known):02}")

    def blocks(self, kind, address, fields):
        name = self.name(kind, address)
        if name:
            self.sizes[name] = max([self.sizes.get(name, 0)] + [field + 1 for field in fields if field != STRAY])
        return name

    def picture(self, kind, address, cells):
        name = self.name(kind, address)
        if name:
            self.pictures.add(name)
            self.sizes[name] = max(self.sizes.get(name, 0), cells)
        return name

    def all_blocks(self, rom):
        for kind, form in (("blocks", "H"), ("ground", "B")):
            for address, name in self.names.get(kind, {}).items():
                unit = 2 if form == "H" else 1
                if name in self.pictures:
                    yield name, {"cells": list(rom.read(f"{self.sizes[name]}{form}", address))}
                else:
                    yield name, {"cells": list(rom.read(f"{self.sizes[name] * CELLS}{form}", address)),
                                 "stray": list(rom.read(f"{CELLS}{form}", address + STRAY * CELLS * unit))}

    def all_tiles(self, rom):
        for address, name in self.names["tiles"].items():
            yield name, [unpack(rom, part) for part in rom.read("3I", address + 4)]

    def all_moving(self, rom):
        for address, name in self.names["moving"].items():
            yield name, *_moving(rom, address)


def _tiles(rom, shared, address):
    return {"tiles": shared.name("tiles", address), "moving": [shared.name("moving", one) for one in rom.read(f"{rom.word(address)}I", address + 16)]}


def _seen(colours):
    return [colour & 0x7FFF for colour in colours]


def _colours(rom, address, count):
    cycles, colours = rom.read("2I", address)
    return {"colours": _seen(rom.read(f"{count}H", colours)), "cycles": [_cycle(rom, one) for one in rom.read(f"{cycles}I", address + 8)]}


def _cycle(rom, address):
    """Colours that change: from which one on, and what comes after how many steps"""
    first, count, rows = rom.read("3B", address)
    values = [rom.read(f"{count + 1}H", address + 4 + row * 2 * (count + 1)) for row in range(rows)]
    return {"first": first, "steps": [row[0] for row in values], "colours": [_seen(row[1:]) for row in values]}


def _moving(rom, address):
    to, count, frames = rom.read("H2B", address)
    size = count * 32
    pictures = [address + 4 + frame * (size + 4) for frame in range(frames)]
    return {"to": to, "tiles": count, "steps": [rom.read("H", at)[0] for at in pictures]}, [rom.bytes(at + 4, size) for at in pictures]


def _changes(rom, address):
    if not address:
        return []
    count, items = rom.read("2I", address)
    return [list(rom.read("4H", items + i * 8)) for i in range(count)]


def _counts(entries, first, second):
    """How many sets of colours each map has: as many as the levels use"""
    return {number: max(entry[second] for entry in entries if entry[first] == number) + 1 for number in {entry[first] for entry in entries}}


def _entries(rom):
    address, count = rom.places.LEVELS["entries"]
    return [rom.read("4B", address + 4 * i) for i in range(count)]


THING = ("id", "kind", "list", "variant", "level", "colour", "x", "y", "start_x", "area", "flags", "extra")


def _things(rom, count, address, finds):
    """What stands in the level. `list`: how long the game remembers that it was made. `extra` means something else for each kind."""
    things = []
    for at in range(address, address + 40 * count, 40):
        number, kind, kept, variant, level, colour, x, y, start_x, *area, flags = rom.read("BxHb3B2ih2x2h2HI", at)
        thing = dict(zip(THING, (number, kind, kept, variant, level, colour, x, y, start_x, area, flags, list(rom.bytes(at + 32, 8)))))
        if at in finds:
            thing["find"] = finds[at]
        things.append(thing)
    return things


def _finds(rom):
    address, count = rom.places.LEVELS["finds"]
    return {level + 40 * index: number for number, level, index in (rom.read("B3xIB3x", address + 12 * i) for i in range(count))}


def read_map(rom, shared, number, sets):
    head = rom.word(rom.places.LEVELS["maps"][0] + 4 * number)
    flags, _, ground_blocks, middle_blocks, front_blocks, middle, ground, front, height, width, speed_y, speed_x, changes, tiles = rom.read("8I4H2I", head)
    fields = width * height
    changes = _changes(rom, changes)
    result = {"width": width, "height": height, "flags": flags, "back_speed": [speed_x, speed_y], "one_picture": bool(flags & MAP_IS_PICTURE)}
    result["middle"], result["front"], result["ground"] = _cells(rom, middle, fields), _cells(rom, front, fields), _cells(rom, ground, fields)
    if flags & MAP_IS_PICTURE:
        result["middle_blocks"], result["front_blocks"] = (shared.picture("blocks", blocks, fields * CELLS) for blocks in (middle_blocks, front_blocks))
    else:
        result["middle_blocks"] = shared.blocks("blocks", middle_blocks, result["middle"] + [change[2] for change in changes])
        result["front_blocks"] = shared.blocks("blocks", front_blocks, result["front"])
    result["ground_blocks"] = shared.blocks("ground", ground_blocks, result["ground"] + [change[3] for change in changes])
    result["changes"] = changes
    result["things"] = _things(rom, *rom.read("2I", head + 0x30), _finds(rom))
    result.update(_tiles(rom, shared, tiles))
    row = rom.word(rom.places.LEVELS["map_colours"] + 4 * number)
    result["colours"] = [_colours(rom, rom.word(row + 4 * i), 112) for i in range(sets)]
    return result


def read_back(rom, shared, number, sets):
    head = rom.word(rom.places.LEVELS["backs"][0] + 4 * number)
    flags, _, blocks, fields, height, width, tiles = rom.read("4I2HI", head)
    result = {"width": width, "height": height, "flags": flags, "one_picture": bool(flags & BACK_IS_PICTURE), "fields": _cells(rom, fields, width * height)}
    if flags & BACK_IS_PICTURE:
        result["blocks"] = shared.picture("blocks", blocks, width * height * CELLS)
    else:
        result["blocks"] = shared.blocks("blocks", blocks, result["fields"])
    result.update(_tiles(rom, shared, tiles))
    row = rom.word(rom.places.LEVELS["back_colours"] + 4 * number)
    result["colours"] = [_colours(rom, rom.word(row + 4 * i), 96) for i in range(sets)]
    return result


def _pixels(tiles):
    return bytes(half for byte in tiles for half in (byte & 15, byte >> 4))


def _bytes(pixels):
    return bytes(pixels[i] | pixels[i + 1] << 4 for i in range(0, len(pixels), 2))


def _write_tiles(path, tiles, colours):
    pixels = _pixels(tiles)
    rows = [pixels[tile * 64 + y * 8:tile * 64 + y * 8 + 8] for row in range(0, len(tiles) // 32, SHEET) for y in range(8) for tile in range(row, row + SHEET)]
    png.write(path, SHEET * 8, b"".join(rows), colours)


def _read_tiles(path):
    width, pixels, _ = png.read(path)
    return _bytes(b"".join(pixels[top + tile * 8 + y * width:top + tile * 8 + y * width + 8]
                           for top in range(0, len(pixels), width * 8) for tile in range(SHEET) for y in range(8)))


def _colour_text(colour):
    return "#%02x%02x%02x" % png.to_eight_bits(colour)


def _colour_number(text):
    return png.to_fifteen_bits(*bytes.fromhex(text[1:]))


def _with_colours(value, change):
    return {**value, "colours": [{"colours": list(map(change, one["colours"])),
                                  "cycles": [{**cycle, "colours": [list(map(change, row)) for row in cycle["colours"]]} for cycle in one["cycles"]]}
                                 for one in value["colours"]]}


def _all(rom):
    entries, shared = _entries(rom), Shared()
    maps = {f"maps/{number:03}": read_map(rom, shared, number, sets) for number, sets in sorted(_counts(entries, 0, 1).items())}
    backs = {f"backs/{number:02}": read_back(rom, shared, number, sets) for number, sets in sorted(_counts(entries, 2, 3).items())}
    return maps | backs, shared


def _shapes(rom):
    address, count = rom.places.LEVELS["shapes"]
    kinds = [rom.read("2B", address + 4 * i) for i in range(count)]
    return [{"kind": kind, "solid": ["".join(".#"[line >> x & 1] for x in range(8)) for line in rom.bytes(rom.places.LEVELS["shape_rows"] + 8 * rows, 8)]} for kind, rows in kinds]


def _levels(rom):
    return [dict(zip(("map", "map_colours", "back", "back_colours"), entry)) for entry in _entries(rom)]


def _block_text(name, blocks):
    if name.startswith("ground"):
        return {key: [cells[i:i + CELLS] for i in range(0, len(cells), CELLS)] for key, cells in blocks.items()}
    return {key: [" ".join(map(_cell, cells[i:i + CELLS])) for i in range(0, len(cells), CELLS)] for key, cells in blocks.items()}


def _block_numbers(name, blocks):
    if name.startswith("ground"):
        return {key: sum(rows, []) for key, rows in blocks.items()}
    return {key: [_number(cell) for row in rows for cell in row.split()] for key, rows in blocks.items()}


def write(rom, folder):
    folder = folder / "levels"
    write_json(folder / "levels.json", _levels(rom))
    write_json(folder / "shapes.json", _shapes(rom))
    every, shared = _all(rom)
    seen_with = {}  # some colours, so that the tiles can be looked at
    for name, value in every.items():
        write_json(folder / f"{name}.json", _with_colours(value, _colour_text))
        for one in [value["tiles"], *value["moving"]]:
            seen_with.setdefault(one, value["colours"][0]["colours"][:16])
    for name, blocks in shared.all_blocks(rom):
        write_json(folder / "blocks" / f"{name}.json", _block_text(name, blocks))
    for name, parts in shared.all_tiles(rom):
        for i, part in enumerate(parts):
            _write_tiles(folder / "tiles" / f"{name}.{i + 1}.png", part, seen_with[name])
    for name, about, pictures in shared.all_moving(rom):
        rows = [_pixels(picture)[tile * 64 + y * 8:tile * 64 + y * 8 + 8] for picture in pictures for y in range(8) for tile in range(about["tiles"])]
        png.write(folder / "moving" / f"{name}.png", about["tiles"] * 8, b"".join(rows), seen_with[name])
        write_json(folder / "moving" / f"{name}.json", about)
    return f"{len(every)} maps and backgrounds of the levels"


def check(rom, folder):
    folder = folder / "levels"
    assert read_json(folder / "levels.json") == _levels(rom)
    assert read_json(folder / "shapes.json") == _shapes(rom)
    every, shared = _all(rom)
    for name, value in every.items():
        assert _with_colours(read_json(folder / f"{name}.json"), _colour_number) == value, name
    for name, blocks in shared.all_blocks(rom):
        assert _block_numbers(name, read_json(folder / "blocks" / f"{name}.json")) == blocks, name
    for name, parts in shared.all_tiles(rom):
        for i, part in enumerate(parts):
            assert len(part) == PART and _read_tiles(folder / "tiles" / f"{name}.{i + 1}.png") == part, name
    for name, about, pictures in shared.all_moving(rom):
        assert read_json(folder / "moving" / f"{name}.json") == about, name
        width, pixels, _ = png.read(folder / "moving" / f"{name}.png")
        size = about["tiles"] * 64
        seen = [_bytes(b"".join(pixels[at + tile * 8 + y * width:at + tile * 8 + y * width + 8] for tile in range(about["tiles"]) for y in range(8)))
                for at in range(0, len(pixels), size)]
        assert seen == pictures, name
