"""Fights of two: what moves in them, and how the beams look."""
import beams
import png
from files import read_json, write_json
from tables import colours_at


def _characters(rom):
    """Shapes: left, top, right and bottom, from the place of the fighter"""
    def shapes(address):
        return [list(rom.read("4h", address + 8 * i)) for i in range(rom.places.FIGHTER_COUNT)]

    flashes = [colours_at(rom, rom.word(rom.places.FIGHTER_FLASHES + 4 * i), 16) for i in range(rom.places.FIGHTER_COUNT)]
    voices, with_voice = rom.places.FIGHTER_VOICES
    hurt, beaten = ([rom.read("h", rom.word(voices + 4 * i) + offset)[0] if i < with_voice else 0 for i in range(rom.places.FIGHTER_COUNT)] for offset in (10, 14))
    return [{"shape": shape, "shape_in_air": in_air, "flash_colours": flash, "hurt_voice": cry, "beaten_voice": voice}
            for shape, in_air, flash, cry, voice in zip(shapes(rom.places.FIGHTER_SHAPES), shapes(rom.places.FIGHTER_SHAPES + 8 * rom.places.FIGHTER_COUNT), flashes, hurt, beaten)]


def _effects(rom):
    """`room`: for its tiles, 0 if they are always there; `on_screen`: its place is one of the screen; `fast`: twice as fast"""
    variants, animations, rooms, count = rom.places.FIGHT_EFFECTS
    first_on_screen, fast = 66, (16, 17)  # numbers in the code of the original
    looks = [rom.places.ANIMATIONS.look(rom.read("H", animations + 2 * kind)[0], rom.byte(variants + kind)) for kind in range(count)]
    return [{"animation": looks[kind][0], "variant": looks[kind][1],
             "room": rom.read("H", rooms + 2 * kind)[0], "on_screen": kind >= first_on_screen, "fast": kind in fast} for kind in range(count)]


