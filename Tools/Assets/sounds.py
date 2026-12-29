"""Songs, instruments and recordings: from the ROM into MIDI, WAV and JSON.

Most of it is the same in all versions of the game. Two things are not, and lie apart in a folder for each kind, with the same names in all of them:
the voices, by the language that is spoken, and the music (see music.py)."""
import songs
import wav
from files import read_json, write_json

RECORDING, FIRST_SQUARE, SECOND_SQUARE, RECORDING_AT_ONE_PITCH, DRUMS = 0, 1, 2, 8, 0x80
VOICE_SETS = ("set-11", "set-12")  # the instruments that are recordings of somebody who speaks
MUSIC = (1, 2, 10)  # the numbers of the songs that are not the same everywhere


class Sounds:
    """Everything as it is in the ROM, with names"""

    def __init__(self, rom):
        self.rom = rom
        self.players = [rom.byte(rom.places.SONG_PLAYERS + 12 * i + 8) for i in range(4)]
        self.numbers = []  # name and player of each number
        self.songs = {}  # name: priority, set of instruments, tracks
        self.sets = {}  # name: program: instrument
        self.recordings = {}  # name: samples, rate, loop start
        self.parts = {}  # kind and name: the part it belongs to
        self._names = {}  # of addresses
        self._part = None  # that is read now: "voices", "music" or what all have
        numbers = range(rom.places.SONG_COUNT)
        # The music last: what others play too belongs to them
        for number in sorted(numbers, key=lambda number: number in MUSIC):
            self._song(self._entry(number)[0], number)
        for number in numbers:
            address, player = self._entry(number)
            self.numbers.append((self._names["song", address], player & 3))

    def _entry(self, number):
        return self.rom.read("IB", self.rom.places.SONGS + 8 * number)

    def _name(self, kind, address, wanted):
        return self._names.setdefault((kind, address), wanted)

    def _song(self, address, number):
        name = self._name("song", address, self.rom.places.SONG_NAMES.get(number, f"{number:03}"))
        if name not in self.songs:
            self._part = "music" if number in MUSIC else None
            count, priority = self.rom.byte(address), self.rom.byte(address + 2)
            tracks = [songs.expected(songs.read_track(self.rom, self.rom.word(address + 8 + 4 * i))) for i in range(count)]
            instruments = self._set(self.rom.word(address + 4), tracks) if tracks else None
            self.songs[name] = (priority, instruments, tracks)
            self.parts["song", name] = self._part

    def _set(self, address, tracks):
        """Only what a song plays: the original does not say how long the lists are, and they lie over each other"""
        if self._part == "music":
            name = "music"
        else:
            name = self._name("set", address, f"set-{len(self.sets) + 1:02}")
            self._part = "voices" if name in VOICE_SETS else None
        programs = self.sets.setdefault(name, {})
        self.parts["set", name] = self._part
        for track in tracks:
            program = 0
            for _ in range(2 if track.loop else 1):  # a repeat can begin with another instrument than the first time
                for event in track.events:
                    if event[1] == "instrument":
                        program = event[2]
                    elif event[1] == "note":
                        self._add_instrument(programs, address + 12 * program, program, event[2])
        return name

    def _add_instrument(self, programs, address, program, key):
        if self.rom.byte(address) != DRUMS:
            programs[program] = self._instrument(address)
            return
        at = self.rom.word(address + 4) + 12 * key
        drum = {"key": self.rom.byte(at + 1), **self._instrument(at)}
        side = self.rom.byte(at + 3)
        if side & 0x80:
            drum["side"] = (side - 0xC0) * 2
        programs.setdefault(program, {"drums": {}})["drums"][key] = drum

    def _instrument(self, at):
        kind, data, *envelope = self.rom.read("BxxxI4B", at)
        result = {"envelope": dict(zip(("attack", "decay", "sustain", "release"), envelope))}
        if kind in (FIRST_SQUARE, SECOND_SQUARE):
            return {"square": kind, "shape": data & 3, **result}
        if kind not in (RECORDING, RECORDING_AT_ONE_PITCH):
            raise ValueError(f"unknown kind of instrument {kind} at {at:#x}")
        result = {"recording": self._recording(data), **result}
        if kind == RECORDING_AT_ONE_PITCH:
            result["one_pitch"] = True
        return result

    def _recording(self, address):
        number = sum(kind == "recording" and part == self._part for (kind, _), part in self.parts.items()) + 1
        name = self._name("recording", address, f"{number:03}" if self._part is None else f"{self._part.removesuffix('s')}-{number:02}")
        if name not in self.recordings:
            self.parts["recording", name] = self._part
            flags, rate, loop, size = self.rom.read("xxxBIII", address)
            self.recordings[name] = (self.rom.bytes(address + 16, size), rate / 1024, loop if flags & 0x40 else None)
        return name


