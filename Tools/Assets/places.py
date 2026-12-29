"""Where things lie in the ROM of the USA version. No other file, and nothing in the program, knows an address."""
import letters


# Sound
SONG_PLAYERS = 0x08A69038  # four times: state, tracks, number of tracks
SONGS = 0x08A69068  # address and player of each
SONG_COUNT = 970
# Songs whose place in the game is known; all others are called by their first number
SONG_NAMES = {
    3: "menu",
    6: "collection",
    100: "effect-move",
    101: "effect-choose",
    102: "effect-back",
    103: "effect-start",
    104: "effect-page",
}

# Pictures
PICTURES = 0x0882323C  # addresses of all full pictures
PICTURE_NAMES = {
    98: "opening/name",
    110: "menus/level-status",
    111: "menus/collection",
    118: "logos/legal",
    120: "logos/atari",
    121: "logos/funimation",
    119: "logos/banpresto",
    **{99 + i: f"ending/names-{i + 1}" for i in range(5)},
    104: "ending/rights",
    105: "world-map/land",
    106: "world-map/middle",
    107: "world-map/paths-goku",
    108: "world-map/paths-krillin",
}
# The others, for the scenes. What follows are parts of the menus' and the world map's backgrounds without colours, made of blocks.
PICTURE_NAMES |= {number: f"{number:03}" for number in [*range(100), *range(112, 118)] if number not in PICTURE_NAMES}
# What a level shows at the edges of the screen: tiles, map, its width and height, how wide it is in the ROM, the number of the first tile,
# colours and how many. Without a map: the tiles in rows.
_SIGN_COLOURS = (0x08A3B8D4, 16)
_EDGE_COLOURS = (0x08A38520, 32)
STATUS_PICTURES = {
    "status/ready": (0x08A3B8F4, 0x08A3C214, 21, 5, 21, 0x264, *_SIGN_COLOURS),
    "status/go": (0x08A3C304, 0x08A3C864, 21, 5, 21, 0x264, *_SIGN_COLOURS),
    "status/go-right": (0x08A3C954, 0x08A3CF74, 21, 5, 21, 0x264, *_SIGN_COLOURS),
    "status/go-left": (0x08A3D064, 0x08A3D664, 21, 5, 21, 0x264, *_SIGN_COLOURS),
    "status/area-clear": (0x08A3D754, 0x08A3E474, 21, 5, 21, 0x264, *_SIGN_COLOURS),
    "status/time-up": (0x08A3E564, 0x08A3EE84, 21, 5, 21, 0x264, *_SIGN_COLOURS),
    "status/hits": (0x08A3EF74, 0x08A3F154, 5, 3, 5, 0x264, *_EDGE_COLOURS),
    "status/alert": (0x08A40F40, 0x08A410C0, 5, 5, 5, 0x273, 0x08A40F20, 16),
    "status/found": (0x08A403A8, 0x08A40788, 8, 6, 8, 0x273, 0x08A40388, 16),
    "pause/question": (0x08A40844, 0x08A40E24, 14, 8, 14, 0x273, 0x08A40804, 16),
    "level/light-to-the-right": (0x08A3F1B0, 0x08A3F5D0, 9, 8, 32, 0x3DF, 0x08A3F190, 16),
    "level/light-to-the-left": (0x08A3F80C, 0x08A3FC2C, 9, 8, 32, 0x3DF, 0x08A3F7EC, 16),
    "status/goku": (0x08A38720, 0x08A38D20, 14, 4, 32, 0x200, *_EDGE_COLOURS),
    "status/krillin": (0x08A3903C, 0x08A38D20, 14, 4, 32, 0x200, 0x08A38E3C, 32),
    "status/others": (0x08A39958, 0x08A39E18, 14, 4, 32, 0x200, 0x08A38E3C, 32),
    "status/boss": (0x08A3B324, 0x08A3B864, 14, 3, 14, 0x23A, *_EDGE_COLOURS),
    "status/health": (0x08A3A134, None, 9, 5, 9, 0, *_EDGE_COLOURS),
    "status/energy": (0x08A3A74C, None, 9, 5, 9, 0, *_EDGE_COLOURS),
    **{f"status/energy-full-{cells}": (address, None, 10, 1, 10, 0, *_EDGE_COLOURS)
       for cells, address in ((1, 0x08A3AED4), (2, 0x08A3B044), (3, 0x08A3B1B4), (4, 0x08A3AD64))},
}
# The boxes of the pause menu share their tiles, which lie in two parts, and their frame, of which a row is there once for two. The words in it are maps of their
# own: 9 columns from the third one on, one row for each line.
PAUSE_BOX = {"frame_tiles": (0x08A3FE68, 11), "word_tiles": 0x08A40034, "frame": (0x08A3FFC8, 13, (0, 1, 1, 2)), "words": (0x08A40334, 9, 2, 1), "first_tile": 0x273,
             "colours": (0x08A3FE48, 16)}
PAUSE_LINES = {"pause/back-to-map": (0, 1), "pause/quit-game": (0, 2)}  # rows of the words
# "hits": how the number of hits jumps in; "boss_scales": how much of the bar a point of health is, by the boss and the difficulty
STATUS = {"tens_y": (0x08A384E8, 10), "ones_y": (0x08A384F5, 12), "x": (0x08A38504, 12), "boss_scales": (0x08A44704, 22)}
# Where hits land: how fast a spark flies, and what slows it down; four directions
SPARKS = {"speed": 0x08A41208, "slowing": 0x08A41218}
# Pictures without colours, and another one that has them
COLOURS_FROM = {**{number: 99 for number in range(100, 105)}, 106: 105, 107: 105, 108: 105}
# Pictures whose tiles are not the first ones in the memory: the original counts them from there
FIRST_TILES = {107: 0x120, 108: 0x120}
# Three whose maps are packed. The first two are as large as four screens.
PACKED_PICTURES = {"results/near": 0x0878FE54, "results/far": 0x0878C1A8, "game-over": 0x0879CAEC}
# Usually the first palette of a picture is the lowest one that its map names. Here it has one more before that.
FIRST_PALETTES = {99: 0, 111: 13, 114: 0}
# Sprites: addresses of the animations, their frames, the pieces of those, colours, tiles
SPRITES = 0x0811855C
ANIMATION_COUNT = 214
LOGOS = 0x08A63B2C
LOGO_COUNT = 4

