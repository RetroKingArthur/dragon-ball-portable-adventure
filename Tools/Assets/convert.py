#!/usr/bin/env python3
"""Reads your own ROM of the game, or several of its versions, and writes the data in open formats.

    python3 Tools/Assets/convert.py [--rom ROM]... [--out FOLDER]      data/original/baserom.gba and data/extracted/ if you name nothing

Everything that is written is read again and compared with the ROM. Several ROMs give the languages of all of them."""
import argparse
import pathlib
import shutil
import sys

import editions
import fights
import languages
import levels
import music
import pictures
import scenes
import sounds
import sprites
import tables
import texts
from files import write_json
from rom import Rom

ROOT = pathlib.Path(__file__).resolve().parents[2]
VERSION = 40  # one more whenever the files change; Tools/Package/Folder/FolderAssets.hpp has the same number
PARTS = {"pictures": pictures, "fights": fights, "sounds": sounds, "sprites": sprites, "tables": tables, "texts": texts, "scenes": scenes, "levels": levels, "music": music}
FOLDERS = (*PARTS, "voices", "languages")


class Plan:
    """Which ROM gives what. `base`: everything that all languages share, and the first language"""

    def __init__(self, roms):
        roms = sorted(roms, key=lambda rom: editions.ALL.index(rom.edition))
        self.base = roms[0]
        self.languages = {}  # code: ROM
        self.voices = {}  # language that is spoken: ROM
        self.music = {}  # whose: ROM
        for rom in roms:
            self.voices.setdefault(rom.edition.speaks, rom)
            self.music.setdefault(rom.edition.music, rom)
            for language in rom.edition.languages:
                self.languages.setdefault(language, rom)

    def others(self):
        """The languages besides that of the base"""
        return [(language, rom) for language, rom in self.languages.items() if language != self.base.edition.languages[0]]

    def steps(self):
        """The names that `begin` of write() hears"""
        return [*PARTS, "compare", *(f"language {language}" for language, _ in self.others()), *(["voices"] if len(self.voices) > 1 else []),
                *(["other_music"] if len(self.music) > 1 else [])]


def write(plan, folder, tell=print, begin=lambda part: None):
    """`tell` hears what has been written, `begin` the name of each part before it is done"""
    about = folder / "about.json"
    # An old folder is only removed when it is one of ours
    if about.exists():
        for name in FOLDERS:
            shutil.rmtree(folder / name, ignore_errors=True)
        about.unlink()
    rom = plan.base
    rom.speak(rom.edition.languages[0])
    for name, part in PARTS.items():
        begin(name)
        tell(part.write(rom, folder))
    begin("compare")
    for part in PARTS.values():
        part.check(rom, folder)
    for language, other in plan.others():
        begin(f"language {language}")
        # Europe can be the base and have other languages too: those are read by a second one
        speaking = Rom(other.path)
        speaking.speak(language)
        tell(languages.write(speaking, rom, folder))
    if len(plan.voices) > 1:
        begin("voices")
        for language, other in plan.voices.items():
            if other is not rom:
                sounds.write_voices(other, folder)
    if len(plan.music) > 1:
        begin("other_music")
        for other in plan.music.values():
            if other is not rom:
                music.write(other, folder)
                music.check(other, folder)
    # Last: only a complete folder has it
    write_json(about, {"version": VERSION, "roms": sorted({other.sha1 for other in (rom, *plan.languages.values(), *plan.voices.values(), *plan.music.values())}),
                       "languages": list(plan.languages), "voices": list(plan.voices), "music": list(plan.music)})


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--rom", action="append", type=pathlib.Path)
    parser.add_argument("--out", type=pathlib.Path, default=ROOT / "data/extracted")
    options = parser.parse_args()
    paths = options.rom or [ROOT / "data/original/baserom.gba"]
    for path in paths:
        if not path.exists():
            sys.exit(f"There is no {path}. You need your own copy of the game.")
    try:
        plan = Plan([Rom(path) for path in paths])
    except ValueError as error:
        sys.exit(str(error))
    write(plan, options.out)
    print(f"{options.out}: everything is the same as in the ROM. Languages: {', '.join(plan.languages)}")


if __name__ == "__main__":
    main()
