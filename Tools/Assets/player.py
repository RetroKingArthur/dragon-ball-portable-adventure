"""What each of the 30 characters can do when he goes through the levels."""
import player_moves

# In the order of the bits
ABILITIES = ("walks", "jumps", "runs", "has_pole", "strikes", "sends_waves", "has_special", "unknown_7", "flies", "dashes", "jumps_off_walls", "jumps_once_more", None, "looks_down",
             "moves_while_charging", "guards", "first_blow_is_last", "third_blow_is_last", "jumps_high", "skids", "is_heavy", "raises_dust", "flaps", "rushes", "bounces", "dashes_long", "hops", "dashes_in_air")

# Name, abilities, box for walls and floors, what he can bear, how strong he is, his colours, the colours of what he throws. All of it stands in the program itself.
# `glow`: more colours of his, for the light around him; the others get their own ones, made lighter
SHOTS = (4, 16)
CHARACTERS = (
    ("goku", 0x864ff, (-6, -14, 6, 8), 30, 30, (1, 0), SHOTS), ("krillin", 0xe6c77, (-6, -14, 6, 8), 32, 28, (1, 0), (4, 22)),
    ("yamcha", 0x6ea33, (-6, -12, 6, 18), 26, 32, (123, 0), None), ("bear-thief", 0x4e037, (-6, -20, 6, 18), 36, 50, (122, 0), None),
    ("metal-man", 0x4e037, (-6, 0, 6, 40), 40, 44, (125, 0), None), ("ninja", 0x2046e32, (-6, 0, 6, 20), 12, 20, (128, 0), None),
    ("pirate-robot", 0x706033, (-6, -10, 6, 14), 25, 30, (142, 0), None), ("blue", 0x4e233, (-6, -10, 6, 14), 33, 37, (139, 0), None),
    ("round-robot", 0x14e033, (-6, -16, 6, 4), 26, 24, (131, 0), None), ("walker-robot", 0x506033, (-6, -10, 6, 36), 37, 30, (132, 0), None),
    ("battle-jacket", 0x746073, (-6, -19, 6, 27), 38, 32, (147, 0), (138, 0)), ("bat", 0x6130, (-6, -20, 6, 0), 10, 10, (143, 0), None),
    ("devil", 0x304e233, (-6, 0, 6, 20), 26, 30, (140, 0), None), ("winged-demon", 0xe330, (-6, 0, 6, 20), 30, 18, (145, 0), (146, 0)),
    ("big-demon", 0x846832, (-6, 0, 6, 20), 40, 30, (149, 0), None), ("jackie-chun", 0x206e673, (-6, -14, 6, 11), 28, 32, (18, 0), SHOTS),
    ("tien", 0xa0ee273, (-6, -14, 6, 13), 30, 33, (14, 0), (17, 0)), ("chiaotzu", 0x80ee077, (-6, -14, 6, 8), 24, 29, (11, 0), (17, 0)),
    ("grandpa-gohan", 0x206ee73, (-6, -14, 6, 8), 28, 32, (24, 0), SHOTS), ("piccolo", 0xa0ee673, (-6, -10, 6, 19), 32, 42, (21, 0), (23, 5)),
    ("tao-pai-pai", 0x206ea33, (-6, -14, 6, 8), 26, 34, (27, 0), (17, 0)), ("giran", 0x106a217, (-6, -14, 6, 8), 26, 36, (31, 1), (17, 0)),
    ("nam", 0x206aa13, (-6, -14, 6, 8), 30, 30, (30, 0), (17, 0)), ("pterosaur", 0x6130, (-6, -20, 6, 0), 18, 20, (95, 0), None),
    ("bandit", 0x6017, (-6, -14, 6, 15), 22, 20, (100, 0), None), ("soldier", 0x6037, (-6, -10, 6, 19), 22, 28, (81, 0), None),
    ("wolf", 0x2017, (-6, -14, 6, 8), 12, 28, (105, 0), None), ("robot", 0x683b, (-6, -14, 6, 10), 28, 28, (110, 0), None),
    ("drone", 0x6130, (-6, -14, 6, 8), 192, 40, (90, 0), None), ("imp", 0x4042012, (-6, -14, 6, 8), 18, 16, (116, 0), None),
)
EFFECTS = (33, 0)  # colours of the pictures that carry their blows
SHELLS = {"metal-man": "whole", "walker-robot": "front", "battle-jacket": "front"}  # of metal, take hits for them
SHAKES_WHEN_HIT = ("metal-man", "pirate-robot", "round-robot", "walker-robot", "battle-jacket", "robot", "drone")  # and glows red
NEVER_WEAK = ("bear-thief", "metal-man", "pirate-robot")  # while he sends a wave
CHARGES = {"pirate-robot": 12, "blue": 4, "round-robot": 12, "battle-jacket": 6, "devil": 12, "soldier": 12, "robot": 16, "drone": 4}  # in a step
# The light in his hands while he charges: the first of its tiles, how it looks with each cell and when the wave goes, where it is. Some have only one while they charge.
# `own_colours`: they are loaded when it begins; `brightens`: how many colours change with the fourth cell
_BALL = {"tiles": 30, "animation": 5, "cells": [5, 12, 6, 7, 7], "sent": 8, "beside": [0, 0], "ends_when_sent": False, "own_colours": True, "brightens": 6}
_LIGHT = _BALL | {"tiles": 56, "cells": [0, 1, 2, 3, 3], "sent": 4, "brightens": 16}
_FINGER = _LIGHT | {"animation": 16, "ends_when_sent": True, "own_colours": False, "brightens": 0}
CHARGE_LIGHTS = {
    "goku": _BALL, "krillin": _BALL, "jackie-chun": _LIGHT | {"animation": 20}, "grandpa-gohan": _LIGHT | {"animation": 26},
    "tien": _FINGER | {"tiles": 48, "beside": [0, 16]}, "chiaotzu": _FINGER | {"tiles": 30, "beside": [3, 26]}, "tao-pai-pai": _FINGER | {"tiles": 63, "beside": [-12, 4]},
}