# "sprites": animation, variant, tiles and palette of each, "words": the same of those that are words; "places": two numbers each
GAME_OVER = {
    "names": ("cursor", "face", "lives_sign", "lives", "lives", "continue", "yes", "no", "game_over"),
    "sprites": 0x08A67254,
    "words": 0x08A6727C,
    "places": 0x08A672CC,
}

# The small games: what is shown when the time is over. "looks": animation, variant, tiles and maybe palette of each, "words": the same of those that
# are words; "places": which look and where.
_LINE = ("line_left", "line", "line_right")
SMALL_GAMES = {
    "catch-korin": {
        "names": ("goku", "korin", "times", "caught", "caught", *["best"] * 6, *["unused"] * 3, *_LINE, "score", "high_score", "ranking", *["rank"] * 3),
        "looks": 0x08A66EAC,
        "words": 0x08A66F34, "first_word": 17,
        "places": 0x08A66FB4,
        "records": ("3B", 0x08A67010),
    },
    "rock-crushing": {
        "names": ("boulder", "points", "points", "boulders", "boulders", "stone", "points", "points", "stones", "stones", "zero", "times", *["score"] * 5,
                  "title", *["best"] * 12, "best_zero", *["unused"] * 3, *_LINE, "high_score", "ranking", *["rank"] * 3),
        "looks": 0x08A67014,
        "words": 0x08A6705C, "first_word": 12,
        "places": 0x08A67080,
        "records": ("3H", 0x08A671D0),
        # Some of the numbers beside the rocks get other digits than their looks say
        "variants": {1: 13, 2: 12, 6: 12, 7: 14},
        "times": 0x08A671D8,
    },
}

# Pictures in front of a menu's background. "row": one row of colours of a palette in the ROM; the title has its colours elsewhere.
MENU_PICTURES = {
    "title": {"entries": 0x08A63A80, "fades": 0x08A63AA0, "map_block": 0x1D, "row": (0, None)},
    "options": {"entries": 0x08A64328, "fades": 0x08A64338, "map_block": 0x14, "row": (14, 0x0879F5F4)},
    "long-choice": {"entries": 0x08A63F54, "fades": 0x08A63F64, "map_block": 0x14, "row": (14, 0x087A0500)},
}
MENU_PICTURE_TILES = 3

# What the menus are made of. "sprites": lists with rows of 20 bytes, name and how many of them; "places": two bytes each; "colours": two bytes each.
MENUS = {
    "background": {"sprites": [], "colours": {"picture": (0x0879FF70, 0x10)}},
    # The second half of the colours beside Goku's face, as long as he has not finished so many levels of his story
    "status": {"sprites": [], "colours": {"beginner": (0x08A38560, 0x10)}},
    "title": {
        "sprites": [(0x08A63AC8, {"sign": 1, "colours_only": 1})],
        "colours": {"picture": (0x0882186C, 0x30)},
    },
    "save-slots": {
        "sprites": [(0x08A65B38, {"title": 2, "arrows": 2, "hand": 1, "frames": 3, "names": 3, "confirm": 1, "difficulties": 3, "marks": 6,
                                 "play_time": 15, "buttons": 2})],
        "colours": {"sprites": (0x08A65E44, 0xA0)},
    },
    "main-menu": {
        "sprites": [(0x08A63788, {"title": 2, "unused": 1, "items": 6, "frames": 6, "buttons": 2})],
        "places": {"four_items": (0x08A63A6C, 4), "six_items": (0x08A63A74, 6)},
        # Only the first 16 are meant as colours. The original copies 256, and what lies behind them can be seen later: a fight writes READY with it.
        "colours": {"background": (0x08A48AF8, 0x100), "sprites": (0x08A638F0, 0xA0)},
    },
    # "lost" says that the other player is gone; "unused" is loaded but never shown
    "link": {"sprites": [(0x08A63B6C, {"waiting": 1, "unused": 1, "lost": 1})]},
    "options": {
        "sprites": [(0x08A6426C, {"title": 2, "hand": 1, "collection": 1, "sound_test": 1, "erase": 1, "buttons": 2})],
        "places": {"hand_at_two": (0x08A6446C, 2), "hand_at_three": (0x08A64470, 3), "two_lines": (0x08A64476, 2), "three_lines": (0x08A6447A, 3)},
        "colours": {"sprites": (0x08A6434C, 0x90)},
    },
    "boxes": {
        "sprites": [(0x08A63D60, {
            "hand": 1, "story_character": 2, "fight": 2, "extra": 4, "sound_test": 2, "arrow": 1, "erase_ask": 2, "erase_ask_again": 2, "erased": 1,
            "yes": 1, "no": 1, "digit": 1, "unused": 1}),
            (0x08A63F04, {"character_arrow": 1, "character_buttons": 2})],
        "places": {
            "hand_at_story_character": (0x08A6420B, 2), "hand_at_fight": (0x08A6420F, 2),
            "story_character": (0x08A64230, 2), "fight": (0x08A64234, 2),
            "hand_at_two_extras": (0x08A6421B, 2), "hand_at_three_extras": (0x08A6421F, 3), "hand_at_four_extras": (0x08A64225, 4),
            "two_extras": (0x08A64240, 2), "three_extras": (0x08A64244, 3), "four_extras": (0x08A6424A, 4),
            "hand_at_sound_test": (0x08A64252, 2), "sound_test": (0x08A64256, 2),
            "hand_at_erase": (0x08A6425A, 2), "erase_ask": (0x08A6425E, 2), "erase_ask_again": (0x08A64262, 2), "erased": (0x08A64266, 1)},
        "colours": {"figures": (0x08A65A8C, 16)},
    },
    "frame": {
        "sprites": [(0x08A63C70, {"parts": 9})],
    },
    "fighter-choice": {
        "sprites": [(0x08A646D4, {"fighters": 8, "frame": 1, "more_fighters": 2, "cursors": 2, "computer_cursor": 1, "locked": 1})],
        "places": {"fighters": (0x08A6481C, 8)},
        # The original copies 256 colours too; not all of them are meant as such
        "colours": {"sprites": (0x08A64834, 0x100)},
    },
    "health": {
        "sprites": [(0x08A65050, {"title": 1, "arrows": 2, "marks": 4, "word": 1})],
    },
    "fight-options": {
        "sprites": [(0x08A6517C, {"cursor": 1, "lines": 2, "stages": 6, "arrows": 4, "digits": 1, "no_end": 1})],
        "places": {"cursor": (0x08A652CD, 2)},
    },
    "versus": {
        "sprites": [(0x08A64484, {"stripes": 3, "sign": 1})],
        "colours": {"sprites": (0x08A644E8, 208)},
    },
    "versus-names": {
        "sprites": [(0x08A65028, {"plates": 2})],
    },
    "collection": {
        "sprites": [(0x08A652D8, {"title": 4})],
        "colours": {"sprites": (0x08A659CC, 0xB0)},
    },
    "level-status": {
        "sprites": [(0x08A65328, {"hand": 1, "entries": 2, "points_sign": 1, "lives": 2, "points": 9, "face": 1, "lives_sign": 1})],
        "places": {"hand": (0x08A65B34, 2)},
    },
    "collection-pages": {
        "sprites": [(0x08A6547C, {"text": 1}), (0x08A65490, {"arrows": 2, "pressed_arrows": 2, "cursor": 1, "number_sign": 3, "digits": 2, "things": 54})],
    },
}
NEW_GAME_WORD = 0x08A65FA6  # animation and variant of the words on an empty line of the saved games

