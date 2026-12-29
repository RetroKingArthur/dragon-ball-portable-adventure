"""Lists of the game: from the ROM into JSON."""
import itertools

from files import read_json, write_json
from player import player
from png import to_eight_bits

LOGO = ("picture", "background", "palette", "x", "y", "fade_in", "fade_out", "show", "pause")  # times in steps


def _logos(rom):
    logos = [dict(zip(LOGO, rom.read("HBBhhBBHB3x", rom.places.LOGOS + 16 * i))) for i in range(rom.places.LOGO_COUNT)]
    return [{**logo, "picture": rom.places.PICTURE_NAMES[logo["picture"]]} for logo in logos]


def colours_at(rom, address, count):
    return ["#%02x%02x%02x" % to_eight_bits(colour) for colour in rom.read(f"{count}H", address)]


def _sprite(rom, address):
    palette, variant, animation, order, tiles = rom.read("BBHH6xI", address)
    animation, variant = rom.places.ANIMATIONS.look(animation, variant)
    return {"animation": animation, "variant": variant, "palette": palette, "order": order, "tiles": tiles}


def _menu(rom, menu):
    sprites = {}
    for address, groups in menu["sprites"]:
        numbers = itertools.count()
        sprites |= {name: [_sprite(rom, address + 20 * next(numbers)) for _ in range(count)] for name, count in groups.items()}
    return {
        "sprites": sprites,
        "places": {name: [list(rom.read("BB", at + 2 * i)) for i in range(count)] for name, (at, count) in menu.get("places", {}).items()},
        "colours": {name: colours_at(rom, *where) for name, where in menu.get("colours", {}).items()},
    }


def _characters(rom):
    """`shift`: how far the figure stands beside its usual place in the box where the player is chosen"""
    result = []
    for i, character in enumerate(rom.read(f"{rom.places.CHARACTER_COUNT}B", rom.places.CHARACTERS)):
        animation, variant = rom.look("HB", rom.word(rom.places.CHARACTER_FIGURES + 4 * character))
        shift = rom.read("bb", rom.places.CHARACTER_SHIFTS + 2 * i)
        result.append({"character": character, "animation": animation, "variant": variant, "shift": list(shift)})
    return result


def _figure(rom, form, address, more=()):
    look = dict(zip(("animation", "variant", "tiles", "palette", *more), rom.read(form, address)))
    look["animation"], look["variant"] = rom.places.ANIMATIONS.look(look["animation"], look["variant"])
    return look


def _opening(rom):
    """`times`: steps since the opening began. A picture brings `rows` of its colours, from `from_row` on, and they go to `to_row`."""
    opening = rom.places.OPENING
    scrolls = {opening["first_scroll"] + i: rom.read("hh", opening["scrolls"][0] + 4 * i) for i in range(opening["scrolls"][1])}
    pictures = []
    for i in range(opening["pictures"][1]):
        background, priority, number, from_row, to_row, rows, mirrored, x, y = rom.read("BBhBBBBhh", opening["pictures"][0] + 12 * i)
        stripes = opening["stripes"]
        name = stripes["name"] if i == stripes["entry"] else rom.places.PICTURE_NAMES[number if number >= 0 else rom.read("H", opening["own_picture"])[0]]
        pictures.append({"picture": name, "background": background, "priority": priority, "from_row": 0 if i == stripes["entry"] else from_row,
                         "to_row": to_row, "rows": rows, "mirrored": bool(mirrored), "place": [x, y]})
        if i in scrolls:
            pictures[-1]["comes"] = list(scrolls[i])
    address, count = opening["sprites"]
    sprites = [_figure(rom, "HHBB", address + 8 * i) for i in range(count)]
    return {"times": list(rom.read(f"{opening['times'][1]}H", opening["times"][0])), "pictures": pictures, "sprites": sprites}


def _ending(rom):
    """`row`: which of the palettes of a picture. `rider`: his looks while he flies, when he sees something, and after it. `pauses`: steps between two changes."""
    pictures = [rom.read("HBBhh", rom.places.ENDING["pictures"][0] + 8 * i) for i in range(rom.places.ENDING["pictures"][1])]
    address, count = rom.places.ENDING["names"]
    parts = ("rider", "cloud", "trail", "unused", "far", "far_trail")
    sprites = {}
    for who, at in rom.places.ENDING["sprites"].items():
        sprites[who] = {part: _figure(rom, "HBBBB", at + 8 * i, ("order",)) for i, part in enumerate(parts)}
    return {
        "pictures": [{"picture": rom.places.PICTURE_NAMES[picture], "row": row, "mirrored": bool(mirrored), "place": [x, y]}
                     for picture, row, mirrored, x, y in pictures],
        "names": [rom.places.PICTURE_NAMES[number] for number in rom.read(f"{count}H", address)],
        "note": rom.byte(rom.places.ENDING["note"]),
        "sprites": sprites,
        "rider": {who: [list(rom.look("HH", at + 4 * i)) for i in range(3)] for who, at in rom.places.ENDING["rider"].items()},
        "pauses": {who: list(rom.read("8h", at)) for who, at in rom.places.ENDING["pauses"].items()},
    }