REPEATS_CHARGING = ("goku", "krillin", "ninja", "blue", "bat", "winged-demon", "big-demon", "jackie-chun", "tien", "chiaotzu", "grandpa-gohan", "piccolo")  # the animation of it
NEVER_SHOWS_CHARGING = ("devil",)
COUNTS_JUMPS = ("round-robot",)  # among the blows in the air
FULL_SPEED = ("robot",)  # while he charges; the others are half as fast
RUNS_FASTER = ("bear-thief", "metal-man", "giran", "bandit", "soldier", "wolf")  # his animation does, in 1/16
WALKS_FASTER = ("goku", "krillin")  # while he charges
FALLS_WITH = {"pirate-robot": 40, "walker-robot": 40, "battle-jacket": 40}  # instead of the usual gravity
POSES = {"grandpa-gohan": "up", "tao-pai-pai": "down"}  # what he shows something with while he stands
CRIES = {"goku": "always", "krillin": "with_light_blows", "tien": "when_running", "jackie-chun": "when_running", "piccolo": "when_running", "tao-pai-pai": "when_running"}

# What he sends: the first tile, where it begins beside him (when it is a large one), and where its flash is; `hum`: the sound of a weaker and of a stronger one
SENT = {"jackie-chun": {"tiles": 56}, "grandpa-gohan": {"tiles": 42, "from": [24, -8], "flash_from": [8, -2]}, "tien": {"tiles": 48, "hum": [320, 321]}, "chiaotzu": {"hum": [320, 321]},
        "piccolo": {"tiles": 88, "from": [24, -12]}, "tao-pai-pai": {"tiles": 63}}
SENDS_LONGER = {"jackie-chun": 12, "grandpa-gohan": 12}  # so many steps
# Pictures in front of him with some of his actions
COVERS = {"round-robot": {16: 24, 18: 27, 20: 11, 21: 11, 22: 12, 23: 13, 24: 14}}  # variants of animation 131

HEROES = ("goku", "krillin")  # of the story: they can answer a blow with their special, and struggle when they burn or freeze
REELS_BY_PLACE = ("goku", "krillin", "jackie-chun", "tien", "chiaotzu", "grandpa-gohan", "piccolo", "tao-pai-pai", "giran", "nam")  # have a look for a blow in the air; the others take one of both
REELS_WHEN_HELD = ("yamcha", "bear-thief", "metal-man")  # one of both looks; the others keep the first

# Animations of figure 2 (with shorter ones for the time when Goku knew less)
GOKUS_GLOW = {"usual": (45, 46, 47, 39, 40, 51, 52, 53), "early": (48, 49, 50, 42, 43, 54, 55, 56)}
EARLY = {"figure": (34, 47)}