# Those who can be chosen for a fight, in the order of the screen where that is done
FIGHTERS = {
    "count": 8,
    "numbers": 0x08A6482C,  # what the rest of the game calls them
    "sprites": {"figure": 0x08A64D78, "other_figure": 0x08A64EB8, "name": 0x08A64F60},
    # On each side: entry of the picture, 1 if it is mirrored, from where to where it comes, the row that its colours go to
    "pictures": {"left": (0x08A64A60, 0x08A64BE8, 0x08A64C38, 0x08A64AE0), "right": (0x08A64B28, 0x08A64BF0, 0x08A64C58, 0x08A64BA8)},
    "colours": (0x08A64AE0, 0x08A64B20),  # address in every second word, and which of its rows
    "other_colours": 0x08D6FE2C,
}
# Scenes: entries of the pictures, how each comes and goes, a list with the address of its colours in every second word, how many
# A row of colours that many scenes share
SCENE_SHARED_ROW = 0x08A48AF8
SCENES = {
    "beginning": {
        "pictures": {"entries": 0x08A4E048, "fades": 0x08A4E088, "colours": 0x08A4E2D8, "count": 3},
        "colours": {"flicker_dark": (0x08A4E0D8, 128), "flicker_bright": (0x08A4E1D8, 128)},
    },
    "28": {
        "pictures": {"entries": 0x08A4A3C8, "fades": 0x08A4A3E8, "all_colours": 0x087D023C, "count": 1},
        "pictures_in_turn": {"entries": 0x08A4A410, "fades": 0x08A4A4C0, "colours": 0x08A4A59C, "count": 10, "mirrored": (5, 8, 9)},
    },
    "lessons": {
        "pictures": {"entries": 0x08A4E480, "fades": 0x08A4E4A0, "all_colours": 0x087D91A0, "count": 1, "map_block": 3},
        "pictures_in_turn": {"entries": 0x08A4E4C8, "fades": 0x08A4E4E8, "colours": 0x08A4E51C, "count": 1},
    },
}
# Scene 2: before the Kamehameha, the Kamehameha itself, and after it. The pictures of scene 3 come next in the same lists.
def _fire_mountain(single, first_in_turn, count, **more):
    return {
        **({} if single is None else {
            "pictures": {"entries": 0x08A4870C + single * 16, "fades": 0x08A4892C + single * 20, "colours": 0x08A4875C + single * 8, "count": 1,
                         "map_block": 30 if single == 0 else 14},
        }),
        "pictures_in_turn": {
            "entries": 0x08A4877C + first_in_turn * 16, "fades": 0x08A48990 + first_in_turn * 20, "colours": 0x08A4889C + first_in_turn * 8, "count": count, **more,
        },
    }


