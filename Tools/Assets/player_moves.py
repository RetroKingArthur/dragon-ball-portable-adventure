"""What each character of the player does with his buttons besides moving: blows, waves and what is his own. In the original all of this stands in the program itself."""

# What a strike does besides, see Game/Things/StrikeBits.hpp
HARD, FLINGS, BACK, SHAKES, SHORT = "hard", "flings_at_others", "sends_missiles_back", "shakes_level", "stops_shortly"
LOW = [40, 0x300]  # gravity, and how fast he falls at most


def strike(number, **changes):
    """`power`, `push`: added to what the strike has; `half`: only half of its power before that; `power_is`, `push_is`: instead of it (None: as it is).
    `then`: the same again, if he runs or for blows from some number on"""
    return {"number": number} | {name: list(value) if isinstance(value, tuple) else value for name, value in changes.items()}


def move(kind, look, **more):
    """How a move begins, and `kind`: how it goes on.
    `animation`: goes_on, again, from_start (and its age counts from then on), age. `dash`: goes_on, ends, begins. `falls` too. `floats` too, and unless_on_cloud: it ends if no cloud carries him.
    `gravity`: usual, or numbers. `box`: goes_on, ends (no blow is under way until the animation gives a new box). `rise`: goes_on, halved, limited, or speeds.
    `cries`: one time in so many, those who cry with this at least, and whether it is the special one. `sounds`: for the first blow, for the others.
    `counts`: nowhere, on_ground, in_air, by_place, once_in_air. `paces`: of the animation, in 1/16: usual, when he runs, from the second blow on"""
    return {"kind": kind, "look": look} | {name: list(value) if isinstance(value, tuple) else value for name, value in more.items()}


def on_ground(look, what, sound=0, cries=None, **more):
    """`ready`: when he can do something else: has_struck, or box: the box that strikes was there. `next`: what then, the first one comes first.
    `pushes`: ahead, from and to an age of the animation. `dash_ends`: when no direction is held. `shock`: everybody stops so many steps, and a shake"""
    return move("blow", look, **({"box": "ends", "strike": what, "sounds": (sound,), "cries": cries, "counts": "on_ground", "next": ("strike", "jump", "wave")} | more))


def in_air(look, what, sound=0, cries=None, **more):
    kind = more.pop("kind", "blow")
    return move(kind, look, **({"in_air": True, "gravity": "usual", "dash": "ends", "rise": "halved", "strike": what, "sounds": (sound,), "cries": cries, "counts": "in_air",
                                  "next": ("jump", "strike", "wave")} | more))


def push(first, last, speed, **more):
    return {"from": first, "to": last, "speed": speed} | more


def rule(what, **when):
    """`what` begins if all of `when` is so. `button`: strike, guard, jump. `where`: ground, air, falling, standing. `held`: a direction. `not_doing`, `doing`: other moves.
    `blows`: how many he has done here. `energy`: he has so much. `needs`: an ability. `calls`: he has done so many blows from then on"""
    return {"do": what} | {name: list(value) if isinstance(value, tuple) else value for name, value in when.items()}


def answers(*rules):
    return list(rules)


BLOW_ONLY = ("jump", "wave")
LIGHT, ALL, RUNNING = "with_light_blows", "always", "when_running"
OWN = "never"  # his own blow: he cries whatever his voices say

COMMON_MOVES = {
    "first": on_ground(15, strike(0, by_setting=True), 301, (4, LIGHT), animation="goes_on", dash="ends", ready="box", no_strike_with="first_blow_is_last"),
    "second": on_ground(16, strike(1, by_setting=True), 302, (4, LIGHT), dash="ends", ready="box"),
    "third": on_ground(17, strike(2, by_setting=True), 302, (2, ALL), rise=(0x200, None), ready="box", no_strike_with="third_blow_is_last"),
    "fourth": move("walking_blow", 18, animation="age", box="ends", strike=strike(8, by_setting=True), sounds=(306,), cries=(2, ALL, True), counts="on_ground"),
    "fifth": move("catching_blow", 19, animation="age", box="ends", strike=strike(9, by_setting=True), sounds=(306,), cries=(4, ALL), counts="on_ground"),
    "last": move("last_blow", 23, animation="age", turns=False, box="ends", strike=strike(9, by_setting=True), sounds=(306,), cries=(4, ALL), counts="on_ground"),
    "follow_up": move("follow_up", 25, animation="age", box="ends", strike=strike(9, by_setting=True), cries=(4, ALL)),
    "many": move("many_blows", 28, animation="goes_on", dash="ends", strike=strike(6, by_setting=True)),
    "air": in_air(27, strike(3, by_setting=True), 306, (4, ALL), animation="goes_on", gravity=None, rise="limited", next=("wave",)),
    "air_up": in_air(35, strike(17, by_setting=True), 301, (4, LIGHT), kind="rising_blow", falls="begins", animation="age", rise=(None, -0x120), next=("strike", "wave")),
    "dive": move("dive", 36, falls="begins", animation="goes_on", floats="goes_on", box="ends", strike=strike(7, by_setting=True), rise=(-0x1d0, -0x180), cries=(4, ALL), counts="in_air",
                 speed=(0x3a0, 0x300), sound=301, steps=20, held=True, next=("strike", "jump", "wave")),
    "running": move("running_blow", 31, animation="goes_on", dash="ends", strike=strike(5, by_setting=True), at_least=0x180, sounds=(301,), cries=(4, RUNNING), steps=8),
    "slide": move("slide", 11, falls="ends", floats="ends", animation="goes_on", turns=False, dash="ends", rise=(0, None)),
}

