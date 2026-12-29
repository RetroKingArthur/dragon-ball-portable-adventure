"""The songs of the original as lists of events, and those as MIDI files.

An event is (tick, kind, value, ...). Kinds: note (key, velocity, length; 0: until it is ended), end_note (key), and the settings below.
"""
import struct

# In ticks, for pauses and notes; a whole note has 96
LENGTHS = [*range(25), 28, 30, 32, 36, 40, 42, 44, 48, 52, 54, 56, 60, 64, 66, 68, 72, 76, 78, 80, 84, 88, 90, 92, 96]

SETTINGS = {
    0xBA: "priority", 0xBB: "tempo", 0xBC: "higher", 0xBD: "instrument", 0xBE: "volume", 0xBF: "side", 0xC0: "bend", 0xC1: "bend_range",
    0xC2: "swing_speed", 0xC3: "swing_delay", 0xC4: "swing_width", 0xC5: "swing_kind", 0xC8: "tune",
}


class Track:
    def __init__(self, events, end, loop):
        self.events = events
        self.end = end  # tick
        self.loop = loop  # number of the event it goes back to and the tick there, or None


def still_open(events):
    """The notes without a length that no command ends"""
    notes = []
    for number, event in enumerate(events):
        if event[1] == "note" and event[4] == 0:
            notes.append(number)
        elif event[1] == "end_note":
            for one in reversed(notes):  # the youngest one with this key
                if events[one][2] == event[2]:
                    notes.remove(one)
                    break
    return notes


def read_track(rom, at):
    """Follows the commands as the original does. Patterns are written out."""
    events, places, back = [], {}, []
    tick = key = velocity = last = 0
    start = None
    while True:
        places.setdefault((at, *back), (len(events), tick))
        command = rom.byte(at)
        if command < 0x80:
            command = last
        else:
            at += 1
            if command >= 0xBD:
                last = command
        if command >= 0xCF:
            length = LENGTHS[command - 0xCF]
            if rom.byte(at) < 0x80:
                key, at = rom.byte(at), at + 1
                if rom.byte(at) < 0x80:
                    velocity, at = rom.byte(at), at + 1
                    if rom.byte(at) < 0x80:
                        length, at = length + rom.byte(at), at + 1
            events.append((tick, "note", key, velocity, length))
        elif 0x80 <= command <= 0xB0:
            tick += LENGTHS[command - 0x80]
        elif command == 0xB1:
            # Notes that nobody has ended do so now
            for number in still_open(events):
                events.append((tick, "end_note", events[number][2]))
            return Track(events, tick, None)
        elif command == 0xB2:
            to = rom.word(at)
            if start is None:
                start = places[(to, *back)]
                turn = (len(events), tick)
            else:
                # What a command leaves out comes from the one before it, so the first repeat can differ from the first time
                first = [(event[0] - start[1], *event[1:]) for event in events[start[0]:turn[0]]]
                second = [(event[0] - turn[1], *event[1:]) for event in events[turn[0]:]]
                if first == second and turn[1] - start[1] == tick - turn[1]:
                    return Track(events[:turn[0]], turn[1], start)
                return Track(events, tick, turn)
            at = to
        elif command == 0xB3:
            back.append(at + 4)
            at = rom.word(at)
        elif command == 0xB4:
            if back:
                at = back.pop()
        elif command == 0xCE:
            if rom.byte(at) < 0x80:
                key, at = rom.byte(at), at + 1
            events.append((tick, "end_note", key))
        elif command in SETTINGS:
            events.append((tick, SETTINGS[command], rom.byte(at)))
            at += 1
        else:
            raise ValueError(f"unknown command {command:#x} at {at:#x}")


# ---- MIDI

CONTROLLERS = {"volume": 7, "side": 10, "swing_width": 1, "swing_speed": 76, "swing_delay": 78, "swing_kind": 22, "priority": 23}
REGISTERED = {"bend_range": 0, "tune": 1, "higher": 2}  # "registered parameters", set with controllers 101, 100, 6
CONTROLLER_KINDS = {number: kind for kind, number in CONTROLLERS.items()}
REGISTERED_KINDS = {number: kind for kind, number in REGISTERED.items()}
TIMED, ENDED = 64, 127  # velocities of a note off: its length was known from the start, or a command ended it


def _number(value):
    out = [value & 0x7F]
    while value := value >> 7:
        out.append(value & 0x7F | 0x80)
    return bytes(reversed(out))


def _meta(kind, data):
    return bytes([0xFF, kind]) + _number(len(data)) + data


def _setting(channel, kind, value):
    if kind == "tempo":
        return [_meta(0x51, round(60_000_000 / (value * 2)).to_bytes(3, "big"))]
    if kind == "instrument":
        return [bytes([0xC0 | channel, value])]
    if kind == "bend":
        return [bytes([0xE0 | channel, 0, value])]
    control = 0xB0 | channel
    if kind in REGISTERED:
        middle = value ^ 0x40 if kind == "higher" else value  # -64 to 63, written as 0 to 127
        return [bytes([control, 101, 0]), bytes([control, 100, REGISTERED[kind]]), bytes([control, 6, middle & 0x7F])]
    return [bytes([control, CONTROLLERS[kind], value])]