SCENES["2-before"] = _fire_mountain(0, 0, 3)
SCENES["2-kamehameha"] = {**_fire_mountain(None, 3, 4, map_blocks={3: 28}), "colours": {"flash": (0x087E9CCC, 16)}}
SCENES["2-after"] = _fire_mountain(1, 7, 3)
SCENES["3"] = {
    "pictures": {"entries": 0x08A4870C + 3 * 16, "fades": 0x08A4892C + 3 * 20, "colours": 0x08A4875C + 3 * 8, "count": 1},
    "pictures_in_turn": {"entries": 0x08A4877C + 11 * 16, "fades": 0x08A48990 + 11 * 20, "colours": 0x08A4889C + 11 * 8, "count": 6},
}
SCENES["69"] = {
    "pictures": {"entries": 0x08A4DC6C, "fades": 0x08A4DC94, "colours": 0x08A4DC8C, "count": 1},
    "pictures_in_turn": {"entries": 0x08A4DCF8, "fades": 0x08A4DCBC, "colours": 0x08A4DD28, "count": 2},
}
SCENES["70"] = {
    "pictures": {"entries": 0x08A4DD38, "fades": 0x08A4DD90, "colours": 0x08A4DD78, "count": 3},
    "pictures_in_turn": {"entries": 0x08A4DE58, "fades": 0x08A4DDE0, "colours": 0x08A4DEB8, "count": 5},
}
# The last blow in the middle of it. The second and the third picture lie in front of the first.
SCENES["70-blow"] = {
    "pictures": {"entries": 0x08A4DEE0, "fades": 0x08A4DF38, "colours": 0x08A4DF20, "count": 3, "map_blocks": {1: 28, 2: 28},
                 "tiles_blocks": {2: 2}},
    "colours": {"sky": (0x087CDD6C, 16)},
}
SCENES["73"] = {
    "pictures": {
        "entries": 0x08A4C3D8, "fades": 0x08A4C460, "colours": 0x08A4C438, "count": 5,
        "more_colours": {0: (0x08A4C5B0, 0, 1), 2: (0x08A4C5B0, 3), 4: (0x08A4C5B0, 4)},
    },
    "pictures_in_turn": {"entries": 0x08A4C550, "fades": 0x08A4C4D8, "colours": 0x08A4C5B0, "count": 5},
}
# Scenes that share their code. Each word is a table with an address for each of the scenes, "count" one with a byte for each.
# "all": all have the same. "mirrored" (numbers of pictures), "map_blocks" (where a picture has its map) and "colours" are by scene.
SCENE_GROUPS = [
    {
        "scenes": (51, 52, 74, 53, 54, 75),
        "pictures": {"entries": 0x08A4D7C0, "fades": 0x08A4D7D8, "colours": 0x08A4D838, "count": 0x08A4D856},
        "pictures_in_turn": {"entries": 0x08A4D7F0, "fades": 0x08A4D808, "colours": 0x08A4D820, "count": 0x08A4D850, "mirrored": {54: (2,)}},
    },
    {
        "scenes": (33, 35),
        "pictures": {"entries": 0x08A4CA70, "fades": 0x08A4CA78, "colours": 0x08A4CA98, "count": 0x08A4CAA2, "map_blocks": {35: {3: 22, 5: 22}}},
        "pictures_in_turn": {"entries": 0x08A4CA80, "fades": 0x08A4CA88, "colours": 0x08A4CA90, "count": 0x08A4CAA0, "mirrored": {33: (0, 2)}},
        "colours": {35: {"gas": (0x08A4A360, 16)}},
    },
]
SCENE_GROUPS.append(
    {
        "scenes": (29, 31, 32, 36, 37, 38, 39, 40, 41, 46, 59, 60, 61),
        "pictures": {
            "entries": 0x08A4B7B0, "fades": 0x08A4B7E4, "colours": 0x08A4B8B4, "count": 0x08A4B8F5,
            "map_blocks": {scene: {0: 3} for scene in (37, 38, 39, 40)},
            # These pictures also load the colours of two of the others, whose list this is
            "more_colours": {41: {0: (0x08A4B880, 3, 4), 2: (0x08A4B880, 3, 4)}},
        },
        # Two lists have one more, which has no picture and never comes
        "pictures_in_turn": {
            "entries": 0x08A4B818, "fades": 0x08A4B84C, "colours": 0x08A4B880, "count": 0x08A4B8E8, "counts": {29: 6, 46: 2},
            "mirrored": {31: (2, 3), 40: (1,)},
        },
        "colours": {60: {"halo": (0x08A4B9B0, 16)}, 61: {"halo": (0x08A4B9B0, 16)}},
    }
)
SCENE_GROUPS += [
    {
        "scenes": (47, 50),
        "pictures": {"entries": 0x08A4DBD4, "fades": 0x08A4DBDC, "colours": 0x08A4DBFC, "count": 0x08A4DC06},
        "pictures_in_turn": {"entries": 0x08A4DBE4, "fades": 0x08A4DBEC, "colours": 0x08A4DBF4, "count": 0x08A4DC04, "counts": {47: 5}},
    },
    {
        "scenes": (57, 58),
        "pictures": {"entries": 0x08A4CE00, "fades": 0x08A4CE08, "colours": 0x08A4CE28, "count": 0x08A4CE32, "counts": {58: 1}},
        "pictures_in_turn": {"entries": 0x08A4CE10, "fades": 0x08A4CE18, "colours": 0x08A4CE20, "count": 0x08A4CE30, "counts": {58: 8}, "mirrored": {57: (1, 2)}},
    },
    {
        "scenes": (64, 65, 66),
        # One takes the colours of another from two bytes too far on, a mistake of the original
        "pictures": {
            "entries": 0x08A4C330, "fades": 0x08A4C33C, "colours": 0x08A4C36C, "count": 0x08A4C37B, "counts": {66: 1},
            "more_colours": {65: {5: (0x08A4C360, (12, 2), 13)}},
        },
        "pictures_in_turn": {"entries": 0x08A4C348, "fades": 0x08A4C354, "colours": 0x08A4C360, "count": 0x08A4C378},
    },
]
SCENE_GROUPS += [
    {
        "scenes": (5, 12, 13, 20),
        "pictures": {
            "entries": 0x08A49A98, "fades": 0x08A49AA8, "colours": 0x08A49AE8, "count": 0x08A49B08, "map_blocks": {n: {0: 30} for n in (5, 12, 13, 20)},
        },
        "pictures_in_turn": {"entries": 0x08A49AB8, "fades": 0x08A49AC8, "colours": 0x08A49AD8, "count": 0x08A49B04, "mirrored": {20: (1,)}},
    },
    {
        "scenes": (6, 8, 10, 14, 16, 18, 7, 9, 11, 15, 17, 19),
        "pictures": {"all": {"entries": 0x08A4A0C8, "fades": 0x08A4A0E8, "all_colours": 0x087B8C64, "count": 1}},
        "pictures_in_turn": {"entries": 0x08A4A134, "fades": 0x08A4A164, "colours": 0x08A4A194, "count": 0x08A4A1C4},
    },
]
# The ending
ENDING = {
    "pictures": (0x08A67350, 22),
    "names": (0x08A67400, 5),
    "note": 0x08A6740A,  # what the one who has finished the story for the first time is told
    "sprites": {"goku": 0x08A672F0, "krillin": 0x08A67320},
    "rider": {"goku": 0x08D701B8, "krillin": 0x08D701C4},
    "pauses": {"rider": 0x08A6740C, "far": 0x08A6741C},
}
# What the game shows before its title
OPENING = {
    "times": (0x08A4E438, 34),
    "pictures": (0x08A4E33C, 15),
    "own_picture": 0x08A4E338,  # stands for number -1
    "first_scroll": 11,
    "scrolls": (0x08A4E3F0, 4),
    "sprites": (0x08A4E2F0, 9),
    "stripes": {"name": "opening/stripes", "entry": 10, "blues": (0x08A4E42E, 8), "cells": (0x08A4E424, 10), "fills": (0x08A4E400, 18)},
}
# The map of the world. "stories": who travels, with the ways between the places, what the places start, and how far the story is
WORLD_MAP = {
    "pictures": (105, 106, 107, 108),
    "sprites": (0x08A65FBC, 31),
    "figures": 0x08A660B4,
    "names": 0x08A660C4,
    "entries": (0x08A66130, 17),
    "next_scenes": 0x08A665C0,
    "next_scenes_by_choice": (11, 0x08A665D1),
    "paths": (0x08A66890, 22),
    "stories": {
        "goku": {"places": 0x08A66D14, "goals": 0x08A663E8, "progress": (0x08A661FC, 19)},
        "krillin": {"places": 0x08A66DE0, "goals": 0x08A66490, "progress": (0x08A662E0, 18)},
        "free": {"places": 0x08A66DE0, "goals": 0x08A66538},
    },
}
# Texts: addresses of the languages of each book, there the addresses of up to 256 texts
TEXT_BOOKS = 0x08D4CBA4
TEXT_BOOK_COUNT = 20
TEXT_BOOK_NAMES = {18: "new-things", 19: "lessons"}
TEXT_LANGUAGE = 2  # of seven
LETTERS = 0x08A4E524
LETTER_FORM = "HBBBB"  # animation, variant, tiles, pixels before it, width
LETTER_NAMES = letters.LATIN
SOUND_TEST = {"songs": (0x08A63F78, 26), "sounds": (0x08A63FAC, 157)}
# The characters in the order in which a player goes through them
CHARACTERS = 0x08A4169C
CHARACTER_COUNT = 29
CHARACTER_FIGURES = 0x08D2BD24  # by character: address of animation and variant
CHARACTER_SHIFTS = 0x08A641CC
# The levels: which map with which colours stands before which background with which colours, and what those are made of
LEVELS = {
    "entries": (0x08A47BAC, 169),
    "maps": (0x08A474E4, 164),
    "map_colours": 0x08A47774,
    "backs": (0x08A47A04, 53),
    "back_colours": 0x08A47AD8,
    "shapes": (0x08823448, 256),
    "shape_rows": 0x08823C48,
    "finds": (0x089D16D4, 45),  # things that can be collected once, and the numbers under which the saved game knows them
}

