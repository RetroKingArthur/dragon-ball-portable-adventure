"""The music that is not the same everywhere: the USA and Europe have the one, Japan and Korea the other. Three songs are different, and some fights play another one.

Each goes into a folder of its own, music/usa or music/japan, and into a list tables/music/usa or japan: which songs the fights and the sound test play. Recordings that
other songs need too are only in sounds/."""
from files import read_json, write_json
from sounds import Part, Sounds


def _songs(rom):
    (story, fights), (versus, stages) = (rom.places.FIGHT_SETUPS[name] for name in ("story", "songs"))
    song_of_fight = 12  # where in its 16 bytes
    return {"story_fights": [rom.read("H", story + 16 * i + song_of_fight)[0] for i in range(fights)], "versus": list(rom.read(f"{stages}B", versus)),
            **{f"sound_test_{name}": list(rom.read(f"{count}H", at)) for name, (at, count) in rom.places.SOUND_TEST.items()}}


def _table(rom, folder):
    return folder / "tables/music" / f"{rom.edition.music}.json"


def write(rom, folder):
    part = Part(Sounds(rom), "music")
    part.write(folder / "music" / rom.edition.music, {})
    write_json(_table(rom, folder), _songs(rom))
    return f"music: {len(part.songs)} songs, {len(part.recordings)} recordings of their own"


def check(rom, folder):
    Part(Sounds(rom), "music").check(folder / "music" / rom.edition.music, {})
    assert read_json(_table(rom, folder)) == _songs(rom)
