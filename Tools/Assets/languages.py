"""What the languages have of their own. What all of them share comes from one ROM; for each language a folder languages/CODE has only the files that differ from that.

Only what is seen or read belongs to a language. Whatever counts in the game is the same in all of them, so tables with such things are never taken."""
import filecmp
import shutil

import fights
import pictures
import scenes
import sprites
import tables
import texts

PARTS = (pictures, fights, tables, texts, scenes)
# The names of tables begin with one of these. In the four scenes only colours differ
TABLES = ("fighters", "fights/bars", "fights/effects", "fights/pause", "menus/", "small-games/", "words", "world-map", "scenes/59", "scenes/60", "scenes/61", "scenes/73")


def _belongs(name):
    if name.startswith("tables/"):
        return name.removeprefix("tables/").startswith(TABLES)
    # The logos stay those of the ROM that the game is made from
    return name.startswith("texts/") or name.startswith("pictures/") and not name.startswith("pictures/logos/")


def _pieces(name):
    """A picture is seen with all of its files or not at all"""
    if not name.startswith("pictures/"):
        return [name]
    stem = name.removesuffix(".json").removesuffix(".png").removesuffix(".unused")
    return [stem + end for end in (".png", ".json", ".unused.png")]


def write(rom, base, folder):
    """`folder`: the converted data, where those of `base` are already. `rom` has to speak the language."""
    whole, own = folder / "languages/whole", folder / "languages" / rom.language
    shutil.rmtree(whole, ignore_errors=True)
    for part in PARTS:
        part.write(rom, whole)
        part.check(rom, whole)
    names = [path.relative_to(whole).as_posix() for path in sorted(whole.rglob("*")) if path.is_file()]
    differ = {piece for name in names if _belongs(name) and not _same(whole / name, folder / name) for piece in _pieces(name)}
    for name in sorted(differ.intersection(names)):
        (own / name).parent.mkdir(parents=True, exist_ok=True)
        (whole / name).replace(own / name)
    shutil.rmtree(whole)
    written = sprites.write_language(rom, base, own)
    if "tables/fights/effects.json" in differ:
        fights.make_room(own)
    return f"{rom.language}: {len(differ.intersection(names))} files, {written}"


def _same(one, other):
    return other.exists() and filecmp.cmp(one, other, shallow=False)