COMMON_ANSWERS = answers(
    rule("grab", button="guard", needs="has_special", energy=256, held="wave", not_in_small_games=True), rule("special", button="guard", needs="has_special", energy=256, not_in_small_games=True),
    rule("air_up", doing="pole"),
    rule("air_up", where="falling", held="up", not_doing="air_up"), rule("dive", where="falling", held="down", not_doing="dive"), rule("air", where="falling"),
    rule("running", runs=True), rule("second", doing="first"), rule("third", doing="second"), rule("fourth", doing="third"), rule("fifth", doing="fourth"), rule("last", doing="fifth"),
    rule("follow_up", can_catch=True, held="sideways"), rule("many", held="up"), rule("first"))

DEFAULT = {"moves": {}, "answers": COMMON_ANSWERS, "wave": "send_wave"}


def beam(sounds, shot, steps=(36, 36, 36, 36), paces=(24,)):
    return move("beam", 46, dash="ends", falls="ends", floats="begins", sounds_by_charge=sounds, shot=shot[0], shot_from=shot[1:], steps_by_charge=steps, paces=paces, sends=True)


GROUND = {"dash_ends": True}  # when no direction is held
BOX = GROUND | {"ready": "box"}
WAIT_FIRST = BOX | {"no_strike_with": "first_blow_is_last"}
STEP = (push(16, 16, 0x300),)
LONG_STEP = (push(16, 80, 0x180),)
SHOCK = (4, 2)
NO_STRIKE = {"next": BLOW_ONLY}
LEFT, UP, DOWN, SIDE = "left", "up", "down", "sideways"
RUNS = rule("running", where="ground", runs=True, held=SIDE)


def krillin():
    def blow(look, number, sound, cries=4, **more):
        return on_ground(look, strike(number, by_setting=True, **more.pop("changes", {})), sound, (cries, OWN), **more)

    hard = {"then": [{"from": 3, "adds": [HARD], "push_is": [None, -0x120]}]}
    air = {"gravity": None, "cries": (4, OWN), "sound": 306}
    return {
        "moves": {
            "first": blow(15, 0, 301, **WAIT_FIRST), "second": blow(16, 2, 302, pushes=(push(33, 95, 0x100),), **BOX), "third": blow(17, 25, 302, 2, pushes=(push(65, 95, 0x100),), **BOX),
            "fourth": on_ground(18, strike(26, by_setting=True, power=8, push_is=(0x300, -0x180), adds=[HARD, FLINGS]), 301, (2, OWN, True), pushes=(push(-1, 95, 0x180),), **BOX),
            "down": blow(25, 29, 301, **GROUND), "up": blow(19, 17, 301, **GROUND),
            "air": in_air(27, strike(27, by_setting=True, **hard), **air), "air_too": in_air(18, strike(28, by_setting=True, **hard), as_="air", **air),
            "dive": in_air(26, strike(23, by_setting=True), **(air | NO_STRIKE | {"rise": "limited", "counts": "once_in_air"})),
            "special": move("blinding_light", 41, dash="ends", rise=(0, 0), cries=(1, OWN, True), costs=256, safe=True),
            "running": move("running_blow", 31, animation="goes_on", dash="ends", strike=strike(5, by_setting=True, power=14), at_least=0x180, rise=(0x400, None), sounds=(301,),
                            cries=(4, RUNNING), steps=20, as_long_as_held=True),
        },
        "answers": answers(
            rule("special", button="guard", needs="has_special", energy=256),
            rule("air_up", where="air", held=UP, not_doing="air_up"), rule("dive", where="air", held=DOWN, not_doing="dive"), rule("air_too", where="air", not_doing="air_up", odd=True),
            rule("air", where="air", not_doing="air_up"), rule("nothing", where="air"), RUNS, rule("up", held=UP, not_doing="up"), rule("down", held=DOWN, not_doing="down"),
            rule("first", blows=(0, 0)), rule("second", blows=(1, 1)), rule("third", blows=(2, 2)), rule("fourth", blows=(3, 3)), rule("nothing")),
        "wave": "send_wave",
    }


def yamcha():
    light = {"adds": [SHORT, BACK]}
    return {
        "moves": {
            "third": COMMON_MOVES["third"] | {"as_": "third", "strike": strike(2, by_setting=True, adds=[BACK])},
            "air": in_air(27, strike(42, half=True, **light), 306, gravity=None, rise=(None, -0x100)),
            "running": move("skidding_blow", 31, dash="ends", strike=strike(39, **light), at_least=0x180, sounds=(301,)),
            "guard": move("wave_of_guard", 49, animation="goes_on", dash="ends", rise=(0, 0)),
            "wave": move("rushing_blows", 46, animation="goes_on", dash="begins", takes_charge=True, sends=True, sounds=(301,)),
        },
        "answers": answers(rule("guard", doing="guard_act"), rule("air", where="air", blows=(0, 1)), rule("nothing", where="air"), rule("running", runs=True, blows=(0, 0)),
                           rule("second", doing="first"), rule("third", doing="second"), rule("first")),
        "wave": "wave",
    }