def _write_track(track, channel):
    messages = []  # tick, 0 for the ends of notes at the start of a tick and 1 for the rest, number, bytes
    ends = []

    def start_loop():
        messages.append((track.loop[1], 1, len(messages), _meta(6, b"loopStart")))

    for number, (tick, kind, *values) in enumerate(track.events):
        if track.loop and number == track.loop[0]:
            start_loop()
        if kind == "note":
            key, velocity, length = values
            messages.append((tick, 1, len(messages), bytes([0x90 | channel, key, velocity])))
            if length:
                ends.append((tick, tick + length, key))
        elif kind == "end_note":
            messages.append((tick, 1, len(messages), bytes([0x80 | channel, values[0], ENDED])))
        else:
            for message in _setting(channel, kind, values[0]):
                messages.append((tick, 1, len(messages), message))
    if track.loop:
        if track.loop[0] == len(track.events):  # nothing but a pause
            start_loop()
        messages.append((track.end, 1, len(messages), _meta(6, b"loopEnd")))
    for number, (start, tick, key) in enumerate(ends):
        if not track.loop:
            tick = min(tick, track.end)
        messages.append((tick, 0 if tick > start else 2, number, bytes([0x80 | channel, key, TIMED])))
    messages.sort(key=lambda message: message[:3])
    out, now = b"", 0
    for tick, _, _, data in messages:
        out += _number(tick - now) + data
        now = tick
    # For other programs: whatever still sounds ends with the track
    open_keys = {event[2] for event in track.events if event[1] == "note" and event[4] == 0}
    if track.loop:
        out += b"".join(b"\0" + bytes([0x80 | channel, key, ENDED]) for key in sorted(open_keys))
    out += _number(max(track.end - now, 0)) + _meta(0x2F, b"")
    return out


def to_midi(tracks):
    parts = []
    for channel, track in enumerate(tracks):
        data = _write_track(track, channel)
        back = _read_track(data)
        # In the songs of this game notes with the same key never lie over each other in a way that MIDI cannot say
        if (back.events, back.end, back.loop) != (track.events, track.end, track.loop):
            raise ValueError(f"track {channel} does not come back")
        parts.append(b"MTrk" + struct.pack(">I", len(data)) + data)
    return b"MThd" + struct.pack(">IHHH", 6, 1, len(tracks), 24) + b"".join(parts)


def expected(track):
    """The track as it comes back: notes cannot go on after its end, there is nobody left to count"""
    if track.loop:
        return track
    events = [(*event[:4], min(event[4], track.end - event[0])) if event[1] == "note" else event for event in track.events]
    return Track(events, track.end, None)


def _read_track(data):
    """The same as Engine/Audio/midi_song.cpp"""
    events, waiting = [], {}
    at = tick = status = register = 0
    loop = end = None

    def number():
        nonlocal at
        value = 0
        while True:
            byte = data[at]
            at += 1
            value = value << 7 | byte & 0x7F
            if byte < 0x80:
                return value

    while True:
        tick += number()
        if data[at] >= 0x80:
            status = data[at]
            at += 1
        if status == 0xFF:
            kind = data[at]
            at += 1
            size = number()
            text = data[at:at + size]
            at += size
            if kind == 0x2F:
                break
            if kind == 0x51 and end is None:
                events.append((tick, "tempo", round(60_000_000 / int.from_bytes(text, "big") / 2)))
            elif kind == 6 and text == b"loopStart":
                loop = (len(events), tick)
            elif kind == 6 and text == b"loopEnd":
                end = tick
            continue
        size = 1 if status >> 4 == 0xC else 2
        first, second = data[at], data[at + size - 1]
        at += size
        kind = status >> 4
        if kind == 8:
            if second == TIMED and waiting.get(first):
                note = waiting[first].pop(0)
                events[note] = (*events[note][:4], tick - events[note][0])
            elif second != TIMED and end is None:
                events.append((tick, "end_note", first))
                # The first one that still waits has no length: this is its end
                if waiting.get(first):
                    waiting[first].pop(0)
        elif end is not None:
            continue
        elif kind == 9:
            events.append((tick, "note", first, second, 0))
            waiting.setdefault(first, []).append(len(events) - 1)
        elif kind == 0xC:
            events.append((tick, "instrument", first))
        elif kind == 0xE:
            events.append((tick, "bend", second))
        elif kind == 0xB and first == 100:
            register = second
        elif kind == 0xB and first == 6:
            events.append((tick, REGISTERED_KINDS[register], (second ^ 0x40) - (128 if second ^ 0x40 >= 64 else 0) & 0xFF if register == 2 else second))
        elif kind == 0xB and first in CONTROLLER_KINDS:
            events.append((tick, CONTROLLER_KINDS[first], second))
    return Track(events, tick if end is None else end, loop)


def from_midi(data):
    tracks, at = [], 14
    while at < len(data):
        size = struct.unpack_from(">I", data, at + 4)[0]
        tracks.append(_read_track(data[at + 8:at + 8 + size]))
        at += 8 + size
    return tracks
