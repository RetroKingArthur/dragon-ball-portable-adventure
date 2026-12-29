"""How the beams of a fight are put together. In the original this is code: here it is written down once, and `fights.py` makes it into JSON.
A pattern stretches a picture to the length of the beam: columns of tiles from top to bottom, 0 is empty."""


def fixed(*columns):
    return {"columns": list(columns)}


def longer(than, *columns):
    """Only when the beam is longer than that"""
    return {"longer_than": than, **fixed(*columns)}


def repeat(first, less, *columns):
    """For each number from `first` on, until `less` before the length: they take turns"""
    return {"first": first, "less": less, **fixed(*columns)}


def at(place, part):
    """`place`: a column of the map; \"length\": as far as the beam is long"""
    return {"at": place, **part}


# The first row, and the parts from left to right
PATTERNS = {
    "1-1": (1, [fixed([1, 4, 7], [2, 5, 8], [3, 6, 9])]),
    "1-2": (0, [
        at(0, longer(0, [1, 5, 12, 1])),
        at(1, longer(1, [1, 6, 13, 1])),
        at(2, longer(2, [1, 7, 14, 1])),
        at("length", fixed([1, 8, 15, 1], [2, 9, 16, 19], [3, 10, 17, 20], [4, 11, 18, 21])),
    ]),
    "1-3": (1, [at(0, fixed([1, 7])), at(1, fixed([2, 8])), at(2, fixed([3, 9])), at("length", fixed([4, 10], [5, 11], [6, 12]))]),
    "1-4": (1, [at(0, fixed([1, 6])), at(1, fixed([2, 7])), at("length", fixed([3, 3], [4, 8], [5, 9]))]),
    "1-5": (1, [at("length", fixed([1, 1], [2, 4], [3, 5]))]),
    "2-2": (0, [
        at(0, longer(0, [1, 6, 15, 1])),
        at(1, longer(1, [1, 7, 16, 1])),
        at(2, longer(2, [1, 8, 17, 1])),
        at("length", fixed([1, 9, 18, 1], [1, 10, 19, 1], [2, 11, 20, 23], [3, 12, 21, 24], [4, 13, 13, 25], [5, 14, 22, 26])),
    ]),
    "3-2": (1, [fixed([1, 7, 13]), longer(0, [2, 8, 14]), longer(1, [3, 9, 15]), repeat(2, 0, [4, 10, 16]), fixed([5, 11, 17], [2, 8, 14], [6, 12, 18])]),
    "3-3": (1, [fixed([1, 5, 10]), longer(0, [2, 6, 11]), repeat(2, 0, [3, 7, 3])]),
    "3-4": (2, [at(0, fixed([1])), repeat(0, 0, [2])]),
    "4-2": (0, [
        fixed([1, 8, 16, 23, 31]),
        longer(0, [2, 9, 17, 24, 32]),
        longer(1, [3, 10, 18, 25, 33]),
        repeat(2, 0, [4, 11, 19, 26, 4], [4, 12, 20, 27, 4]),
        fixed([5, 13, 21, 28, 34], [6, 14, 17, 29, 35], [7, 15, 22, 30, 36]),
    ]),
    "4-3": (0, [
        fixed([1, 6, 13, 20, 27]),
        longer(0, [2, 7, 14, 21, 28]),
        repeat(2, 0, [3, 9, 16, 23, 3]),
        fixed([3, 10, 17, 24, 3], [4, 11, 18, 25, 29], [5, 12, 19, 26, 30]),
    ]),
    "4-4": (0, [
        fixed([1, 8, 15, 22, 29]),
        longer(0, [2, 9, 16, 23, 30]),
        longer(1, [3, 10, 17, 24, 31]),
        repeat(0, 3, [4, 11, 18, 25, 4], [4, 11, 19, 25, 4]),
        fixed([5, 12, 20, 26, 32], [6, 13, 16, 27, 33], [7, 14, 21, 28, 34]),
    ]),
    "4-5": (1, [fixed([1, 6, 11]), longer(1, [2, 7, 12]), repeat(0, 0, [3, 8, 3]), fixed([4, 9, 13], [5, 10, 14])]),
    "5-1": (1, [fixed([1, 2, 8], [1, 3, 9]), repeat(0, 0, [1, 4, 1]), fixed([1, 5, 10], [1, 6, 11], [1, 7, 1])]),
    "5-2": (1, [fixed([1, 6, 12], [2, 7, 13]), repeat(0, 0, [3, 8, 14]), fixed([4, 9, 15], [5, 10, 16], [3, 11, 3])]),
    "5-3": (2, [fixed([1]), repeat(0, 2, [2], [3], [4], [2]), fixed([5])]),
    "5-4": (2, [at(0, fixed([1])), repeat(0, 2, [2], [3], [4], [5]), fixed([6])]),
    "5-5": (2, [fixed([1, 3], [2, 4])]),
    "6-1": (1, [fixed([1, 7, 13], [2, 8, 14]), repeat(0, 3, [3, 9, 3]), longer(2, [4, 10, 15]), longer(1, [5, 11, 16]), longer(0, [6, 12, 17])]),
    "6-2": (1, [fixed([1, 7, 13], [2, 8, 14]), repeat(0, 3, [3, 9, 15]), longer(2, [4, 10, 16]), longer(1, [5, 11, 17]), longer(0, [6, 12, 18])]),
    "6-4": (1, [fixed([1, 3, 5], [2, 4, 6])]),
    "7-1": (1, [
        fixed([1, 7, 13, 3], [2, 8, 14, 3]),
        repeat(0, 3, [3, 9, 3, 3]),
        longer(2, [4, 10, 15, 3]),
        longer(1, [5, 11, 16, 18]),
        longer(0, [6, 12, 17, 3]),
    ]),
    "7-2": (1, [
        fixed([1, 8, 14], [2, 9, 15], [3, 10, 16]),
        repeat(0, 3, [4, 10, 17]),
        longer(2, [5, 11, 18]),
        longer(1, [6, 12, 19]),
        longer(0, [7, 13, 20]),
    ]),
    "7-3": (1, [fixed([1, 6, 12], [2, 7, 13]), repeat(0, 3, [3, 8, 3]), longer(2, [4, 9, 14]), longer(1, [5, 10, 15]), longer(0, [3, 11, 16])]),
    "7-6": (1, [fixed([1, 7, 13], [2, 8, 14]), repeat(0, 3, [3, 9, 15]), longer(2, [4, 10, 16]), longer(1, [5, 11, 17]), longer(0, [6, 12, 18])]),
    "8-1": (0, [
        fixed([1, 3, 9, 15, 1], [1, 4, 10, 16, 1], [1, 5, 11, 17, 1]),
        repeat(0, 3, [1, 1, 12, 1, 1]),
        longer(2, [1, 6, 13, 18, 21]),
        longer(1, [2, 7, 10, 19, 22]),
        longer(0, [1, 8, 14, 20, 1]),
    ]),
    "8-2": (0, [
        fixed([1, 5, 12, 19, 1], [1, 6, 13, 20, 1], [1, 7, 14, 21, 1]),
        repeat(0, 3, [1, 8, 15, 22, 1]),
        longer(2, [2, 9, 16, 23, 26]),
        longer(1, [3, 10, 17, 24, 27]),
        longer(0, [4, 11, 18, 25, 28]),
    ]),
    "8-3": (1, [fixed([1, 6, 12], [2, 7, 13]), repeat(0, 3, [3, 8, 3]), longer(2, [4, 9, 14]), longer(1, [5, 10, 15]), longer(0, [3, 11, 16])]),
    "8-5": (1, [fixed([1, 4, 7], [2, 5, 8], [3, 6, 9])]),
    "8-6": (1, [
        fixed([2, 7, 13, 1], [3, 8, 14, 1]),
        repeat(0, 3, [1, 9, 1, 1]),
        longer(2, [4, 10, 15, 1]),
        longer(1, [5, 11, 16, 18]),
        longer(0, [6, 12, 17, 1]),
    ]),
    "8-7": (1, [
        fixed([2, 9, 15, 1], [3, 10, 16, 1], [4, 11, 17, 1]),
        repeat(0, 3, [5, 11, 18, 1]),
        longer(2, [6, 12, 19, 1]),
        longer(1, [7, 13, 20, 1]),
        longer(0, [8, 14, 21, 1]),
    ]),
    "8-8": (1, [fixed([1, 7, 13], [2, 8, 14]), repeat(0, 3, [3, 9, 15]), longer(2, [4, 10, 16]), longer(1, [5, 11, 17]), longer(0, [6, 12, 18])]),
    "13-1": (0, [fixed([1, 5, 10, 12, 1], [2, 6, 7, 13, 16], [3, 7, 7, 7, 17], [4, 8, 7, 14, 18], [1, 9, 11, 15, 1])]),
    "13-2": (0, [
        fixed([1, 9, 18, 21, 28], [2, 10, 19, 22, 29], [3, 11, 15, 15, 30], [4, 12, 15, 23, 31]),
        repeat(0, 0, [5, 13, 15, 24, 5]),
        fixed([6, 14, 15, 25, 32], [7, 15, 15, 15, 33], [8, 16, 15, 26, 34], [5, 17, 20, 27, 5]),
    ]),
    "13-3": (0, [
        fixed([1, 8, 17, 21, 30], [2, 9, 18, 22, 31], [3, 10, 19, 23, 32], [4, 11, 19, 24, 33]),
        repeat(0, 0, [1, 12, 19, 25, 1]),
        fixed([5, 13, 19, 26, 34], [6, 14, 19, 27, 35], [7, 15, 19, 28, 36], [1, 16, 20, 29, 1]),
    ]),
    "13-4": (0, [
        fixed([1, 8, 17, 20, 28], [2, 9, 18, 21, 29], [3, 10, 14, 22, 30], [4, 11, 14, 23, 31]),
        repeat(0, 0, [1, 12, 14, 24, 1]),
        fixed([5, 13, 14, 25, 32], [6, 14, 14, 14, 33], [7, 15, 14, 26, 34], [1, 16, 19, 27, 1]),
    ]),
    "13-5": (0, [
        fixed([1, 4, 11, 14, 1], [2, 5, 12, 15, 21], [3, 6, 12, 16, 22]),
        repeat(0, 0, [1, 7, 12, 17, 1]),
        fixed([1, 8, 12, 18, 1], [1, 9, 12, 19, 1], [1, 10, 29, 0, 0]),
    ]),
    "13-7": (2, [at(2, fixed([2])), repeat(0, 0, [3]), fixed([4])]),
    "18-1": (0, [
        fixed([1, 9, 17, 25], [2, 10, 18, 26], [3, 11, 19, 27]),
        repeat(0, 0, [4, 12, 20, 28], [5, 13, 21, 29]),
        fixed([6, 14, 22, 30], [7, 15, 23, 31], [8, 16, 24, 32]),
    ]),
    "20-1": (0, [repeat(0, -6, [3, 5, 7, 1], [2, 4, 6, 1])]),
    "20-2": (0, [repeat(0, -6, [3, 1, 6, 8])]),
    "22-2": (0, [
        fixed([1, 13, 24, 29, 36, 43, 48, 1], [2, 14, 15, 30, 37, 15, 49, 58], [3, 15, 15, 31, 38, 15, 15, 59], [4, 15, 15, 31, 38, 15, 15, 60], [5, 15, 15, 32, 39, 15, 15, 61], [6, 15, 15, 15, 15, 15, 15, 62], [7, 16, 15, 15, 15, 15, 50, 63]),
        repeat(0, 0, [1, 17, 25, 15, 15, 44, 51, 1], [1, 18, 26, 33, 40, 45, 52, 1], [1, 19, 27, 34, 41, 46, 53, 1], [1, 20, 15, 15, 15, 15, 54, 1]),
        fixed([8, 21, 15, 15, 15, 15, 55, 64], [9, 15, 15, 15, 15, 15, 15, 65], [10, 15, 15, 15, 15, 15, 15, 66], [11, 15, 15, 15, 15, 15, 15, 67], [12, 15, 15, 15, 15, 15, 15, 68], [7, 22, 15, 15, 15, 15, 56, 63], [1, 23, 28, 35, 42, 47, 57, 1]),
    ]),
    "22-3": (0, [
        fixed([1, 13, 26, 33, 41, 48, 55, 67], [2, 14, 27, 34, 42, 49, 56, 68], [3, 15, 28, 35, 43, 50, 57, 69], [4, 16, 17, 36, 44, 17, 58, 70], [5, 17, 17, 17, 17, 17, 17, 71], [6, 17, 17, 17, 17, 17, 17, 72], [7, 18, 17, 17, 17, 17, 59, 73]),
        repeat(0, 0, [8, 19, 17, 37, 17, 17, 60, 8], [8, 20, 29, 38, 45, 51, 61, 8], [8, 21, 30, 39, 46, 52, 62, 8], [8, 22, 31, 17, 17, 53, 63, 8]),
        fixed([9, 23, 17, 17, 17, 17, 64, 74], [3, 17, 17, 17, 17, 17, 17, 69], [4, 17, 17, 17, 17, 17, 17, 70], [10, 17, 17, 17, 17, 17, 17, 75], [11, 17, 17, 17, 17, 17, 17, 76], [12, 24, 17, 17, 17, 17, 65, 77], [8, 25, 32, 40, 47, 54, 66, 8]),
    ]),
    "22-4": (0, [
        fixed([1, 12, 23, 28, 34, 39, 44, 1], [2, 13, 24, 29, 35, 40, 45, 55], [3, 14, 25, 30, 31, 41, 46, 56], [4, 15, 16, 16, 16, 16, 47, 57], [5, 16, 16, 16, 16, 16, 16, 58], [6, 17, 16, 16, 16, 16, 48, 59], [7, 18, 16, 16, 16, 16, 49, 60]),
        repeat(0, 0, [1, 19, 16, 16, 16, 16, 50, 1], [1, 19, 26, 31, 36, 42, 51, 1], [1, 19, 16, 32, 37, 16, 50, 1], [1, 19, 16, 16, 16, 16, 50, 1]),
        fixed([8, 20, 16, 16, 16, 16, 52, 61], [9, 16, 16, 16, 16, 16, 16, 62], [4, 16, 16, 16, 16, 16, 16, 57], [5, 16, 16, 16, 16, 16, 16, 63], [10, 16, 16, 16, 16, 16, 16, 64], [11, 21, 16, 16, 16, 16, 53, 65], [1, 22, 27, 33, 38, 43, 54, 1]),
    ]),
    "22-5": (0, [
        fixed([1, 11, 20, 27, 32, 37, 44, 1], [2, 12, 21, 28, 33, 38, 45, 52], [3, 13, 14, 29, 34, 14, 46, 53], [4, 14, 14, 29, 34, 14, 14, 54], [5, 14, 14, 30, 35, 14, 14, 55], [6, 15, 14, 14, 14, 14, 47, 56], [1, 16, 22, 14, 14, 39, 48, 1]),
        repeat(0, 0, [1, 1, 23, 14, 14, 40, 1, 1]),
        fixed([7, 17, 24, 14, 14, 41, 49, 57], [8, 13, 14, 14, 14, 14, 46, 58], [4, 14, 14, 14, 14, 14, 14, 54], [9, 14, 14, 14, 14, 14, 14, 59], [10, 18, 14, 14, 14, 14, 50, 60], [1, 19, 25, 14, 14, 42, 51, 1], [1, 1, 26, 31, 36, 43, 1, 1]),
    ]),
    "22-6": (1, [
        fixed([1, 8, 13, 18, 23, 27], [2, 9, 10, 10, 24, 28], [3, 10, 10, 10, 10, 29], [4, 10, 10, 10, 10, 30], [5, 11, 10, 10, 25, 31], [6, 12, 14, 19, 26, 32]),
        repeat(0, 0, [7, 7, 15, 20, 7, 7]),
        fixed([7, 7, 16, 21, 7, 7], [7, 7, 17, 22, 7, 7]),
    ]),
    "22-7": (2, [
        fixed([1, 6, 12, 17], [2, 7, 7, 18], [3, 7, 7, 19], [4, 8, 13, 20]),
        repeat(0, 0, [5, 9, 14, 5]),
        fixed([5, 10, 15, 21], [5, 11, 16, 5]),
    ]),
    "22-8": (2, [fixed([1, 2, 7, 1], [1, 3, 8, 1]), repeat(0, 0, [1, 4, 9, 1]), fixed([1, 5, 10, 1], [1, 6, 11, 1])]),
}

