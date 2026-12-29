"""The Japanese version, the oldest one. It has one language and does without lists by language."""
import letters
from editions.edition import FIRST_NEW_ANIMATION, Animations, Edition
from places import PICTURE_NAMES

# From this address of the USA version on: how much further things lie
_SHIFTS = (
    (0x0811855C, -0x11BC), (0x08756178, 0xF434), (0x0882186C, 0xEAD8), (0x0882323C, 0xE590),
    (0x08823448, 0xE588), (0x08A40334, 0xE5C8), (0x08A40788, 0xE588), (0x08A40E24, 0xE508),
    (0x08A4DC6C, 0xE598), (0x08A63788, 0x33130), (0x08A638F0, 0x33120), (0x08A63B2C, 0x33218),
    (0x08A63B6C, 0x331F0), (0x08A63C70, 0x33360), (0x08A63F04, 0x33350), (0x08A63F54, 0x3333C),
    (0x08A63FAC, 0x3333E), (0x08A641CC, 0x3333C), (0x08A644E8, 0x33328), (0x08A6481C, 0x33314),
    (0x08A65028, 0x3331C), (0x08A6517C, 0x33308), (0x08A652CD, 0x332F8), (0x08A659CC, 0x332C8),
    (0x08A65E44, 0x332D0), (0x08A65FBC, 0x332BC), (0x08D2BD24, 0x41288), (0x08D2BF74, 0x41250),
    (0x08D2C140, 0x41194), (0x08D2C240, 0x410C0), (0x08D38480, 0x410A2), (0x08D38548, 0x41086),
    (0x08D391A4, 0x41088),
)

# Its animations. One is never shown and missing in the USA version, and so are some variants; the words are in another order
_LETTERS = range(FIRST_NEW_ANIMATION + 161, FIRST_NEW_ANIMATION + 164)
NUMBERS = [*range(21), None, *range(21, 64), *range(68, 164), *_LETTERS, *range(165, 201), 210, *range(201, 205), 211, *range(205, 210), 213]
# By the number here: for each variant of the USA version the one here
VARIANTS = {
    11: [*range(17), *range(18, 27)], 14: [*range(16), *range(17, 26)], 15: [*range(18)], 18: [*range(21)], 19: [*range(18)], 22: [*range(17), *range(18, 27)], 23: [*range(18)],
    28: [*range(20), 22], 31: [*range(20)], 32: [*range(21)],
    202: [0, 1, 2, 0, 3, 4, 5, 0],  # without CHOOSE LANGUAGE
    208: [*range(9), *range(12, 21)],
}
# The first pictures that are shown, and none of the two of the American publishers
PICTURES = {number: name for number, name in PICTURE_NAMES.items() if number < 118} | {118: "logos/banpresto", 119: "logos/legal"}


def pause(menu, question):
    """The box in a fight. `menu`, `question`: addresses of variants, columns and rows"""
    animation = 211
    return {"FIGHT_PAUSE_MENU": (16, (None, animation), ("B", menu[0]), ("H", menu[1]), ("H", menu[2])),
            "FIGHT_PAUSE_QUESTION": (25, (None, animation), ("B", question[0]), ("H", question[1]), ("H", question[2]))}


JAPAN = Edition(
    "Japan", "bbd47a73717729183f4516e7f2f4afa6756ace44", ("ja",), _SHIFTS,
    animations=lambda language: Animations(NUMBERS, VARIANTS),
    changes={"ANIMATION_COUNT": len(NUMBERS), "LOGO_COUNT": 1, "PICTURE_NAMES": PICTURES, "TEXT_LANGUAGE": 0, "LETTER_FORM": "HBBB", "NEW_GAME_WORD": (200, 4), "LETTER_NAMES": letters.JAPANESE}
    | pause((0x08D6D246, 0x08D6D206, 0x08D6D226), (0x08D6D2BA, 0x08D6D256, 0x08D6D288)),
)
