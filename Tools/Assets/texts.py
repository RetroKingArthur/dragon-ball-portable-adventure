"""What the story, the notes about new things and the lessons say: one JSON file for each book, a list of texts.

A new line in a text is a new line on the screen. In braces stands what is no letter:
    {page}              waits for the button and goes on with an empty box
    {space 3}           so many pixels; a normal space has five
    {delay 8}           time from letter to letter, in half steps
    {down 4}            the line goes on so many pixels lower
    {slide above}       from where new letters move to their places: above, below, left, none
    {A} {B}             signs that are no letters, see letters.py
    {value 1} {code 259}    without a known meaning
"""
import re

from files import read_json, write_json

NORMAL_SPACE = 5
USUAL_TILES = 4  # of a letter
SPACE, NEW_LINE, END = 0x151, 0x153, 0x155
WITH_VALUE = {SPACE: "space", 0x152: "delay", 0x156: "down", 0x157: "value"}
WITHOUT_VALUE = {0x154: "page", 0x159: "slide none", 0x15A: "slide above", 0x15B: "slide below", 0x15C: "slide left"}


def _codes(rom, at):
    codes = []
    while not codes or codes[-1] != END or (len(codes) > 1 and codes[-2] in WITH_VALUE):
        codes.append(rom.read("H", at + 2 * len(codes))[0])
    return codes


def _text(rom, codes):
    names = rom.places.LETTER_NAMES
    text, rest = "", iter(codes[:-1])
    for code in rest:
        if code in names:
            text += names[code]
        elif code in WITH_VALUE:
            value = next(rest)
            text += " " if (code, value) == (SPACE, NORMAL_SPACE) else "{" + WITH_VALUE[code] + " " + str(value) + "}"
        elif code == NEW_LINE:
            text += "\n"
        else:
            text += "{" + WITHOUT_VALUE.get(code, f"code {code}") + "}"
    return text


def _back(rom, text):
    names = {name: letter for letter, name in rom.places.LETTER_NAMES.items()}
    commands = {name: code for code, name in WITHOUT_VALUE.items()}
    values = {name: code for code, name in WITH_VALUE.items()}
    codes = []
    for part in re.findall(r"\{[^}]*\}|.", text, re.DOTALL):
        if part in names:
            codes.append(names[part])
        elif part == " ":
            codes += [SPACE, NORMAL_SPACE]
        elif part == "\n":
            codes.append(NEW_LINE)
        elif part[1:-1] in commands:
            codes.append(commands[part[1:-1]])
        else:
            name, number = part[1:-1].split()
            codes += [int(number)] if name == "code" else [values[name], int(number)]
    return [*codes, END]


def books(rom):
    """The codes of all texts of each book. In the USA version six of the seven languages have a dash in the place of every text."""
    result = {}
    for number in range(rom.places.TEXT_BOOK_COUNT):
        addresses = rom.read("256I", rom.word(rom.word(rom.places.TEXT_BOOKS + 4 * number) + 4 * rom.places.TEXT_LANGUAGE))
        result[rom.places.TEXT_BOOK_NAMES.get(number, f"story-{number:02}")] = [_codes(rom, at) for at in addresses[:addresses.index(0)]]
    return result


def letters(rom):
    """The drawing of each letter, the free pixels before it (not at the start of a line) and its width"""
    result = []
    for number, name in rom.places.LETTER_NAMES.items():
        animation, variant, *room, before, width = rom.read(rom.places.LETTER_FORM, rom.places.LETTERS + 8 * number)
        animation, variant = rom.places.ANIMATIONS.look(animation, variant)
        result.append({"text": name, "animation": animation, "variant": variant, "tiles": room[0] if room else USUAL_TILES, "before": before, "width": width})
    return result


def write(rom, folder):
    all_books = books(rom)
    for name, texts in all_books.items():
        write_json(folder / "texts" / f"{name}.json", [_text(rom, codes) for codes in texts])
    write_json(folder / "texts" / "letters.json", letters(rom))
    return f"{len(all_books)} books with {sum(map(len, all_books.values()))} texts"


def check(rom, folder):
    for name, texts in books(rom).items():
        assert [_back(rom, text) for text in read_json(folder / "texts" / f"{name}.json")] == texts, name
    assert read_json(folder / "texts" / "letters.json") == letters(rom)
