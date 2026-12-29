"""One of the four ROMs of the game, and where things lie in it.

places.py knows the addresses of the USA version. The other versions have the same things at other places: `shifts` says from which USA address on they lie how
much further, `own` where those lie that a language has for itself. The numbers of animations and variants are translated as well, so that everything has the
numbers of the USA version.
"""
import bisect

import places

FIRST_NEW_ANIMATION = 1000  # what the USA version does not have is counted from here


class Shifts:
    """Pairs of a USA address and how much further things lie from there on"""

    def __init__(self, pairs):
        self._starts = [start for start, _ in pairs]
        self._pairs = pairs

    def __call__(self, address):
        return address + self._pairs[bisect.bisect_right(self._starts, address) - 1][1]


def _move(value, to):
    """All addresses in a value of places.py"""
    if isinstance(value, dict):
        return {key: _move(one, to) for key, one in value.items()}
    if isinstance(value, (tuple, list)):
        return type(value)(_move(one, to) for one in value)
    return to(value) if isinstance(value, int) and value >> 24 == 8 else value


class Animations:
    """`numbers`: for the animations of this ROM those of the USA version, None for what belongs to another language. `variants`: for some of them, by the number here,
    the USA variant of each"""

    def __init__(self, numbers=None, variants=None):
        self._numbers, self._variants = numbers, variants or {}

    def __iter__(self):
        """Those that this language can see: number here, number in the USA version"""
        return ((here, number) for here, number in enumerate(self._numbers) if number is not None)

    def number(self, here):
        if here >= len(self._numbers):
            return here  # some lists have marks between their animations
        number = self._numbers[here]
        if number is None:
            raise ValueError(f"animation {here} belongs to another language")
        return number

    def look(self, here, variant):
        return self.number(here), self._variants[here].index(variant) if here in self._variants else variant

    def variants(self, here, all_of_them):
        """In the order of the USA version, without those that it does not have"""
        return [all_of_them[variant] for variant in self._variants[here]] if here in self._variants else all_of_them


class Edition:
    """`changes`, `own_changes`: other values for names in places.py, for the whole ROM and for one of its languages. `adapt`: changes the rest.
        `speaks`: the language of the voices, `music`: whose music it has"""

    def __init__(self, name, sha1, languages, shifts=((0x08000000, 0),), own=None, animations=None, changes=None, own_changes=None, adapt=None, speaks="japanese", music="japan"):
        self.name, self.sha1, self.languages, self.speaks, self.music = name, sha1, languages, speaks, music
        self._shifts, self._own = Shifts(shifts), own or {}
        self._animations = animations
        self._changes, self._own_changes = changes or {}, own_changes or {}
        self._adapt = adapt

    def places(self, language):
        return View(self, language)

    def _view(self, language, view):
        own = self._own.get(language, {})
        for name, value in vars(places).items():
            if name.isupper():
                setattr(view, name, _move(value, lambda address: own.get(address) or self._shifts(address)))
        for name, value in (self._changes | self._own_changes.get(language, {})).items():
            setattr(view, name, value)
        if self._adapt:
            self._adapt(view)
        view.ANIMATIONS = self._animations(language) if self._animations else Animations(range(view.ANIMATION_COUNT))


class View:
    """places.py for one language of a ROM"""

    def __init__(self, edition, language):
        edition._view(language, self)