class Part:
    """What lies in one folder. `name`: "voices", "music" or None for everything else"""

    def __init__(self, sounds, name):
        def own(kind, things):
            return {thing: content for thing, content in things.items() if sounds.parts[kind, thing] == name}

        self.sets, self.songs, self.recordings = own("set", sounds.sets), own("song", sounds.songs), own("recording", sounds.recordings)

    def write(self, folder, lists):
        for name, (_, _, tracks) in self.songs.items():
            path = folder / "songs" / f"{name}.mid"
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(songs.to_midi(tracks))
        for name, programs in self.sets.items():
            write_json(folder / "instruments" / f"{name}.json", dict(sorted(programs.items())))
        exact_rates = {}
        for name, (samples, rate, loop) in self.recordings.items():
            wav.write(folder / "recordings" / f"{name}.wav", samples, round(rate), loop)
            if rate != round(rate):
                exact_rates[name] = rate
        write_json(folder / "songs.json", {
            **lists,
            "songs": {name: {"priority": priority, "instruments": instruments} for name, (priority, instruments, _) in self.songs.items()},
            "exact_rates": exact_rates,  # of recordings; a WAV file has only whole numbers
        })

    def check(self, folder, lists):
        """Raises an error if a file does not give back what is in the ROM"""
        table = read_json(folder / "songs.json")
        assert all(table[name] == value for name, value in lists.items())
        for name, (priority, instruments, tracks) in self.songs.items():
            assert table["songs"][name] == {"priority": priority, "instruments": instruments}, name
            back = songs.from_midi((folder / "songs" / f"{name}.mid").read_bytes())
            assert len(back) == len(tracks), name
            for ours, theirs in zip(back, tracks):
                assert (ours.events, ours.end, ours.loop) == (theirs.events, theirs.end, theirs.loop), name
        for name, programs in self.sets.items():
            text = {str(program): one if "drums" not in one else {"drums": {str(key): drum for key, drum in one["drums"].items()}}
                    for program, one in programs.items()}
            assert read_json(folder / "instruments" / f"{name}.json") == text, name
        for name, (samples, rate, loop) in self.recordings.items():
            back, whole, start = wav.read(folder / "recordings" / f"{name}.wav")
            assert (back, table["exact_rates"].get(name, whole), start) == (samples, rate, loop), name


def _parts(sounds, folder, of_language):
    """Each with its folder and lists"""
    lists = {"tracks_of_players": sounds.players, "numbers": [{"song": name, "player": player} for name, player in sounds.numbers]}
    yield Part(sounds, None), folder / "sounds", lists
    yield Part(sounds, "voices"), folder / "voices" / of_language, {}


def write(rom, folder):
    sounds = Sounds(rom)
    for part, place, lists in _parts(sounds, folder, rom.edition.speaks):
        part.write(place, lists)
    return f"{len(sounds.songs)} songs, {len(sounds.recordings)} recordings, {len(sounds.sets)} sets of instruments"


def check(rom, folder):
    for part, place, lists in _parts(Sounds(rom), folder, rom.edition.speaks):
        part.check(place, lists)


def write_voices(rom, folder):
    """Of a second language that is spoken"""
    _, (part, place, lists) = _parts(Sounds(rom), folder, rom.edition.speaks)
    part.write(place, lists)
    part.check(place, lists)