# Fights of two. Pictures of the stages: tables with an address, or a number of palettes, for each stage
FIGHT_STAGES = {
    "count": 6,
    "near_tiles": 0x08D2CADC, "near_cells": 0x08D2CAAC, "near_colours": 0x08D2CB24, "near_palettes": 0x08D2CB3C,
    "far_tiles": 0x08D2CAF4, "far_cells": 0x08D2CAC4, "far_colours": 0x08D2CB0C, "far_palettes": 0x08D2CB42,
}
FIGHT_SHAKES = (0x08D2CA84, 0x08D2CAA4, 8)
FIGHTER_SHAPES = 0x08D2CB48  # for each character on the ground, then in the air
FIGHTER_COUNT = 11
FIGHTER_FLASHES = 0x08D2CCB8
# Variants, animations, room, and how many
FIGHT_EFFECTS = (0x08D3840C, 0x08D38480, 0x08D38548, 80)
FIGHT_BARS = {"health_colours": (0x08D2C240, 7), "name_widths": 0x08D2C140}
# Pieces: how many, then animations, variants, columns and rows, each with the form of its numbers
FIGHT_PAUSE_MENU = (16, ("H", 0x08D2C034), ("H", 0x08D2BFF6), ("H", 0x08D2BFB6), ("H", 0x08D2BFD6))
FIGHT_PAUSE_QUESTION = (25, ("H", 0x08D2C0F0), ("H", 0x08D2C0A2), ("b", 0x08D2C070), ("b", 0x08D2C089))
FIGHT_SETUPS = {"story": (0x08D413A0, 132), "songs": (0x08A47E56, 6), "styles": (0x08D2BF74, 3)}
# What the characters can do; `speeds`: nine numbers each
FIGHTER_SHEETS = {
    "abilities": 0x08D2C498, "normal": 0x08D2C384, "special": 0x08D2C39A, "common_speeds": (0x08D2C4F0, 17), "speeds": 0x08D391A4,
    "blows": 0x08D2D734, "blows_in_air": 0x08D2D760,
    "charge": {"begins": (0x08D2C66A, "B"), "goes_on": (0x08D2C675, "B"), "effect": (0x08D2C4C4, "i"), "x": (0x08D2C878, "h"), "y": (0x08D2C88E, "h")},
    "storm": {"begins": (0x08D2C414, "i"), "goes_on": (0x08D2C440, "i"), "ends": (0x08D2C46C, "i"), "steps": (0x08D2C8AF, "b")},
    "wins_after": 0x08D2C8A4,
    "charge_sounds": 0x08D2C84C,
    # Where the first frame of each picture is; the frames lie before the table
    "moves": (0x08D2C3DC, (48, 48, 48, 48, 48, 48, 49, 48, 48, 48, 48)), "special_moves": (0x08D2C3B0, (35, 36, 26, 22, 32, 31, 27, 22, 5, 7, 16)),
    # Pictures (15) and places (10), both by the five ways to aim. Krillin takes the places of Goku
    "waves": {0: (0x08D2C680, 0x08D2C68F), 1: (0x08D2C699, 0x08D2C6A8), 5: (0x08D2C6B2, 0x08D2C68F), 4: (0x08D2C6C1, 0x08D2C6D0), 2: (0x08D2C6DA, 0x08D2C6E9),
              3: (0x08D2C6F3, 0x08D2C702), 6: (0x08D2C70C, 0x08D2C71B), 7: (0x08D2C725, 0x08D2C734), 10: (0x08D2C73E, 0x08D2C74D)},
    "great_attack_speeds": (0x08D394C0, 5), "nams_box": 0x08D3951A,
}
# The computer as an opponent; there are more styles than the fights use
FIGHT_COMPUTER = {"choices": (0x08D4A208, 61), "styles": (0x08D4A8B8, 33), "rows": (0x08D4C828, 0x08D4C92C, 65), "great_attacks": (0x08D4CADC, 3)}
FIGHTER_VOICES = (0x08D2C7E4, 8)  # the others have none
# What is in the levels. "looks": the animations of each kind by the step it is in. "figures": the figure for each of its colours. "paths": how it moves by itself. "flickers": colours that change
THINGS = {
    "kinds": 100,
    "health": 0x08A442B4,
    "defence": 0x08A44EB4,
    "points": {"enemies": (0x08A45194, 24), "bosses": (0x08A451C4, 24)},
    "strikes": (0x08A44818, 141),
    "hovering": (0x08A45D52, 4),
    "shaking": (0x08A384D0, 9),
    "burst": (0x08A47268, 10),
    "numbers": {"pterosaur-swing": (0x08A452DC, 8), "yamcha-holds": (0x08A458F0, 10)},
    "finds_in_rocks": (0x08A671DE, 2),
    "looks": {
        "goku-enemy": (0x08A41A04, 85), "goku-enemy-pole": (0x08A41B74, 85), "krillin-enemy": (0x08A41CC8, 85),
        "giran": (0x08A433F0, 60), "soldier": (0x08A451F4, 21),
        "soldier-2": (0x08A45248, 21), "pterosaur": (0x08A452A8, 13), "wolf": (0x08A453D0, 16), "robot": (0x08A45418, 24),
        "bandit": (0x08A4549C, 19), "bandit-2": (0x08A454E8, 19), "air-car": (0x08A45534, 16), "drone": (0x08A4557C, 11),
        "idle-wolf": (0x08A455B0, 16), "imp": (0x08A455F8, 19), "metal-man": (0x08A4564C, 17), "bat": (0x08A45694, 11), "boulder": (0x08A456C4, 4),
        "stone": (0x08A456D4, 3), "demon": (0x08A456E0, 20), "bear-thief": (0x08A4573C, 20), "yamcha": (0x08A4583C, 32),
        "yamcha-grab-box": (0x08A458E4, 3), "ninja": (0x08A45970, 30), "metal-boss": (0x08A45B14, 17), "buyon": (0x08A45B6C, 21),
        "buyon-grab-box": (0x08A45BC0, 4), "ice-block": (0x08A45C18, 19), "blue": (0x08A45C64, 42), "round-robot": (0x08A45D5C, 30),
        "round-robot-part-1": (0x08A45DD4, 30), "round-robot-hit-box": (0x08A45E50, 3), "walker-robot": (0x08A45F48, 21), "devil": (0x08A46028, 36),
        "pirate-robot": (0x08A460CC, 28), "giant-missile": (0x08A46174, 32), "winged-demon": (0x08A46250, 26), "big-demon": (0x08A46308, 18),
        "battle-jacket": (0x08A463D0, 32), "collect-item": (0x08A465EC, 31), "collect-item-sprite": (0x08A46668, 31),
        "unlock-item": (0x08A466E4, 60), "spy-camera": (0x08A47058, 7), "spy-camera-2": (0x08A47074, 4), "turtle": (0x08A471D4, 3),
        "old-man": (0x08A4724C, 3), "pilaf": (0x08A47258, 14), "shu": (0x08A47290, 11), "mai": (0x08A472BC, 12), "platform": (0x08A472EC, 2),
        "cloud-rider": (0x08A472F4, 1), "korin": (0x08A47084, 7), "tien": (0x08A472F8, 4), "piccolo": (0x08A4735C, 5), "puar": (0x08A473DC, 5), "spikes": (0x08A474C8, 7),
        "item-energy-1": (0x08A4657C, 1), "item-energy-2": (0x08A46580, 1), "item-energy-3": (0x08A46584, 1), "item-energy-4": (0x08A46588, 1),
        "item-charge": (0x08A4658C, 1), "item-invincible": (0x08A46590, 1), "item-life": (0x08A46594, 2), "item-time": (0x08A4659C, 1),
        "item-points": (0x08A465A0, 1),
    },
    "flickers": {
        "player-1": 0x08A41558, "player-2": 0x08A4158C, "player-3": 0x08A4159C, "robot": 0x08A45480, "bear-thief": 0x08A4578C, "yamcha-1": 0x08A458BC,
        "yamcha-2": 0x08A458D0, "metal-boss": 0x08A45B58, "blue": 0x08A45D0C, "round-robot-1": 0x08A45E5C, "round-robot-2": 0x08A45E70,
        "walker-robot-1": 0x08A46000, "walker-robot-2": 0x08A46014, "devil": 0x08A460B8, "pirate-robot": 0x08A4613C, "giant-missile-1": 0x08A461F4,
        "giant-missile-2": 0x08A46208, "winged-demon": 0x08A462B8, "big-demon": 0x08A46350, "battle-jacket": 0x08A46450, "krillin-1": 0x08A46464,
        "krillin-2": 0x08A46478, "goku-1": 0x08A46540, "goku-2": 0x08A46554, "energy": 0x08A465A4, "item": 0x08A465D0,
    },
    "figures": {
        "soldier": (0x08A4529C, 6), "pterosaur": (0x08A453C4, 6), "wolf": (0x08A45410, 4), "robot": (0x08A45478, 4), "bandit": (0x08A45494, 2),
        "bandit-2": (0x08A45498, 2), "air-car": (0x08A45574, 4), "drone": (0x08A455A8, 4), "idle-wolf": (0x08A455F0, 4), "imp": (0x08A45644, 4),
        "metal-man": (0x08A45690, 2), "bat": (0x08A456C0, 2), "demon": (0x08A45730, 4), "bear-thief": (0x08A45738, 2),
        "round-robot": (0x08A45E4C, 2), "walker-robot": (0x08A45FFC, 2),
    },
    "paths": {
        "pterosaur": (0x08A452EC, 8), "pterosaur-dive": (0x08A4534C, 10), "bear-thief-intro": (0x08A457A0, 8), "bear-thief-intro-2": (0x08A45800, 2),
        "bear-thief-intro-3": (0x08A45818, 3), "yamcha-intro": (0x08A45928, 6), "ninja-intro": (0x08A459E8, 2), "ninja-intro-2": (0x08A45A00, 5),
        "ninja-intro-3": (0x08A45A3C, 3), "ninja-intro-4": (0x08A45A60, 8), "ninja-intro-5": (0x08A45AC0, 7), "buyon-intro": (0x08A45BD0, 6),
        "blue-intro": (0x08A45D20, 4), "round-robot-leave": (0x08A45EAC, 5), "walker-robot-leave": (0x08A45F18, 4),
        "walker-robot-dash": (0x08A45F9C, 8), "giant-missile-intro": (0x08A46214, 3), "giant-missile-intro-2": (0x08A46238, 2),
        "winged-demon-end": (0x08A462CC, 5), "big-demon-intro": (0x08A46364, 6), "big-demon-intro-2": (0x08A463AC, 3),
        "krillin-leave": (0x08A4648C, 2), "krillin-leave-3": (0x08A464A4, 2), "krillin-leave-4": (0x08A464BC, 4), "krillin-leave-2": (0x08A464EC, 2),
        "krillin-intro": (0x08A46504, 5), "turtle": (0x08A471E0, 4), "turtle-2": (0x08A47210, 5), "tien": (0x08A47308, 4), "tien-2": (0x08A47338, 3),
        "piccolo": (0x08A47370, 4), "piccolo-2": (0x08A473A0, 5), "puar-intro": (0x08A473F0, 13), "puar-intro-2": (0x08A4748C, 5),
    },
}