DIRECTIONS = (None, "up", "down", "left", "right", "up-left", "down-left", "up-right", "down-right")


def _numbers(bits, count):
    return [i for i in range(count) if bits >> i & 1]


def _goals(rom, at):
    """What a place starts: one thing, or several to choose from"""
    kinds = {2: "level", 3: "fight", 4: "scene", 5: "scene"}
    kind, count, what = rom.read("BBxxI", at)
    if count == 0:
        return []
    if count > 1:
        return [goal for i in range(count) for goal in _goals(rom, what + 8 * i)]
    return [{kinds[kind]: what}]


def _journey(rom, story):
    ways = []
    for i in range(rom.places.WORLD_MAP["entries"][1]):
        count, address = rom.read("xBxxI", story["places"] + 12 * i)
        ways.append([])
        for at in range(address, address + 12 * count, 12):
            to, path, direction, facing, *keys = rom.read("xxBBbb3B", at)
            ways[-1].append({"to": to, "path": path, "forward": direction > 0, "mirrored": facing < 0, "directions": [DIRECTIONS[key] for key in keys if key != 0]})
    journey = {"ways": ways, "goals": [_goals(rom, story["goals"] + 8 * i) for i in range(len(ways))]}
    if "progress" in story:
        address, count = story["progress"]
        rows = [rom.read("bbxxII", address + 12 * i) for i in range(count)]
        journey["progress"] = [{"place": place, "next": None if new < 0 else new, "shown": _numbers(shown, len(ways)),
                                "closed": _numbers(closed, rom.places.WORLD_MAP["paths"][1])} for place, new, shown, closed in rows]
    return journey


def _world_map(rom):
    """`sprites`: the figure, an unknown place, two arrows, a dot of a path, 18 for the places (one of them has two), the name, a new place, three marks,
    two frames for them, and one that brings colours. `sprite` of a place counts in this list. `covers`: boxes that hide a path. `row_below`: what the
    original takes for one more row of cells below its pictures, which can be seen for a moment."""
    table = rom.places.WORLD_MAP

    def name(number):
        return list(rom.look("HH", table["names"] + 4 * number))

    address, count = table["entries"]
    spots = []
    for i in range(count):
        sprite, kind, choices, pictures, story_marks, marks = rom.read("xBBBIxxBB", address + 12 * i)
        spot = {"at": list(rom.read("hh", table["stories"]["goku"]["places"] + 12 * i + 8)), "sprite": sprite, "name": name(kind),
                "marks": {"story": _numbers(story_marks, 3), "free": _numbers(marks, 3)}, "next_scenes": [rom.byte(table["next_scenes"] + i)]}
        if choices > 1:
            spot["choices"] = [name(rom.byte(pictures + 4 * j)) for j in range(choices)]
        spots.append(spot)
    place, address = table["next_scenes_by_choice"]
    spots[place]["next_scenes"] = [rom.byte(address + i) for i in range(len(spots[place]["choices"]))]

    address, count = table["paths"]
    paths = []
    for i in range(count):
        points, at, *boxes = rom.read("xxxBI8h", address + 28 * i)
        paths.append({"points": [list(rom.read("HH", at + 4 * j)) for j in range(points)], "covers": [box for box in (boxes[:4], boxes[4:]) if box[0] != 0]})
    rows_below = {}
    for number in table["pictures"]:
        width, height, cells = rom.read("HH20xI", rom.word(rom.places.PICTURES + 4 * number))
        rows_below[rom.places.PICTURE_NAMES[number]] = list(rom.read(f"{width}H", cells + 2 * width * height))
    address, count = table["sprites"]
    figures = [list(rom.look("HH", table["figures"] + 4 * i)) for i in range(4)]
    return {
        "places": spots,
        "paths": paths,
        "stories": {who: _journey(rom, story) for who, story in table["stories"].items()},
        "figures": {"goku": {"stands": figures[0], "walks": figures[1]}, "krillin": {"stands": figures[2], "walks": figures[3]}},
        "row_below": rows_below,
        "sprites": [_figure(rom, "4H", address + 8 * i) for i in range(count)],
    }