# `blow`: one of these, now and then. `pain` too. `wave`: a small one, then a large one
VOICES = {
    "goku": {"blow": (900, 901), "special": 902, "wave": (905, 904), "pain": (907, 906), "falls": 908},
    "krillin": {"blow": (915, 916), "special": 917, "wave": (919, 918), "pain": (920, 921), "falls": 922},
    "jackie-chun": {"blow": (927, 928), "wave": (930, 929), "pain": (931,), "falls": 932},
    "tien": {"blow": (945, 946), "pain": (949,), "falls": 950},
    "grandpa-gohan": {"blow": (954, 955), "wave": (957, 956), "pain": (958,), "falls": 959},
    "piccolo": {"blow": (963, 964), "pain": (967,), "falls": 968},
    "tao-pai-pai": {"blow": (936, 937), "pain": (949,), "falls": 950},
}
FALLS = 206


def _voices(name):
    voices = VOICES.get(name, {})
    return {"blow": list(voices.get("blow", ())), "special": voices.get("special", 0), "wave": list(voices.get("wave", ())), "pain": list(voices.get("pain", ())),
            "falls": voices.get("falls", FALLS)}


def player(rom):
    """Speeds in 1/256 pixels for each step. `looks`: the animation for each of his moves"""
    tables = rom.places.PLAYER
    count = len(CHARACTERS)
    speeds = {name: rom.read(f"{count}h", address) for name, address in tables["speeds"].items()}
    looks = rom.read(f"{count}I", tables["looks"])
    ends = sorted(looks)[1:] + [looks[-1] + 4 * tables["last_looks"]]
    characters = []
    for i, (name, abilities, box, defence, power, figure, shots) in enumerate(CHARACTERS):
        characters.append({
            "name": name,
            "can": [ability for bit, ability in enumerate(ABILITIES) if ability and abilities >> bit & 1],
            "box": list(box), "defence": defence, "power": power,
            "figure": list(figure), "shots": list(shots) if shots else None,
            "speeds": {speed: values[i] for speed, values in speeds.items()} | {"fall_gravity": FALLS_WITH.get(name, speeds["gravity"][i])},
            "charge": CHARGES.get(name, 8), "charge_light": CHARGE_LIGHTS.get(name), "shakes_when_hit": name in SHAKES_WHEN_HIT, "never_weak": name in NEVER_WEAK, "shell": SHELLS.get(name, ""),
            "voices": _voices(name) | {"cries": CRIES.get(name, "never")},
            "paces": {"run": 24 if name in RUNS_FASTER else 16, "charging_walk": 32 if name in WALKS_FASTER else 16},
            "repeats_charging": name in REPEATS_CHARGING, "shows_charging": name not in NEVER_SHOWS_CHARGING, "full_speed_charging": name in FULL_SPEED, "counts_jumps": name in COUNTS_JUMPS,
            "sent": {"tiles": 30, "from": [16, -4], "flash_from": [0, 0], "hum": []} | SENT.get(name, {}), "sends_longer": SENDS_LONGER.get(name, 0),
            "covers": [[action, 131, variant] for action, variant in COVERS.get(name, {}).items()],
            "is_hero": name in HEROES, "reels_by_place": name in REELS_BY_PLACE, "reels_when_held": name in REELS_WHEN_HELD, "pose_with": POSES.get(name, ""),
            "looks": [list(rom.look("HB", looks[i] + 4 * k)) for k in range((ends[sorted(looks).index(looks[i])] - looks[i]) // 4)],
        } | player_moves.of(name))
    return {
        "characters": characters, "moves": player_moves.COMMON_MOVES,
        "gokus_glow": {name: list(animations) for name, animations in GOKUS_GLOW.items()}, "early_figure": list(EARLY["figure"]), "effects": list(EFFECTS),
        "pole": [list(rom.look("HB", tables["pole"][0] + 4 * i)) for i in range(tables["pole"][1])],
        "catches": [list(rom.look("HB", tables["catches"][0] + 4 * i)) for i in range(tables["catches"][1])],
        "follow_up_catches": [list(rom.look("HB", tables["follow_up_catches"][0] + 4 * i)) for i in range(tables["follow_up_catches"][1])],
        "holds": {name: list(rom.read(f"{length}h", address)) for name, (address, length) in tables["holds"].items()},
    }