START, STEADY, END = range(3)  # columns of the table of times: when the beam comes out, when it goes on without its start, when it is gone


def until(column, add=0, times=1):
    """A phase ends at one of the fighter's own times"""
    return {"column": column, "add": add, "times": times}


def phase(end, *looks, every=1, by_frame=False, add=0, doubled=False, **more):
    """`looks`: pattern and picture, they take turns, each for `every`; `more`: centre, shake, length (one that never changes)"""
    result = {"end": end, "looks": looks, "every": every, **more}
    if by_frame:
        result["by_frame"] = True  # the turns are counted with the time of the beam, not with its length
    if add:
        result["add"] = add
    if doubled:
        result["doubled"] = True
    return result


def _wide(level):
    """Of Goku, Krillin, Jackie Chun and Gohan"""
    start = ("1-1", "1-1")
    if level < 2:
        add = 2 * level
        steady = [(f"{level + 1}-2", f"{level + 1}-{n + 2 - level}") for n in range(3)]
        return [phase(until(START), start, centre=20), phase(until(STEADY), *steady, every=2, shake=6, centre=16),
                *(phase(until(STEADY, 2 * n + 2), (f"1-{n + 3}", f"1-{n + 5}"), add=add, centre=16) for n in range(3))]
    if level == 2:
        return [phase(until(START), start), phase(until(STEADY), ("3-2", "3-2"), ("3-2", "3-1"), every=2, add=1, shake=6),
                phase(until(STEADY, 4), ("3-3", "3-4"), ("3-3", "3-3"), every=2, add=1, shake=7),
                phase(until(STEADY, 6), ("3-4", "3-5"), add=1, shake=7)]
    return [phase(until(START), ("1-1", "4-1")), *_widest(lambda more: until(STEADY, more), add=2)]