def _fighters(rom):
    """`other_figure`: the same with the second set of colours. A picture comes in from one place to another."""
    table = rom.places.FIGHTERS
    result = []
    for i in range(table["count"]):
        fighter = {"number": rom.byte(table["numbers"] + i), **{name: _sprite(rom, address + 20 * i) for name, address in table["sprites"].items()}}
        for side, (entries, mirrored, ways, rows) in table["pictures"].items():
            start, end = rom.read("hh", ways + 4 * i)
            fighter[side] = {"picture": rom.places.PICTURE_NAMES[rom.read("H", entries + 16 * i + 4)[0]], "mirrored": bool(rom.byte(mirrored + i)),
                             "from": start, "to": end, "palette": rom.byte(rows + 8 * i)}
        addresses, rows = table["colours"]
        fighter["colours"] = colours_at(rom, rom.word(addresses + 8 * i + 4) + 32 * rom.byte(rows + i), 16)
        fighter["other_colours"] = colours_at(rom, rom.word(table["other_colours"] + 4 * i), 16)
        result.append(fighter)
    return result


def _game_over(rom):
    """In the form of a menu"""
    table = rom.places.GAME_OVER
    sprites, spots = {}, {}
    for i, name in enumerate(table["names"]):
        first_word = table["names"].index("continue")
        look = _figure(rom, "4H", table["sprites"] + 8 * i if i < first_word else table["words"] + 8 * (i - first_word)) | {"order": 0}
        sprites.setdefault(name, []).append(look)
        spots.setdefault(name, []).append(list(rom.read("hh", table["places"] + 4 * i)))
    return {"sprites": sprites, "places": spots, "colours": {}}


def _small_game(rom, game):
    """In the form of a menu, and the first three records"""
    sprites, spots = {}, {}
    first_word = game["first_word"]

    def place(number, size):
        return game["looks"] + size * number if number < first_word else game["words"] + size * (number - first_word)

    for i, name in enumerate(game["names"]):
        if "variants" in game:
            number, palette, x, y = rom.read("BBhh", game["places"] + 8 * i)
            animation, variant, tiles = rom.read("3H", place(number, 6))
            variant = game["variants"].get(i, variant)
        else:
            x, y = rom.read("hh", game["places"] + 4 * i)
            animation, variant, tiles, palette = rom.read("4H", place(i, 8))
        animation, variant = rom.places.ANIMATIONS.look(animation, variant)
        sprites.setdefault(name, []).append({"animation": animation, "variant": variant, "palette": palette, "order": 16, "tiles": tiles})
        spots.setdefault(name, []).append([x, y])
    result = {"sprites": sprites, "places": spots, "colours": {}, "records": list(rom.read(*game["records"]))}
    if "times" in game:
        hurry, slow, fast = rom.read("3h", game["times"])
        result["rules"] = {"hurry_when_left": hurry, "steps_between_stones": [slow, fast]}
    return result


def _status(rom):
    """`hits`: how the number of hits jumps in, in each step"""
    status = rom.places.STATUS
    steps = {name: list(rom.read(f"{count}b", at)) for name, (at, count) in status.items() if name != "boss_scales"}
    address, count = status["boss_scales"]
    return {"hits": steps, "boss_scales": [list(rom.read("3i", address + 12 * i)) for i in range(count)]}


PATH_FLAGS = ("again", "ends", "turns", "hidden", "repeats", "same_for_both_sides", "keeps_speed_x", "keeps_speed_y")


def _path_step(rom, address):
    """`sound`, `effect`: 0 if there is none. Effects 1 to 7 shake the screen, 8 lets it flash. `look`: null if it stays"""
    speed_x, speed_y, steps, look, flags, sound, effect = rom.read("hhBbHHH", address)
    return {"speed": [speed_x, speed_y], "steps": steps, "look": None if look < 0 else look,
            "flags": [name for i, name in enumerate(PATH_FLAGS) if flags >> i & 1], "sound": sound, "effect": effect}