# What the levels do besides: where the player stands when a scene begins a level, which scenes begin which levels (the levels of both stories, then the entry of the
# scenes of the boss parade), and the boss parade itself
LEVEL_COURSE = {
    "scene_places": (0x08A43E58, 85), "parade_levels": (0x08A467D4, 16), "parade_scenes": (0x08A467E4, 20),
    "first_scenes": {(2, 87): 0, (59, 92): 1, (7, 93): 2, (14, 99): 3, (24, 114): 4, (31, 123): 7, (37, 131): 9, (52, 147): 12, (61, 148): 13, (53, 149): 14,
                     (42, 137): 16, (71, 117): 17, (0, 85): 18},
}

# The enemies of the small game with small fry: the list, and the sets of four that help a strong one
WAVES = {"on-the-clock": {"all": (0x08A46958, 38), "helpers": (0x08A467F8, 2)}, "endless": {"all": (0x08A46A88, 186), "helpers": (0x08A46838, 9)}}

# Korin: numbers and chances for each of his six strengths. Those for chances come in the order in which he tries them.
KORIN = {
    "numbers": 0x08D70008, "chances": 0x08D6FE4C, "trembling": (0x08A470A0, 36), "strengths": 6,
    "single": {"standing_shadows": 0, "flying": 1, "rest": 2, "flight": 3},
    "ranges": {"waits": 4, "shadow_height": 6, "run_speed": 8, "run_lift": 10, "high_run_speed": 12, "high_run_lift": 14, "hop_speed": 16, "hop_lift": 18, "own_x": 20,
               "own_y": 22, "own_speed": 24, "own_lift": 26, "shadow_x": 28, "shadow_y": 30, "shadow_speed": 32, "shadow_lift": 34},
    "runs_high": 66,
    "choices": {
        **{name: {"hop": at, "run_past": at + 1, "fly": at + 3, "run_away": at + 2, "wait": at + 4} for name, at in
           (("waited", 0), ("waited-far", 5), ("waited-very-far", 10))},
        **{name: {"nothing": at + 4, "hop": at, "run_away": at + 2, "run_past": at + 1, "vanish": at + 3} for name, at in
           (("waits", 15), ("waits-not-far", 20), ("waits-far", 25), ("waits-very-far", 30))},
        "hopped": {"fall": 35, "vanish_in_air": 36}, "hops-at-wall": {"nothing": 68, "hop": 69, "turn": 70},
        "falls": {"vanish_in_air": 38}, "falls-far": {}, "falls-at-wall": {"nothing": 71, "hop": 72, "turn": 73},
        **{name: {"vanish": at + 2, "hop": at + 1, "run_past": at} for name, at in (("runs-at-wall", 40), ("runs-past-at-wall", 51))},
        **{name: {"run_away": at, "run_past": at + 1, "hop": at + 2, "wait": at + 3} for name, at in
           (("ran", 43), ("ran-far", 47), ("ran-past", 54), ("ran-past-not-far", 58), ("ran-past-far", 62))},
    },
}

