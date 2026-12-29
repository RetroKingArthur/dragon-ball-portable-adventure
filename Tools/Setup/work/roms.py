"""The ROMs that were chosen, each version of the game at most once"""
from work import parts
from work.problem import Problem
from work.rom_check import edition_of


def all_editions():
    parts.converter()
    import editions
    return editions.ALL


class Roms:
    def __init__(self, paths=()):
        self._paths = {}  # version: its file
        for path in paths:
            self.add(path)

    def add(self, path):
        """Says at once when it cannot be used"""
        edition = edition_of(path)
        if edition in self._paths:
            raise Problem("rom_twice", edition=edition.name)
        self._paths[edition] = path
        return edition

    def remove(self, edition):
        self._paths.pop(edition, None)

    def __bool__(self):
        return bool(self._paths)

    def path_of(self, edition):
        return self._paths.get(edition)

    def paths(self):
        """The one that everything common comes from is the first"""
        return [self._paths[edition] for edition in all_editions() if edition in self._paths]

    def languages(self):
        return self._each_once(lambda edition: edition.languages)

    def voices(self):
        return self._each_once(lambda edition: [edition.speaks])

    def music(self):
        return self._each_once(lambda edition: [edition.music])

    def _each_once(self, of):
        return list(dict.fromkeys(one for edition in all_editions() if edition in self._paths for one in of(edition)))
