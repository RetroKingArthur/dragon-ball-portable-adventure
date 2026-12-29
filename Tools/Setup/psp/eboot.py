"""The file that the PSP starts, EBOOT.PBP: eight parts one after the other. What its menu shows and plays are parts of their own beside the program, so they can be changed."""
import struct

ICON, BACKGROUND, MUSIC = 1, 4, 5  # which of the parts
PARTS = 8
HEAD = struct.Struct(f"<4sI{PARTS}I")
TITLE = "Dragon Ball: Advanced Adventure"  # src/Platform/PSP/Build.cmake


def _parts(data):
    letters, version, *starts = HEAD.unpack_from(data)
    ends = [*starts[1:], len(data)]
    if letters != b"\0PBP" or starts[0] != HEAD.size or any(start > end for start, end in zip(starts, ends)):
        raise ValueError("no EBOOT.PBP")
    return version, [data[start:end] for start, end in zip(starts, ends)]


def _title(about):
    """`about`: a list of names and values, PARAM.SFO"""
    letters, _, names, values, count = struct.unpack_from("<4s4I", about)
    if letters != b"\0PSF":
        raise ValueError("no PARAM.SFO")
    for i in range(count):
        name, _, size, _, value = struct.unpack_from("<HHIII", about, 20 + 16 * i)
        if about[names + name:].split(b"\0", 1)[0] == b"TITLE":
            return about[values + value:values + value + size].split(b"\0", 1)[0].decode("utf-8", "replace")
    return ""


def is_the_game(file):
    """Not another program that has the same name, as all of them have on a PSP"""
    try:
        return _title(_parts(file.read_bytes())[1][0]) == TITLE
    except (OSError, ValueError, struct.error):
        return False


def with_menu_of(data, other):
    """The program of the one, with what the menu shows and plays of the other"""
    old = _parts(other)[1]
    return dressed(data, {number: old[number] for number in (ICON, BACKGROUND, MUSIC)})


def dressed(data, new):
    """The same file with other parts. `new`: number of a part and its bytes"""
    version, parts = _parts(data)
    parts = [new.get(number, part) for number, part in enumerate(parts)]
    starts = [HEAD.size + sum(map(len, parts[:number])) for number in range(PARTS)]
    return HEAD.pack(b"\0PBP", version, *starts) + b"".join(parts)