def bear_thief():
    def swing(look, **more):
        return move("sword", look, animation="goes_on", dash="ends", rise="halved", box="ends", strike=strike(35), **more)

    return {
        "moves": {"strike": swing(18), "quick_strike": swing(19, as_="strike"),
                  "wave": move("sword_wave", 46, animation="goes_on", dash="ends", box="ends", strike=strike(36), sends=True, power_by_charge=(0, 15, 30, 40))},
        "answers": answers(rule("quick_strike", runs=True), rule("quick_strike", where="falling"), rule("strike")),
        "wave": "wave",
    }


def metal_man():
    return {"moves": {"strike": move("heavy_blow", 18, animation="goes_on", box="ends", strike=strike(51, half=True), sounds=(300,), sends=True),
                      "wave": move("rockets", 20, animation="goes_on", dash="ends", sends=True)},
            "answers": answers(rule("strike")), "wave": "wave"}


def ninja():
    seen = {"shows": True}
    throw = seen | {"animation": "from_start", "dash": "begins", "rise": (0, 0), "sounds": (306,)}
    return {
        "moves": {
            "air_down": move("falling_blow", 15, dash="ends", strike=strike(46, half=True, power=9, adds=[SHORT]), rise=(0, -0x180), sounds=(306,), counts="in_air", fastest_fall=0x700, **seen),
            "air_throw": move("throw_in_air", 17, falls="begins", gravity=LOW, animation="from_start", dash="ends", rise=(0, -0x140), counts="in_air", **seen),
            "throw": move("throw", 20, counts="on_ground", **throw), "wave": move("throw_large_blade", 20, takes_charge=True, **throw),
        },
        "answers": answers(rule("air_down", where="air", held=DOWN, not_doing=("air_down", "air_throw")), rule("air_down", where="air", held=DOWN, doing="air_throw", blows=(4, 255)),
                           rule("air_throw", where="air", blows=(0, 3)), rule("none", where="air"), rule("throw", blows=(0, 1))),
        "wave": "wave",
    }


def pirate_robot():
    start = {"gravity": LOW, "dash": "begins", "box": "ends", "rise": "limited", "sounds": (306,), "counts": "on_ground", "notes_air": True}
    return {
        "moves": {"strike": move("skids", 15, strike=strike(89, adds=[SHORT, SHAKES]), paces=(24,), **start), "jump": move("rolls", 24, strike=strike(88, power_is=5), **start),
                  "wave": move("spits_fire", 19, gravity="usual", animation="from_start", dash="begins", rise="limited", takes_charge=True, from_=(40, -16), flame_from=(46, -20))},
        "answers": answers(rule("strike", blows=(0, 1), not_doing="strike"), rule("jump", button="guard", needs="strikes", blows=(0, 1), not_doing="jump")),
        "wave": "wave",
    }


def blue():
    return {
        "moves": {
            "strike": on_ground(15, strike(0, adds=[SHORT]), dash="ends", sounds=(300, 301), ready="box"),
            "dive": move("dive", 36, falls="begins", floats="goes_on", box="ends", strike=strike(69, power=-17, push_is=(0, None), adds=[SHORT]), rise=(-0x1d0, -0x180), counts="in_air", paces=(48,),
                         speed=(0x3a0, 0x580), sound=301, steps=20, held=False, jumps_with="fall_shot"),
            "guard": move("shoots_around", 20, dash="ends", box="ends", strike=strike(0, adds=[SHORT]), counts="on_ground"),
            "rush": move("rushes", 16, box="ends", strike=strike(68, power=-2, push=(0, -0x180), adds=[SHORT, BACK]), sounds=(306,), counts="on_ground", notes_air=True, paces=(32,), rise="limited"),
            "fall_shot": move("jumps_from_dive", 8, floats="ends", falls="begins", turns=False, dash="ends", rise=(0, -0x240), sounds=(200,)),
            "wave": move("strange_powers", 46, gravity=(8, None), animation="from_start", sends=True, rise="limited_and_stands", takes_charge=True),
        },
        "answers": answers(rule("guard", doing="guard_act"), rule("dive", where="air", held=DOWN, blows=(0, 2)), rule("rush", where="air"), rule("rush", held=UP),
                           rule("strike", blows=(0, 1)), rule("rush", blows=(2, 2))),
        "wave": "wave",
    }