# How the picture of a level shakes, and how it flashes
SHOCKS = {
    "shakes": {"weak": (0x08A41110, 8), "usual": (0x08A4112C, 14), "strong": (0x08A41148, 18), "to-all-sides": (0x08A4116C, 24)},
    "flashes": {"usual": 0x08A4119C, "hit": 0x08A411A4, "hit-hard": 0x08A411AC, "demon-bursts": 0x08A411C4},
}

# The player in the levels: speeds of the 30 characters (a table for each), the animations of their moves, and what Goku's pole and the boxes that catch enemies look like.
# "holds": the steps from pain to pain for somebody who is held; a negative one lets him go
PLAYER = {
    "speeds": {"run_step": 0x08A416BA, "brake": 0x08A416F6, "run": 0x08A41732, "air_step": 0x08A4176E, "air_brake": 0x08A417AA, "air": 0x08A417E6, "dash_step": 0x08A41822,
               "dash": 0x08A4185E, "dash_begins": 0x08A4189A, "dash_time": 0x08A418D6, "jump": 0x08A41912, "high_jump": 0x08A4194E, "gravity": 0x08A4198A, "fall": 0x08A419C6},
    "looks": 0x08D2BD24, "last_looks": 74,
    "pole": (0x08A41B74, 177), "catches": (0x08A41B64, 4), "follow_up_catches": (0x08A41B58, 3),
    "holds": {"follow_up": (0x08A4156C, 2), "catch": (0x08A41570, 2), "grab": (0x08A41574, 11)},
}