def _widest(end, **more):
    return [phase(end(0), ("4-2", "4-3"), ("4-2", "4-2"), every=2, shake=6, **more), phase(end(4), ("4-2", "4-5"), ("4-2", "4-4"), every=2, shake=6, **more),
            phase(end(8), ("4-3", "4-7"), ("4-4", "4-6"), every=2, by_frame=True, shake=7, **more),
            phase(end(12), ("4-5", "4-9"), ("4-5", "4-8"), every=2, shake=7, **more), phase(end(14), ("3-4", "4-10"), shake=7, **more)]


def _thin(size):
    """Of Tien, both Taos and Chiaotzu. They grow twice as fast."""
    def turns(end, *looks):
        return phase(end, *looks, every=4, doubled=True)

    if size == 0:
        return [phase(until(START), ("5-5", "5-1")), turns(until(STEADY), ("5-2", "5-3"), ("5-1", "5-2")), turns(until(END), ("5-4", "5-5"), ("5-3", "5-4"))]
    if size == 1:
        return [phase(until(START), ("6-4", "6-1")), turns(until(STEADY), ("6-2", "6-3"), ("6-1", "6-2")), turns(until(END), ("5-3", "6-5"), ("5-3", "6-4"))]
    if size == 2:
        return [phase(until(START), ("6-4", "7-1")), turns(until(STEADY, 1), ("7-2", "7-3"), ("7-1", "7-2")),
                turns(until(END, -4), ("7-6", "7-5"), ("7-3", "7-4")), turns(until(END, 1), ("5-3", "7-8"), ("5-3", "7-7"))]
    return [phase(until(START), ("8-5", "8-1")), turns(until(STEADY), ("8-2", "8-3"), ("8-1", "8-2")), turns(until(END, -4), ("8-7", "8-5"), ("8-6", "8-4")),
            turns(until(END, 12, 2), ("8-8", "8-7"), ("8-3", "8-6"))]