def round_robot():
    start = {"dash": "ends", "sounds": (300, 301)}
    return {
        "moves": {
            "first": on_ground(15, strike(59, power=15, adds=[SHORT]), looks=2, ready="box", **start),
            "second": on_ground(17, strike(60, power=6, adds=[SHORT, BACK], then=[{"from": 1, "adds": [HARD], "push_is": [None, -0x200]}]), looks=2, counts="nowhere", paces=(32,), strikes_first_only=True, **start),
            "special": move("throws_stone", 41, gravity="usual", animation="from_start", rise="limited", sends=True, costs=256),
            "wave": move("grabbing_arm", 19, dash="ends", box="ends", strike=strike(62, adds=[SHORT]), rise="halved", takes_charge=True),
        },
        "answers": answers(rule("special", doing="guard_act", energy=256), rule("second", where="ground", held=SIDE, blows=(0, 0), not_doing="second"), rule("first", where="ground", blows=(0, 0)),
                           rule("second", where="ground", blows=(1, 1))),
        "wave": "wave",
    }


def walker_robot():
    return {
        "moves": {
            "strike": move("bends_to_jump", 18, falls="ends", floats="ends", animation="goes_on", turns=False, dash="ends", rise=(0, None), paces=(32,)),
            "glide": move("rocket_jump", 19, floats="ends", falls="begins", turns=False, gravity=(104, None), dash="ends", rise=(None, -0xc00)),
            "fall": move("falls_hard", 20, floats="ends", falls="begins", turns=False, gravity=(104, None), strike=strike(65, power=-28, adds=[SHORT]), dash="begins"),
            "land": move("lands_hard", 21, falls="ends", floats="ends", animation="goes_on", turns=False, dash="ends", rise=(0, 0)),
            "special": move("large_rocket", 41, gravity="usual", animation="from_start", rise="limited", sends=True, costs=128),
            "wave": move("spits_fire_around", 45, gravity="usual", animation="from_start", dash="begins", rise="halved_less", takes_charge=True, paces=(32,), flame_from=(8, -30)),
        },
        "answers": answers(rule("special", button="guard", energy=128), rule("strike", where="ground")),
        "wave": "wave",
    }


def battle_jacket():
    return {
        "moves": {
            "strike": move("skids_heavily", 15, gravity=LOW, box="ends", rise="limited", strike=strike(111, adds=[SHORT, SHAKES]), sounds=(306,), counts="on_ground", notes_air=True),
            "special": move("huge_missile", 8, dash="ends", rise=(0, 0), costs=256),
            "wave": move("many_rockets", 18, gravity="usual", animation="from_start", dash="ends", sends=True, rise="limited", takes_charge=True),
        },
        "answers": answers(rule("special", button="guard", needs="has_special", energy=256), rule("strike", blows=(0, 0), not_doing="strike")),
        "wave": "wave",
    }


def bat():
    start = {"floats": "goes_on", "box": "ends"}
    vanishes = {"rise": (0, 0), "sends": True, "sounds": (400,), "flash": 73}
    return {
        "moves": {
            "strike": move("bites", 15, strike=strike(92, half=True, power=3, adds=[SHORT]), sounds=(300,), counts="on_ground", **start),
            "fly": move("flies_through", 0, strike=strike(93, power=4, half_push=True, adds=[SHORT]), counts="on_ground", **start, **vanishes),
            "wave": move("bats_laser", 0, animation="from_start", counts="on_ground", takes_charge=True, **start, **vanishes),
        },
        "answers": answers(rule("strike", blows=(0, 4)), rule("fly", button="jump", needs="strikes")),
        "wave": "wave",
    }


def devil():
    return {
        "moves": {
            "strike": move("trident", 15, gravity=LOW, box="ends", rise="limited", strike=strike(82, adds=[SHORT]), sounds=(300,), counts="on_ground", paces=(32,)),
            "dive": move("dive", 36, falls="begins", floats="goes_on", box="ends", strike=strike(84, half=True, power=23, adds=[SHORT]), rise=(-0x1d0, -0x180), counts="in_air", paces=(24,),
                         speed=(0x3a0, 0x580), sound=301, steps=12, held=True, hops_back=(-0x280, -0x200), next=("wave",)),
            "wave": move("devils_beam", 46, gravity=(3, 128), animation="from_start", box="ends", rise="limited", sounds=(306,), counts="on_ground", takes_charge=True, notes_air=True, else_="ray"),
            "ray": move("devils_ray", 49, dash="ends", rise=(0, 0)),
        },
        "answers": answers(rule("dive", where="air"), rule("strike")),
        "wave": "wave",
    }


def winged_demon():
    start = {"floats": "goes_on", "box": "ends", "counts": "on_ground"}
    return {
        "moves": {
            "first": move("claws", 15, strike=strike(116, push_is=(0x2a0, -0x480), adds=[SHORT, HARD]), sounds=(300,), paces=(32,), **start),
            "second": move("flies_ahead", 23, strike=strike(117, half=True, adds=[SHORT], without=[HARD]), rise=(0x360, 0), sounds=(300,), **start),
            "third": move("appears_behind", 18, strike=strike(118, power_is=61, adds=[SHORT, FLINGS]), rise=(0, 0), paces=(64,), **start),
            "wave": move("ray_from_mouth", 46, animation="from_start", rise=(0, 0), sends=True, takes_charge=True, shows=True, **start),
        },
        "answers": answers(rule("second", held=SIDE, not_doing="second"), rule("first", not_doing="first"), rule("third")),
        "wave": "wave",
    }