def make_room(folder):
    """`folder`: of a language. Its words can be larger than the English ones, but the European version has the English rooms for them: when the game is paused
    while such a word is seen, the menu there writes over its end"""
    names = read_json(folder / "sprites/animations.json")
    effects = read_json(folder / "tables/fights/effects.json")
    for effect in effects:
        if (name := names.get(str(effect["animation"]))) and effect["room"]:
            sheet = read_json(folder / f"sprites/{name}.json")
            drawn = [step[1] for step in sheet["animations"][str(effect["animation"])][effect["variant"]] if step[0] == "draw"]
            effect["room"] = max(effect["room"], *(sum(width * height // 2 for _, _, width, height, _ in sheet["drawings"][drawing]) for drawing in drawn))
    write_json(folder / "tables/fights/effects.json", effects)


def _bars(rom):
    return {"health_colours": colours_at(rom, *rom.places.FIGHT_BARS["health_colours"]),
            "name_widths": list(rom.read(f"{rom.places.FIGHTER_COUNT}i", rom.places.FIGHT_BARS["name_widths"]))}


def _pause(rom):
    """`room`: where the tiles of a piece begin; in the code of the original"""
    menu_rooms = {0: 0, 1: 0xe0, 2: 0x100, 3: 0x120, 4: 0x120, 5: 0x1a0, 6: 0x1e0, 7: 0x1e0, 8: 0xe0, 9: 0x220, 10: 0x340}
    question_rooms = {1: 0, 8: 0, 2: 0x100, 15: 0x100, 3: 0x120, 4: 0x120, 5: 0x1a0, 6: 0x1e0, 7: 0x1e0, 12: 0x220, 13: 0x220, 14: 0x2a0, 16: 0x320, 17: 0x920, 18: 0x9e0}

    usual = 213  # a language of the European version has only the words of its own, the first variants of another animation
    words = 0, 9, 10, 11, 16, 17, 18

    def pieces(places, rooms, left, top):
        count, *lists = places
        result = []
        for animation, variant, x, y in zip(*(rom.read(f"{count}{form}", at) if form else [at] * count for form, at in lists)):
            animation, variant = rom.places.ANIMATIONS.look(animation, variant)
            result.append({"animation": animation, "variant": variant, "x": left + 8 * x, "y": top + 8 * y, "room": rooms[variant if animation == usual else words[variant]]})
        return result

    return {"menu": pieces(rom.places.FIGHT_PAUSE_MENU, menu_rooms, 0x44, 0x40), "question": pieces(rom.places.FIGHT_PAUSE_QUESTION, question_rooms, 0x40, 0x30)}


def _setups(rom):
    def fight(address):
        who, look, other, other_look, health, other_health, cells, other_cells, style, stage, _, seconds = rom.read("4B2H4BHb", address)
        return {"contestants": [{"character": who, "look": look, "health": health, "energy_cells": cells},
                                {"character": other, "look": other_look, "health": other_health, "energy_cells": other_cells}],
                "style": style, "stage": stage, "seconds": seconds}

    (story, fights), (styles, levels) = (rom.places.FIGHT_SETUPS[name] for name in ("story", "styles"))
    return {"story": [fight(story + 16 * i) for i in range(fights)],
            "versus_styles": [list(rom.read(f"{rom.places.FIGHTER_COUNT}H", styles + 2 * rom.places.FIGHTER_COUNT * i)) for i in range(levels)]}


ACTS = ("keep_distance", "run_and_strike", "strike_when_near", "jump_and_strike", "strike_after_strike", "charge_wave",
        "rush_now_and_then", "guard", "answer", "great_attack", "climb_walls", "hover_and_charge")
ORDERS = {0x4: "forward", 0x40: "strike", 0x80: "strike_forward", 0x100: "strike_back", 0x200: "strike_up", 0x400: "strike_down", 0x200000: "let_forward_go"}
ANSWERS = ("broke_guard", "broke_guard_in_air", "hit", "hit_in_air", "hit_storming", "landed", "was_guarded", "was_guarded_in_air")


def _computer(rom):
    """`choices` of a style: a row for each situation, in it by the health of both; the numbers `first` and `second` mean something else for each act"""
    def choice(address):
        def move(place):
            act, steps, first, second = rom.read("H3h", place)
            return {"act": ACTS[act], "steps": steps, "first": first, "second": second}

        return {"chances": list(rom.read("2b", address)), "moves": [move(address + 4 + 8 * i) for i in range(3)]}

    def style(address):
        weak, very_weak, far, middle, great_attacks = rom.read("2h3B", address)
        return {"weak": weak, "very_weak": very_weak, "far": far, "middle": middle, "great_attack_rows": great_attacks,
                "choices": [list(rom.read("9B", address + 8 + 9 * i)) for i in range(16)], "rows": dict(zip(ANSWERS, rom.read("8B", address + 0x98)))}

    def order(address):
        after, orders = rom.read("iI", address)
        assert orders & ~sum(ORDERS) == 0, hex(orders)
        return {"after": after, "orders": [name for bit, name in ORDERS.items() if orders & bit]}

    (choices, choice_count), (styles, style_count), (rows, lengths, row_count), (great, great_count) = rom.places.FIGHT_COMPUTER.values()
    return {"choices": [choice(choices + 28 * i) for i in range(choice_count)], "styles": [style(styles + 0xA0 * i) for i in range(style_count)],
            "rows": [[order(rom.word(rows + 4 * i) + 8 * n) for n in range(rom.byte(lengths + i))] for i in range(row_count)],
            "great_attack_rows": [[list(rom.read(f"{rom.places.FIGHTER_COUNT}B", rom.word(great + 4 * i) + rom.places.FIGHTER_COUNT * own)) for own in range(rom.places.FIGHTER_COUNT)]
                                  for i in range(great_count)]}


ABILITIES = {0x1: "jumps_again", 0x2: "hovers", 0x4: "climbs", 0x8: "storms", 0x10: "charges", 0x80: "storm_has_own_time"}
SPEEDS = {0: "walk_forward", 1: "walk_back", 2: "dash_forward", 3: "dash_back", 4: "jump", 5: "jump_high", 6: "jump_far", 10: "hover", 14: "end_storm"}
BLOW_ROWS = ("forward", "back", "up", "down", "plain")


# What the code of the original gives to the waves of each character: aimed by the buttons, the effect while he aims and its steps (0: always), the family of beams
WAVES = {0: (True, 21, 0, 1), 1: (True, 38, 3, 1), 2: (False, 0, 0, 5), 3: (False, 0, 0, 5), 4: (True, 32, 3, 1), 5: (True, 21, 0, 1), 6: (False, 0, 0, 13), 7: (False, 0, 0, 9), 10: (False, 0, 0, 5)}


def _fighters(rom):
    """`speeds`: x, y, the counter of the state, what is added in each step, then the limits; `blows`: variants of the special animation, -1 ends a row"""
    about = rom.places.FIGHTER_SHEETS

    def speeds(address, number):
        return list(rom.read("9h", address + 18 * number))

    def blows(table, who):
        return {row: list(rom.read("6i", rom.word(table + 4 * who) + 24 * i)) for i, row in enumerate(BLOW_ROWS)}

    def row(table, who):
        size = {"B": 1, "b": 1, "h": 2, "i": 4}
        return {name: rom.read(form, address + size[form] * who)[0] for name, (address, form) in table.items()}

    def voices(who):
        table, with_voice = rom.places.FIGHTER_VOICES
        if who >= with_voice:
            return {"blows": []}
        first, second, last, small, big, _, falls, _, wins = rom.read("9h", rom.word(table + 4 * who))
        return {"blows": [first, second], "last_blow": last, "waves": [small, big], "falls": falls, "wins": wins}

    def moves(tables, counts, who):
        """`next`: counted from this frame; `meaning`: the bits of a box"""
        table = rom.word(tables + 4 * who)
        first = [rom.word(table + 4 * i) for i in range(counts[who])]
        start, size = min(first), 36
        if any((place - start) % size for place in [*first, table]):
            raise ValueError("the frames of the moves do not lie one after the other")

        def frame(place):
            time, following, *edges = rom.read("10h", place)
            return {"time": time, "next": following, "body": edges[:4], "blow": edges[4:], "power": rom.read("i", place + 24)[0], "meaning": rom.word(place + 32)}

        return {"first": [(place - start) // size for place in first], "frames": [frame(place) for place in range(start, table, size)]}

    def waves(who):
        if who not in WAVES:
            return None
        by_orders, glow, glow_steps, family = WAVES[who]
        pictures, positions = (rom.read(form, place) for form, place in zip(("15B", "10b"), about["waves"][who]))
        aims = [{"begins": pictures[i], "fires": pictures[5 + i], "ends": pictures[10 + i], "x": positions[i], "y": positions[5 + i]} for i in range(5)]
        return {"aims_by_orders": by_orders, "glow": glow, "glow_steps": glow_steps, "family": family, "aims": aims}

    def animation(table, who):
        return rom.places.ANIMATIONS.number(rom.read("H", about[table] + 2 * who)[0])

    def sheet(who):
        can = rom.word(about["abilities"] + 4 * who)
        return {**{name: can & bit != 0 for bit, name in ABILITIES.items()}, "normal": animation("normal", who), "special": animation("special", who),
                "speeds": {name: speeds(rom.word(about["speeds"] + 4 * who), number) for number, name in SPEEDS.items()},
                "blows": blows(about["blows"], who), "blows_in_air": blows(about["blows_in_air"], who), "moves": moves(*about["moves"], who), "special_moves": moves(*about["special_moves"], who),
                "charge": {**row(about["charge"], who), "sounds": list(rom.read("5h", rom.word(about["charge_sounds"] + 4 * who)))}, "storm": row(about["storm"], who),
                "waves": waves(who), "voices": voices(who), "wins_after": rom.read("b", about["wins_after"] + who)[0]}

    common, count = about["common_speeds"]
    great, greats = about["great_attack_speeds"]
    return {"great_attack_speeds": [speeds(great, i) for i in range(greats)], "nams_box": list(rom.read("4h", about["nams_box"])), "common_speeds": [speeds(common, i) for i in range(count)], "characters": [sheet(who) for who in range(rom.places.FIGHTER_COUNT)]}


def _shakes(rom):
    """How far the picture jumps with so many steps left"""
    addresses, times, count = rom.places.FIGHT_SHAKES
    return [[list(rom.read("2h", rom.word(addresses + 4 * i) + 4 * n)) for n in range(rom.byte(times + i))] for i in range(count)]


def _beams(rom):
    first, address, count = rom.places.BEAM_MOST_TIMES
    return {
        "times": [[list(rom.read("3h", rom.places.BEAM_TIMES + 8 * (level * rom.places.FIGHTER_COUNT + i))) for i in range(rom.places.FIGHTER_COUNT)] for level in range(4)],
        "most_times": {str(first + i): time for i, time in enumerate(rom.read(f"{count}h", address))},
        "kinds": {str(kind): _as_read(about) for kind, about in beams.KINDS.items()},
        "patterns": {name: {"row": row, "parts": _as_read(parts)} for name, (row, parts) in beams.PATTERNS.items()},
    }


def _as_read(value):
    """JSON knows no tuples"""
    if isinstance(value, dict):
        return {key: _as_read(one) for key, one in value.items()}
    return [_as_read(one) for one in value] if isinstance(value, (list, tuple)) else value


TILE = 64


def _beam_picture(rom, address):
    tiles, size, colours = rom.read("8xIH2xI", address)
    return rom.bytes(tiles, size), list(rom.read("16H", colours))


def _tables(rom):
    return {"characters": _characters(rom), "bars": _bars(rom), "effects": _effects(rom), "pause": _pause(rom), "setups": _setups(rom), "computer": _computer(rom), "fighters": _fighters(rom), "shakes": _shakes(rom), "beams": _beams(rom)}


def write(rom, folder):
    tables = _tables(rom)
    for name, table in tables.items():
        write_json(folder / "tables/fights" / f"{name}.json", table)
    for name, address in rom.places.BEAM_PICTURES.items():
        data, colours = _beam_picture(rom, address)
        count = len(data) // TILE
        side_by_side = b"".join(data[tile * TILE + y * 8:tile * TILE + y * 8 + 8] for y in range(8) for tile in range(count))
        png.write(folder / "pictures/fights/beams" / f"{name}.png", count * 8, side_by_side, colours)
    return f"{len(tables)} tables of the fights, {len(rom.places.BEAM_PICTURES)} pictures of beams"


def check(rom, folder):
    for name, table in _tables(rom).items():
        assert read_json(folder / "tables/fights" / f"{name}.json") == table, name
    for name, address in rom.places.BEAM_PICTURES.items():
        width, pixels, colours = png.read(folder / "pictures/fights/beams" / f"{name}.png")
        tiles = b"".join(pixels[y * width + x:y * width + x + 8] for x in range(0, width, 8) for y in range(8))
        assert (tiles, colours) == _beam_picture(rom, address), name