# The talks inside of levels, by the number of the scene. "boxes" and "waits": the box of each text and the steps before it. "x", "y": the upper left corner of each box, "tails": where
# the tail of the bubble is, that points to the speaker; it is "mirrored" in these boxes, and in "above" the speaker is above the picture
TALKS = {
    4: {"first_text": 0, "texts": 9, "boxes": 0x08A48B48, "waits": 0x08A48B52, "x": 0x08A48B68, "y": 0x08A48B6A, "tails": 0x08A48B6C, "picture": 0x08A48B70, "mirrored": (0,)},
    27: {"first_text": 0, "texts": 8, "boxes": 0x08A48EE4, "waits": 0x08A48EEE, "x": 0x08A48F02, "y": 0x08A48F05, "tails": 0x08A48F08, "picture": 0x08A48F10, "mirrored": (0,)},
    30: {"first_text": 10, "texts": 3, "boxes": 0x08A491CC, "waits": 0x08A491D8, "x": 0x08A491F0, "y": 0x08A491F4, "tails": 0x08A491F8, "picture": 0x08A49200, "mirrored": (0, 2, 3)},
    34: {"first_text": 8, "texts": 10, "boxes": 0x08A48F58, "waits": 0x08A48F62, "x": 0x08A48F78, "y": 0x08A48F7B, "tails": 0x08A48F7E, "picture": 0x08A48F84, "mirrored": (0,)},
    44: {"first_text": 16, "texts": 8, "boxes": 0x08A48D0C, "waits": 0x08A48D14, "x": 0x08A48D2A, "y": 0x08A48D2D, "tails": 0x08A48D30, "picture": 0x08A48D38, "mirrored": (0,), "above": (2,)},
    45: {"first_text": 24, "texts": 5, "boxes": 0x08A48D80, "waits": 0x08A48D86, "x": 0x08A48D9C, "y": 0x08A48D9F, "tails": 0x08A48DA2, "picture": 0x08A48DA8, "mirrored": (1,)},
    49: {"first_text": 10, "texts": 8, "boxes": 0x08A48C8C, "waits": 0x08A48C94, "x": 0x08A48CA6, "y": 0x08A48CA9, "tails": 0x08A48CAC, "picture": 0x08A48CB4, "mirrored": (1, 2)},
    55: {"first_text": 0, "texts": 1, "boxes": 0x08A48E38, "x": 0x08A48E3A, "y": 0x08A48E39, "picture": 0x08A48DF0, "mirrored": (0,), "tail": 80},
    62: {"first_text": 0, "texts": 11, "boxes": 0x08A49064, "waits": 0x08A49070, "x": 0x08A49088, "y": 0x08A4908C, "tails": 0x08A49090, "picture": 0x08A49098, "mirrored": (0, 2, 3)},
    63: {"first_text": 11, "texts": 4, "boxes": 0x08A490E0, "waits": 0x08A490E4, "x": 0x08A490EE, "y": 0x08A490F1, "tails": 0x08A490F4, "picture": 0x08A490FC, "mirrored": (1,)},
    67: {"first_text": 0, "texts": 13, "boxes": 0x08A49144, "waits": 0x08A49152, "x": 0x08A49170, "y": 0x08A49175, "tails": 0x08A4917A, "picture": 0x08A49184, "mirrored": (0, 3)},
    79: {"first_text": 12, "texts": 8, "boxes": 0x08A48BB8, "waits": 0x08A48BC0, "x": 0x08A48BD6, "y": 0x08A48BDA, "tails": 0x08A48BDE, "picture": 0x08A48BE8, "mirrored": (1, 2, 3)},
    80: {"first_text": 20, "texts": 3, "boxes": 0x08A48C30, "waits": 0x08A48C34, "x": 0x08A48C3C, "y": 0x08A48C3E, "tails": 0x08A48C40, "picture": 0x08A48C44, "mirrored": (1,)},
    81: {"first_text": 1, "texts": 1, "boxes": 0x08A48E3C, "waits": 0x08A48E3E, "x": 0x08A48E42, "y": 0x08A48E45, "tails": 0x08A48E48, "picture": 0x08A48E50},
    82: {"first_text": 0, "texts": 18, "boxes": 0x08A48FCC, "waits": 0x08A48FDE, "x": 0x08A49006, "y": 0x08A4900B, "tails": 0x08A49010, "picture": 0x08A4901C, "mirrored": (0, 3)},
    84: {"first_text": 17, "texts": 5, "boxes": 0x08A49248, "waits": 0x08A49250, "x": 0x08A4925E, "y": 0x08A49261, "tails": 0x08A49264, "picture": 0x08A4926C, "mirrored": (1, 2)},
}
TALK_COLOURS = (0x087ECA18, 16)
AFTER_SKIPPED_TALKS = 0x08A43E58  # where the player stands then, for each scene; no place: up to 1
TALKS_WITHOUT_TEXT = (43, 56, 83)
FALLING_PIECES = (0x08A48CFC, 8)  # in talk 49, beside the player

# The beams of the fights: tiles, colours and size of each picture by family and number, and how long they fly.
# The tiles have a byte for each pixel
BEAM_PICTURES = {
    "1-1": 0x0875A450, "1-2": 0x0875BC38, "1-3": 0x0875C1F4, "1-4": 0x0875C7B0, "1-5": 0x0875CB2C, "1-6": 0x0875CDE8, "1-7": 0x0875CFA4,
    "2-1": 0x0875D6A0, "2-2": 0x0875DD9C, "2-3": 0x0875E498, "3-1": 0x0875A94C, "3-2": 0x0875AE48, "3-3": 0x0875B1C4, "3-4": 0x0875B540,
    "3-5": 0x0875B67C, "4-1": 0x08756178, "4-2": 0x08756AF4, "4-3": 0x08757470, "4-4": 0x08757DEC, "4-5": 0x08758768, "4-6": 0x08759064,
    "4-7": 0x08759860, "4-8": 0x08759C5C, "4-9": 0x0875A058, "4-10": 0x0875A194, "5-1": 0x0875E614, "5-2": 0x0875E950, "5-3": 0x0875EDCC,
    "5-4": 0x0875EF88, "5-5": 0x0875F184, "6-1": 0x0875F380, "6-2": 0x0875F83C, "6-3": 0x0875FD38, "6-4": 0x0875FF34, "6-5": 0x08760130,
    "7-1": 0x0876032C, "7-2": 0x08760828, "7-3": 0x08760DA4, "7-4": 0x08761220, "7-5": 0x0876171C, "7-7": 0x08761C94, "7-8": 0x08761E90,
    "8-1": 0x0876214C, "8-2": 0x08762748, "8-3": 0x08762EC4, "8-4": 0x087633C0, "8-5": 0x0876397C, "8-6": 0x08763DF8, "8-7": 0x087642F4,
    "8-9": 0x087648AC, "8-10": 0x08764AA8, "13-1": 0x08764C24, "13-3": 0x087654DC, "13-4": 0x08765DD8, "13-5": 0x08766754, "13-6": 0x08767050,
    "13-7": 0x0876754C, "13-8": 0x08767A48, "18-1": 0x0876E360, "18-2": 0x0876EBDC, "20-1": 0x0876EE18, "20-2": 0x0876F0D4, "20-3": 0x0876F350,
    "21-1": 0x08A48208, "22-1": 0x08767D84, "22-2": 0x08768300, "22-3": 0x08768B7C, "22-4": 0x08769AF8, "22-5": 0x0876ABB4, "22-6": 0x0876BF70,
    "22-7": 0x0876D0EC,
}
BEAM_TIMES = 0x08D3922C  # four tables with four times for each character
BEAM_MOST_TIMES = (17, 0x08D3938C, 6)  # of the great attacks