def big_demon():
    start = {"gravity": LOW, "box": "ends", "rise": "limited", "sounds": (300,), "counts": "on_ground", "notes_air": True, "shows": True}
    return {
        "moves": {"strike": move("strong_arm", 15, strike=strike(121, power=-16, adds=[SHORT]), appears_with=405, **start),
                  "wave": move("sends_lightning", 46, animation="from_start", takes_charge=True, **start)},
        "answers": answers(rule("strike", blows=(0, 1))),
        "wave": "wave",
    }


def jackie_chun():
    def blow(look, number, sound, power=0, **more):
        return on_ground(look, strike(number, power=power, **more.pop("changes", {})), sound, (4, OWN), **more)

    def air(look, sound, power, cries=4, **more):
        return in_air(look, strike(27, power=power, **more.pop("changes", {})), sound, (cries, OWN), **more)

    return {
        "moves": {
            "first": blow(15, 0, 301, -8, **WAIT_FIRST), "second": blow(16, 2, 302, -6, changes={"push_is": (128, None)}, **BOX),
            "third": blow(18, 2, 302, 18, changes={"push_is": (0x300, None)}, animation="from_start", pushes=STEP),
            "ahead": blow(17, 2, 302, 12, changes={"push_is": (0x420, -0x180), "adds": [HARD, FLINGS]}, shock=SHOCK),
            "down": blow(20, 29, 301, pushes=LONG_STEP, **GROUND), "up": blow(19, 17, 301, gravity="usual", animation="from_start"),
            "air": air(21, 300, -8), "air_too": air(23, 306, -5),
            "air_ahead": air(24, 306, 15, 2, changes={"push_is": (0x500, -0x140)}, counts="nowhere", shock=SHOCK, **NO_STRIKE),
            "dive": air(22, 300, 12, 2, changes={"push_is": (128, 0x680), "adds": [HARD, FLINGS]}, counts="nowhere", **NO_STRIKE),
        },
        "answers": answers(
            rule("dive", where="air", held=DOWN, not_doing="dive"), rule("air_ahead", where="air", held=SIDE, not_doing="air_ahead"), rule("air", where="air", blows=(0, 0)),
            rule("air_too", where="air", blows=(1, 1)), rule("none", where="air"), RUNS, rule("up", held=UP, not_doing="up", blows=(0, 5)), rule("down", held=DOWN, not_doing="down", blows=(0, 5)),
            rule("first", blows=(0, 0)), rule("second", blows=(1, 1)), rule("ahead", blows=(2, 2), held=SIDE), rule("third", blows=(2, 2))),
        "wave": "send_wave",
    }


def tien():
    def blow(look, number, sound, power=0, cries=4, **more):
        return on_ground(look, strike(number, power=power, **more.pop("changes", {})), sound, (cries, OWN), **more)

    return {
        "moves": {
            "first": blow(15, 0, 301, -15, **WAIT_FIRST), "second": blow(16, 2, 302, -10, changes={"push_is": (128, None)}, **BOX), "third": blow(18, 2, 302, -8, changes={"push_is": (0x180, None)}),
            "fourth": blow(19, 2, 302, 4, changes={"push_is": (0x280, None)}, animation="from_start", pushes=STEP),
            "fifth": blow(17, 2, 302, 15, 1, changes={"push_is": (0x3a0, -0x180), "adds": [HARD, FLINGS]}, animation="from_start", pushes=(push(0x40, 0x40, 0x300),), brakes_from=0xe0, shock=SHOCK),
            "down": blow(21, 29, 301, changes={"without": [HARD]}, **GROUND), "up": blow(20, 17, 301, gravity="usual", animation="from_start", pushes=STEP),
            "air": in_air(23, strike(27, power=1, push_is=(0x180, -0x180)), 300, (4, OWN)),
            "air_down": in_air(24, strike(27, power=5, push_is=(0x180, 0x580), adds=[HARD, FLINGS]), 306, (4, OWN), **NO_STRIKE),
            "wave": beam((948,) * 4, ("long", 16, -32)),
        },
        "answers": answers(
            rule("none", where="air", blows=(2, 255)), rule("air_down", where="air", held=DOWN, not_doing="air_down"), rule("air", where="air", not_doing="air"), rule("nothing", where="air"), RUNS,
            rule("up", held=UP, not_doing="up", blows=(0, 5)), rule("down", held=DOWN, not_doing="down", blows=(0, 5)),
            rule("first", blows=(0, 0)), rule("second", blows=(1, 1)), rule("third", blows=(2, 2)), rule("fourth", blows=(3, 3)), rule("fifth", blows=(4, 4))),
        "wave": "wave",
    }


