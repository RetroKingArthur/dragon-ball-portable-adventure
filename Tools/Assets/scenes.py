"""The pictures of the scenes that tell the story: which one comes when, how it comes and goes, and its colours.

Times are in steps of the scene's clock (60 in a second), which waits for the reader now and then. A speed is in 1/256 of a pixel or of a
sixteenth for each step. What is read when stands in Game/Scenes, the texts themselves in texts/.
"""
from files import read_json, write_json
from tables import colours_at

WAYS = {0: "shade", 1: "mix", 2: "lines down", 3: "lines up", 4: "slide right", 5: "slide left", 6: "slide down", 7: "slide up", 255: "at once"}
KEEPS_EFFECTS = 0x80


def _signed(value):
    return value - 0x10000 if value & 0x8000 else value


def _move(kind, start, to, speed):
    if WAYS[kind] == "at once":
        return {"way": "at once"}
    return {"way": WAYS[kind], "from": _signed(start), "to": _signed(to), "speed": speed}


# Where the tiles and the map of a picture lie, by its background
BLOCKS = {0: (1, 14), 2: (2, 20), 3: (3, 28)}
COLOURS_OF_SCENE = 224
COLOURS_OF_ROW = 16


def _colours(rom, track, i):
    """A picture of the first track has all colours but those of the texts, one of the second a single row."""
    if "all_colours" in track:
        return 0, colours_at(rom, track["all_colours"], COLOURS_OF_SCENE)
    if "row" in track:
        row, place = track["row"]
        return row * COLOURS_OF_ROW, colours_at(rom, place + row * COLOURS_OF_ROW * 2, COLOURS_OF_ROW) if place else []
    row, place = rom.read("B3xI", track["colours"] + 8 * i)
    if track["in_turn"]:
        start = place if place == rom.places.SCENE_SHARED_ROW else place + row * COLOURS_OF_ROW * 2
        return row * COLOURS_OF_ROW, colours_at(rom, start, COLOURS_OF_ROW)
    colours = colours_at(rom, place, COLOURS_OF_SCENE)
    table, *others = track.get("more_colours", {}).get(i, (0,))
    for other in others:
        other, too_far = other if isinstance(other, tuple) else (other, 0)
        row, place = rom.read("B3xI", table + 8 * other)
        colours[row * COLOURS_OF_ROW:(row + 1) * COLOURS_OF_ROW] = colours_at(rom, place + too_far, COLOURS_OF_ROW)
    return 0, colours


def _picture(rom, track, i):
    background, priority, columns, rows, picture, start, end, x, y, hides = rom.read("4B3H2hB", track["entries"] + 16 * i)
    in_from, in_kind, in_to, out_from, out_kind, out_to, in_speed, out_speed, layers = rom.read("HBxHHBxHHHB", track["fades"] + 20 * i)
    tiles, tile_map = BLOCKS.get(background, (None, None))  # the menus name them themselves
    first_colour, colours = _colours(rom, track, i)
    return {
        "picture": rom.places.PICTURE_NAMES[picture], "background": background, "priority": priority, "size": [columns, rows], "place": [x, y],
        "tiles_block": track.get("tiles_blocks", {}).get(i, tiles), "map_block": track.get("map_blocks", {}).get(i, track.get("map_block", tile_map)), "mirrored": i in track.get("mirrored", ()),
        "start": start, "end": end, "hides_background": bool(hides),
        "coming": _move(in_kind, in_from, in_to, in_speed), "going": _move(out_kind, out_from, out_to, out_speed),
        "effect_layers": layers & ~KEEPS_EFFECTS, "keeps_effects": bool(layers & KEEPS_EFFECTS),
        "first_colour": first_colour, "colours": colours,
    }


def _track(rom, scene, name):
    if name not in scene:
        return []
    track = {**scene[name], "in_turn": name == "pictures_in_turn"}
    return [_picture(rom, track, i) for i in range(track["count"])]


def _of_group(rom, group):
    """What places.SCENES says of a scene, for each scene of a group."""
    for i, scene in enumerate(group["scenes"]):
        yield str(scene), {
            "colours": group.get("colours", {}).get(scene, {}),
        } | {
            name: track.get("all") or {
                **{table: rom.read("I", track[table] + 4 * i)[0] for table in ("entries", "fades", "colours")},
                "count": track.get("counts", {}).get(scene) or rom.read("B", track["count"] + i)[0],
                "mirrored": track.get("mirrored", {}).get(scene, ()),
                "map_blocks": track.get("map_blocks", {}).get(scene, {}),
                "more_colours": {
                    number: (rom.read("I", table + 4 * i)[0], *others)
                    for number, (table, *others) in track.get("more_colours", {}).get(scene, {}).items()
                },
            }
            for name, track in group.items()
            if name.startswith("pictures")
        }


def scenes(rom):
    places_of_scenes = dict(rom.places.SCENES)
    for group in rom.places.SCENE_GROUPS:
        places_of_scenes.update(_of_group(rom, group))
    return {
        name: {
            "pictures": _track(rom, scene, "pictures"),
            "pictures_in_turn": _track(rom, scene, "pictures_in_turn"),
            "colours": {part: colours_at(rom, *where) for part, where in scene.get("colours", {}).items()},
        }
        for name, scene in places_of_scenes.items()
    }


def menu_pictures(rom):
    return {name: [_picture(rom, {**picture, "tiles_blocks": {0: rom.places.MENU_PICTURE_TILES}}, 0)] for name, picture in rom.places.MENU_PICTURES.items()}


def write(rom, folder):
    write_json(folder / "tables/menus/pictures.json", menu_pictures(rom))
    all_scenes = scenes(rom)
    for name, scene in all_scenes.items():
        write_json(folder / "tables/scenes" / f"{name}.json", scene)
    return f"{len(all_scenes)} scenes"


def check(rom, folder):
    assert read_json(folder / "tables/menus/pictures.json") == menu_pictures(rom)
    for name, scene in scenes(rom).items():
        assert read_json(folder / "tables/scenes" / f"{name}.json") == scene, name