def _flicker(rom, address):
    """`steps` for each of its colours. Those of the last row stay, or come only when it is stopped: then `ends` is false. `kept`: from a palette kept before"""
    rows = []
    while not rows or 0 < rows[-1][2] < 255:
        rows.append(rom.read("H2B", address + 4 * len(rows)))
    look = rom.places.ANIMATIONS.look
    return {"ends": rows[-1][2] == 255, "rows": [({"kept": variant} if number == 0xFFFF else {"colours_of": list(look(number, variant))}) | {"steps": steps % 255}
                                                 for number, variant, steps in rows]}


def _things(rom):
    """`health`: for the three settings. `defence`: and how much more it is for each of them. `strikes`: what they do (see Touchable::Bits), how far they push, and
    their power with what each setting adds."""
    where = rom.places.THINGS

    def rows(name, form, size):
        address, count = where[name]
        return [list(rom.read(form, address + size * i)) for i in range(count)]

    strikes = [dict(zip(("does", "push", "power", "power_step"), (does, [x, y], power, step)))
               for does, x, y, power, step in (rom.read("IHHHh", where["strikes"][0] + 12 * i) for i in range(where["strikes"][1]))]
    def look(name, address):
        """Animation and variant. Among those of Pilaf and his two are places too, which are small numbers"""
        first_animation = 160
        values = rom.read("HB", address)
        is_place = name in ("pilaf", "mai", "shu") and values[0] < first_animation
        return list(values if is_place else rom.places.ANIMATIONS.look(*values))

    return {
        "sparks": [{name: list(rom.read("2h", at + 4 * i)) for name, at in rom.places.SPARKS.items()} for i in range(4)],
        "health": [list(rom.read("3H", where["health"] + 6 * i)) for i in range(where["kinds"])],
        "defence": [list(rom.read("2h", where["defence"] + 4 * i)) for i in range(where["kinds"])],
        "points": {name: list(rom.read(f"{count}h", address)) for name, (address, count) in where["points"].items()},
        "strikes": strikes,
        "hovering": list(rom.read(f"{where['hovering'][1]}h", where["hovering"][0])),
        "shaking": list(rom.read(f"{where['shaking'][1]}b", where["shaking"][0])),
        "numbers": {name: list(rom.read(f"{count}h", address)) for name, (address, count) in where["numbers"].items()},
        "burst": rows("burst", "2h", 4),
        "finds_in_rocks": dict(zip(("story", "alone"), rows("finds_in_rocks", "3h", 6)[:2])),
        "flickers": {name: _flicker(rom, address) for name, address in where["flickers"].items()},
        "looks": {name: [look(name, address + 4 * i) for i in range(count)] for name, (address, count) in where["looks"].items()},
        "figures": {name: [rom.places.ANIMATIONS.number(here) for here in rom.read(f"{count}H", address)] for name, (address, count) in where["figures"].items()},
        "paths": {name: [_path_step(rom, address + 12 * i) for i in range(count)] for name, (address, count) in where["paths"].items()},
    }


def _level_course(rom):
    """Levels: -1 for none. A scene without a place leaves the player at the entrance"""
    where = rom.places.LEVEL_COURSE
    address, count = where["scene_places"]
    spots = {number: list(rom.read("2h", address + 4 * number)) for number in range(count)}
    scenes = list(rom.read(f"{where['parade_scenes'][1]}B", where["parade_scenes"][0]))
    levels = list(rom.read(f"{where['parade_levels'][1]}B", where["parade_levels"][0]))
    return {
        "scene_places": {str(number): spot for number, spot in spots.items() if spot[0] > 1},
        "first_scenes": {str(level): scenes[entry] for pair, entry in where["first_scenes"].items() for level in pair},
        "boss_parade": [{"level": level, "scene": scene} for level, scene in zip(levels, scenes)],
    }


WAVE_FLAGS = ("strong", "next_at_once", "has_helpers", "end")


def _waves(rom):
    """`side`: 0 its place, 1 the right, 2 the left, 3 left or right, 4 the top. `flags`: of the thing that is made"""
    def wave(address):
        kind, variant, colour, level, side, how, middle, high = rom.read("8B", address)
        return {"kind": kind, "variant": variant, "colour": colour, "level": level, "side": side, "is": [name for i, name in enumerate(WAVE_FLAGS) if how >> i & 1],
                "flags": middle << 8 | high << 16}

    return {name: {"all": [wave(where["all"][0] + 8 * i) for i in range(where["all"][1])],
                   "helpers": [[wave(where["helpers"][0] + 32 * i + 8 * j) for j in range(4)] for i in range(where["helpers"][1])]} for name, where in rom.places.WAVES.items()}