def chiaotzu():
    def runs(rise):
        return {"runs": True, "power": 8, "push_is": [0x100, rise], "adds": [HARD]}

    return {
        "moves": {
            "first": on_ground(15, strike(0, then=[runs(-0x180)]), 301, pushes=(push(16, 256, 0x200, runs=True),), **WAIT_FIRST),
            "second": on_ground(16, strike(2, push_is=(128, None), then=[runs(-0x200), {"from": 3, "power": 10, "push": [0x180, 0]}]), 302,
                                pushes=(push(16, 256, 0x200, runs=True), push(16, 80, 0x1a0, runs=False)), **BOX),
            "up": on_ground(19, strike(17), 301, gravity="usual", **GROUND), "air": in_air(18, strike(27, power=10), 300, brakes="fast"), "wave": beam((), ("long", 6, -28)),
        },
        "answers": answers(
            rule("none", where="air", blows=(2, 255)), rule("air_up", where="air", held=UP, not_doing="air_up"), rule("air", where="air", not_doing="air"), rule("nothing", where="air"),
            rule("up", held=UP, not_doing="up"), rule("first", blows=(0, 0)), rule("second", blows=(1, 1)), rule("first", blows=(2, 2)), rule("second", blows=(3, 3))),
        "wave": "wave",
    }


def grandpa_gohan():
    def blow(look, number, sound, power=0, **more):
        return on_ground(look, strike(number, power=power, **more.pop("changes", {})), sound, (4, OWN), **more)

    return {
        "moves": {
            "first": blow(15, 0, 301, -8, **WAIT_FIRST), "second": blow(16, 2, 302, -6, changes={"push_is": (128, None)}, **GROUND), "third": blow(17, 2, 302, 2),
            "fourth": blow(18, 2, 302, 8, changes={"push_is": (0x3a0, -0x300), "adds": [HARD, FLINGS]}, animation="from_start", pushes=STEP, shock=(3, 2)),
            "down": blow(20, 29, 301, changes={"push": (0, 160)}, **GROUND), "up": blow(19, 17, 301, gravity="usual", animation="from_start", pushes=LONG_STEP),
            "air": in_air(21, strike(27, power=4), 300, (4, OWN)),
            "air_down": in_air(22, strike(27, power=12, push_is=(0x2a0, 0x680), adds=[HARD, FLINGS]), 300, (2, OWN), counts="nowhere", **NO_STRIKE),
        },
        "answers": answers(
            rule("air_down", where="air", held=DOWN, not_doing="air_down"), rule("air_up", where="air", held=UP, not_doing="air_up"), rule("air", where="air", blows=(0, 0)), rule("none", where="air"), RUNS,
            rule("up", held=UP, not_doing="up", blows=(0, 6)), rule("down", held=DOWN, not_doing="down", blows=(0, 6)),
            rule("first", blows=(0, 1)), rule("second", blows=(2, 2)), rule("third", blows=(3, 3)), rule("fourth", blows=(4, 4))),
        "wave": "send_wave",
    }


def piccolo():
    def blow(look, number, sound, power=0, **more):
        return on_ground(look, strike(number, power=power, **more.pop("changes", {})), sound, (4, OWN), **more)

    return {
        "moves": {
            "first": blow(15, 0, 301, -4, **WAIT_FIRST), "second": blow(16, 2, 302, -2, changes={"push_is": (128, None)}, shock=(2, 1), shock_first=True, **BOX),
            "third": blow(18, 2, 302, 15, changes={"push_is": (0x100, None)}, animation="from_start", pushes=STEP, shock=SHOCK),
            "ahead": blow(17, 2, 302, -10, changes={"push_is": (0x480, -0x100), "adds": [HARD, FLINGS]}, shock=SHOCK),
            "down": blow(20, 29, 301, changes={"push": (0, -128), "push_is": (-128, None)}, **GROUND), "up": blow(19, 17, 301, gravity="usual", animation="from_start"),
            "air": in_air(23, strike(27, power=4), 300, (4, OWN)),
            "air_down": in_air(22, strike(27, power=8, push_is=(0, 0x800), adds=[HARD, FLINGS]), 300, (2, OWN), shock=SHOCK),
            "air_up": in_air(24, strike(27, power=12, push_is=(0x300, -0x480), adds=[HARD, FLINGS, BACK]), 300, (2, OWN), shock=SHOCK),
            "wave": beam((966, 966, 965, 965), ("wide", 0, 0), (8, 8, 46, 50), (16,)),
        },
        "answers": answers(
            rule("none", where="air", blows=(4, 255)), rule("air_down", where="air", held=DOWN, not_doing="air_down"), rule("air_up", where="air", held=UP, not_doing="air_up"),
            rule("air", where="air", not_doing="air"), rule("none", where="air"), RUNS, rule("up", held=UP, not_doing="up", blows=(0, 7)), rule("down", held=DOWN, not_doing="down", blows=(0, 7)),
            rule("ahead", held=SIDE, not_doing="ahead", blows=(1, 7)), rule("first", blows=(0, 1)), rule("second", blows=(2, 2)), rule("third", blows=(3, 3))),
        "wave": "wave",
    }