def _piccolos():
    large, middle, small = ("13-2", "13-6"), ("13-3", "13-5"), ("13-4", "13-4")
    return [phase(until(START), ("13-1", "13-7"), ("13-1", "13-8"), every=2, by_frame=True),
            phase(until(STEADY), large, large, middle, small, small, small, middle, large), phase(until(END, -4), ("13-5", "13-3")),
            phase(until(END), ("13-7", "13-1"))]


# `level`: the row of the table of times; `goes_blank`: when all phases are over the beam is empty, or else it stays as it was;
# `centre`: the point of the map that is turned around, and that is where the beam begins
KINDS = {
    **{1 + level: {"level": level, "goes_blank": True, "centre": (0, 16, 20, 20)[level], "phases": _wide(level)} for level in range(4)},
    **{5 + level: {"level": level, "goes_blank": True, "centre": 20, "phases": _thin(level)} for level in range(4)},
    **{9 + level: {"level": level, "goes_blank": True, "centre": 20, "phases": _thin(level + 1)} for level in range(3)},
    12: {"level": 3, "goes_blank": True, "centre": 20, "colours_of": "3-2", "phases": _wide(3)},
    **{13 + level: {"level": level, "goes_blank": False, "centre": 20, "phases": _piccolos()} for level in range(4)},
    # The great attacks have no table of times: Goku, Jackie Chun, Piccolo
    17: {"goes_blank": True, "centre": 20, "phases": _widest(lambda more: 8 + more)},
    18: {"goes_blank": True, "centre": 16, "phases": [phase(None, ("18-1", "18-1"), ("18-1", "18-2"), every=4)]},
    19: {"goes_blank": True, "centre": 16, "phases": [phase(None, ("18-1", "18-1"), ("18-1", "18-2"), every=4, by_frame=True, length=8)]},
    20: {"goes_blank": False, "centre": 16, "phases": [phase(2 * n + 2, look, length=8) for n, look in enumerate((("20-1", "20-1"), ("20-1", "20-2"), ("20-2", "20-3")))]},
    22: {"goes_blank": True, "centre": 32, "phases": [
        phase(64, *[("22-2", "22-7")] * 3, *[("22-3", "22-6")] * 3, *[("22-4", "22-5")] * 2, add=-4), phase(68, ("22-5", "22-4"), add=-4),
        phase(74, ("22-6", "22-3"), add=-4), phase(76, ("22-7", "22-2"), add=-4), phase(78, ("22-8", "22-1"), add=-4)]},
}