def _shocks(rom):
    """`shakes`: how far the picture is away in each step. `flashes`: `seen` is 0 for everything, 1 for the sprites and the status, 2 for nothing; 0 steps end it"""
    def flash(address):
        steps = []
        while not steps or steps[-1]["steps"] != 0:
            steps.append(dict(zip(("colour", "seen", "steps"), rom.read("H2B", address + 4 * len(steps)))))
        return steps

    return {"shakes": {name: [list(rom.read("2b", address + 2 * i)) for i in range(count)] for name, (address, count) in rom.places.SHOCKS["shakes"].items()},
            "flashes": {name: flash(address) for name, address in rom.places.SHOCKS["flashes"].items()}}


def _korin(rom):
    """Each list has a number for each strength. `more`: a random part below this is added to `from`"""
    where = rom.places.KORIN
    count = where["strengths"]

    def numbers(row):
        return list(rom.read(f"{count}h", where["numbers"] + 2 * count * row))

    def chances(row):
        return list(rom.read(f"{count}b", where["chances"] + count * row))

    return {
        **{name: numbers(row) for name, row in where["single"].items()},
        **{name: {"from": numbers(row), "more": [mask + 1 for mask in numbers(row + 1)]} for name, row in where["ranges"].items()},
        "runs_high": chances(where["runs_high"]),
        "trembling": list(rom.read(f"{where['trembling'][1]}b", where["trembling"][0])),
        "choices": {name: [{"does": does, "of_16": chances(row)} for does, row in choices.items()] for name, choices in where["choices"].items()},
    }


def _talk(rom, talk):
    count = talk["texts"]
    boxes = rom.read(f"{count}B", talk["boxes"])
    waits = rom.read(f"{count}h", talk["waits"]) if "waits" in talk else [0] * count
    of_boxes = max(boxes) + 1
    x, y = (rom.read(f"{of_boxes}B", talk[name]) for name in "xy")
    tails = rom.read(f"{of_boxes}h", talk["tails"]) if "tails" in talk else [talk["tail"]]
    picture_end = 8  # in its entry
    return {
        "first_text": talk["first_text"], "end": rom.read("H", talk["picture"] + picture_end)[0],
        "boxes": [{"place": [x[i], y[i]], "tail": tails[i], "mirrored": i in talk.get("mirrored", ()), "from_above": i in talk.get("above", ())} for i in range(of_boxes)],
        "texts": [{"box": box, "waits": wait} for box, wait in zip(boxes, waits)],
    }


def _talks(rom):
    """The clock of a talk is at `end` after its last text. `after_skip`: where the player stands when it was skipped, in pixels"""
    def after_skip(number):
        place = rom.read("2h", rom.places.AFTER_SKIPPED_TALKS + 4 * number)
        return {"after_skip": list(place)} if place[0] > 1 else {}

    pieces, count = rom.places.FALLING_PIECES
    return {
        "colours": colours_at(rom, *rom.places.TALK_COLOURS), "falling_pieces": list(rom.read(f"{count}h", pieces)),
        "talks": {**{str(number): _talk(rom, talk) | after_skip(number) for number, talk in rom.places.TALKS.items()}, **{str(number): after_skip(number) for number in rom.places.TALKS_WITHOUT_TEXT}},
    }


def _words(rom):
    """Words that are in no list of a menu"""
    place = rom.places.NEW_GAME_WORD
    return {"new_game": list(rom.places.ANIMATIONS.look(*place) if isinstance(place, tuple) else rom.look("HH", place))}


def tables(rom):
    return {
        "talks": _talks(rom),
        "opening": _opening(rom),
        "ending": _ending(rom),
        "world-map": _world_map(rom),
        "logos": _logos(rom),
        "status": _status(rom),
        "things": _things(rom),
        "level-course": _level_course(rom),
        "player": player(rom),
        "waves": _waves(rom),
        "korin": _korin(rom),
        "shocks": _shocks(rom),
        "characters": _characters(rom),
        "fighters": _fighters(rom),
        "menus/game-over": _game_over(rom),
        "words": _words(rom),
        **{f"small-games/{name}": _small_game(rom, game) for name, game in rom.places.SMALL_GAMES.items()},
        **{f"menus/{name}": _menu(rom, menu) for name, menu in rom.places.MENUS.items()},
    }


def write(rom, folder):
    all_tables = tables(rom)
    for name, table in all_tables.items():
        write_json(folder / "tables" / f"{name}.json", table)
    return f"{len(all_tables)} tables"


def check(rom, folder):
    for name, table in tables(rom).items():
        assert read_json(folder / "tables" / f"{name}.json") == table, name