def tao_pai_pai():
    def blow(look, number, sound, power=0, **more):
        return on_ground(look, strike(number, power=power, **more.pop("changes", {})), sound, (4, OWN), **more)

    return {
        "moves": {
            "first": blow(15, 0, 300, -4, **WAIT_FIRST), "second": blow(16, 2, 302, -4, changes={"push_is": (128, None)}, **GROUND),
            "third": move("two_kicks", 17, box="ends", strike=strike(2, power=-6), sounds=(302,), cries=(1, OWN), counts="on_ground"),
            "down": blow(20, 29, 301, **GROUND), "up": blow(18, 2, 300, changes={"push_is": (32, None), "adds": [BACK]}, gravity="usual", animation="from_start", pushes=LONG_STEP),
            "up_again": blow(19, 17, 301, gravity="usual", animation="from_start", pushes=LONG_STEP, **NO_STRIKE),
            "air": in_air(21, strike(27, power=8), 300, (4, OWN)), "air_ahead": in_air(23, strike(27), 301, (4, OWN)),
            "air_down": in_air(22, strike(27, power=6, push_is=(0, 0x6a0), adds=[HARD, FLINGS]), 306, (2, OWN), counts="nowhere", **NO_STRIKE),
            "air_up": in_air(24, strike(27, power=6, push_is=(0x180, -0x340), adds=[HARD, FLINGS, BACK]), 300, (2, OWN)),
            "running": move("running_blow", 31, animation="goes_on", dash="ends", strike=strike(5, by_setting=True, power=12, push_is=(None, -0x240), adds=[HARD, FLINGS]), at_least=0x180,
                            sounds=(301,), cries=(4, RUNNING), steps=8, slows_down=True),
            "wave": beam((939, 939, 939, 938), ("long", 28, -32)),
        },
        "answers": answers(
            rule("air_up", where="air", held=UP, not_doing="air_up"), rule("air_down", where="air", held=DOWN, not_doing="air_down", blows=(0, 0)),
            rule("air_ahead", where="air", held=SIDE, not_doing="air_ahead", blows=(0, 0)), rule("air", where="air", blows=(0, 0)), rule("air_ahead", where="air", blows=(1, 1), not_doing="air_ahead"),
            rule("none", where="air"), RUNS, rule("up", held=UP, not_doing="up", blows=(0, 6)), rule("up_again", held=UP, blows=(0, 6)), rule("down", held=DOWN, not_doing="second", blows=(0, 6)),
            rule("first", blows=(0, 0)), rule("second", blows=(1, 1)), rule("third", blows=(2, 2))),
        "wave": "wave",
    }


def giran():
    return {
        "moves": {
            "first": on_ground(15, strike(0, push_is=(0x160, -0x1a0), adds=[HARD]), 301, paces=(16, 24), notes_box=True, **GROUND),
            "second": on_ground(16, strike(2, power=6, push_is=(128, -0x200), adds=[HARD]), 302, paces=(16, 16, 32), **GROUND),
            "up": on_ground(17, strike(17), 301, gravity="usual", animation="from_start", pushes=(push(16, 80, 0x200, from_blow=2, only=True),)),
            "air": in_air(18, strike(27, power=6), 300),
            "air_down": in_air(19, strike(27, power=18, push_is=(0x480, 0x330), adds=[HARD, FLINGS]), 306, next=("strike", "jump", "wave")),
        },
        "answers": answers(
            rule("air_down", where="air", held=DOWN, not_doing="air_down", blows=(0, 0)), rule("air_down", where="air", blows=(1, 1), not_doing="air_down"), rule("none", where="air", blows=(1, 1)),
            rule("air", where="air", not_doing="air"), rule("none", where="air"), rule("up", held=UP, not_doing="up", blows=(0, 4)), rule("second", held=DOWN, not_doing="second", blows=(0, 4)),
            rule("first", blows=(0, 0)), rule("second", blows=(1, 1)), rule("up", blows=(2, 2))),
        "wave": "send_wave",
    }


def nam():
    return {
        "moves": {
            "first": on_ground(15, strike(0), 301, **BOX), "second": on_ground(16, strike(2, push_is=(128, None)), 302, **GROUND),
            "up": on_ground(17, strike(17), 301, gravity="usual", animation="from_start"), "air": in_air(18, strike(27, power=4), 300),
            "air_ahead": in_air(19, strike(27, power=8), 300, next=("strike", "jump", "wave")),
            "air_down": move("falls_from_high", 22, gravity=(16, 64), dash="ends", strike=strike(27, power=36, push_is=(0x300, -0x200), adds=[HARD, FLINGS, SHAKES]), rise="halved", counts="in_air"),
        },
        "answers": answers(
            rule("air_up", where="air", held=UP, not_doing="air_up"), rule("air_down", where="air", held=DOWN, not_doing="air_down", blows=(0, 0)),
            rule("air_ahead", where="air", held=SIDE, not_doing="air_ahead", blows=(0, 0)), rule("air_ahead", where="air", blows=(1, 1), not_doing="air_ahead"),
            rule("air", where="air", blows=(1, 1), counts_as=2), rule("air", where="air", blows=(0, 2)), rule("air_ahead", where="air", blows=(3, 3)), rule("none", where="air"),
            rule("up", held=UP, not_doing="up", blows=(0, 4)), rule("first", blows=(0, 0)), rule("second", blows=(1, 1)), rule("up", blows=(2, 2))),
        "wave": "send_wave",
    }


def bandit():
    start = {"animation": "from_start", "box": "ends", "rise": "limited", "paces": (24,)}
    shout = {"notes_air": True, "sounds": (502,)}
    leap = start | {"strike": strike(33, push_is=(0x300, -0x300), adds=[SHORT, HARD]), "counts": "in_air"}
    swing = start | {"strike": strike(32, adds=[SHORT]), "counts": "on_ground"}
    return {
        "moves": {"leap": move("sabre_leap", 16, **leap), "leap_in_air": move("sabre_leap", 17, as_="leap", **shout, **leap),
                  "strike": move("sabre", 16, **swing), "strike_in_air": move("sabre", 17, as_="strike", **shout, **swing)},
        "answers": answers(rule("leap_in_air", where="falling", held=SIDE, not_doing="leap", blows_in_air=(0, 0)), rule("leap", held=SIDE, not_doing="leap", blows_in_air=(0, 0)),
                           rule("strike_in_air", where="falling", blows_on_ground=(0, 2)), rule("strike", blows_on_ground=(0, 2))),
        "wave": "send_wave",
    }


ARMED = {"box": "ends", "rise": "limited", "notes_air": True}


def soldier():
    return {
        "moves": {"strike": move("knife", 16, strike=strike(124, adds=[SHORT]), sounds=(300,), counts="by_place", looks=(15, 17), **ARMED),
                  "special": move("throws_grenade", 18, animation="from_start", costs=64, **ARMED), "wave": move("many_shots", 46, animation="from_start", takes_charge=True, **ARMED)},
        "answers": answers(rule("special", button="guard", energy=64), rule("strike", where="air", blows=(0, 1)), rule("strike", where="ground", blows=(0, 1))),
        "wave": "wave",
    }


def wolf():
    bite = {"box": "ends", "rise": "limited", "shows": True, "strike": strike(75, adds=[SHORT], then=[{"runs": True, "power": 8}]), "sounds": (300,), "counts": "on_ground"}
    return {"moves": {"strike": move("wolfs_leap", 18, paces=(24,), **bite), "strike_in_air": move("wolfs_leap", 20, as_="strike", notes_air=True, **bite)},
            "answers": answers(rule("strike_in_air", where="falling", blows_on_ground=(0, 2)), rule("strike", blows_on_ground=(0, 2))), "wave": "send_wave"}


def robot():
    start = ARMED | {"animation": "from_start"}
    return {
        "moves": {"strike": move("shoots_walking", 19, counts="by_place", **start), "special": move("finding_missile", 46, costs=128, **start), "wave": move("large_shot", 46, takes_charge=True, **start)},
        "answers": answers(rule("special", button="guard", energy=128), rule("none", doing="special"), rule("none", charges=True), rule("strike", where="air", blows=(0, 2)), rule("strike", where="ground", blows=(0, 2))),
        "wave": "wave",
    }


def drone():
    start = ARMED | {"animation": "from_start"}
    shot = start | {"shows": True, "strike": strike(75, adds=[SHORT])}
    return {
        "moves": {"strike": move("shoots_flying", 18, counts="on_ground", **shot), "down": move("shoots_down", 19, counts="everywhere", **shot),
                  "wave": move("shoots_on", 18, takes_charge=True, counts="on_ground", **start)},
        "answers": answers(rule("down", held=DOWN, blows_on_ground=(0, 2)), rule("strike", blows_on_ground=(0, 2))),
        "wave": "wave",
    }


def imp():
    return {"moves": {"strike": move("knife", 19, strike=strike(101, adds=[SHORT]), sounds=(300,), counts="by_place", looks=(18, 20), **ARMED)},
            "answers": answers(rule("strike", where="air", blows=(0, 2)), rule("strike", where="ground", blows=(0, 2))), "wave": "send_wave"}


OF = {"krillin": krillin, "yamcha": yamcha, "bear-thief": bear_thief, "metal-man": metal_man, "ninja": ninja, "pirate-robot": pirate_robot, "blue": blue, "round-robot": round_robot,
      "walker-robot": walker_robot, "battle-jacket": battle_jacket, "bat": bat, "devil": devil, "winged-demon": winged_demon, "big-demon": big_demon, "jackie-chun": jackie_chun, "tien": tien,
      "chiaotzu": chiaotzu, "grandpa-gohan": grandpa_gohan, "piccolo": piccolo, "tao-pai-pai": tao_pai_pai, "giran": giran, "nam": nam, "bandit": bandit, "soldier": soldier, "wolf": wolf,
      "robot": robot, "drone": drone, "imp": imp}


# What he does besides when he stands, walks or jumps, see Game/Player/Moves/Habits.cpp
HABITS = {"bear-thief": ["strikes_while_standing"], "ninja": ["is_hidden_while_jumping"], "round-robot": ["strikes_while_jumping", "slides_when_landing", "stands_between_steps"],
          "walker-robot": ["shakes_level_walking"], "battle-jacket": ["shakes_level_running", "jumps_for_new_blows"], "robot": ["jumps_for_new_blows"], "big-demon": ["is_seen_when_jumping"],
          "bandit": ["stops_look_when_jumping"], "wolf": ["bites_while_jumping"], "imp": ["slides_when_landing"]}


def of(name):
    """The moves of his own (the others are the common ones), which of them answers a button, the one for a charged wave, and his habits"""
    return (OF[name]() if name in OF else DEFAULT) | {"habits": HABITS.get(name, [])}
