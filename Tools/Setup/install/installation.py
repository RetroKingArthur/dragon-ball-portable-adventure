"""The game on this computer: is it there, putting it there, taking it away. Knows no window."""
import errno
import shutil
import sys
import tarfile

from install import shortcuts
from work import packer, parts
from work.maker import Maker
from work.problem import Problem

INSTALLS = 0.98  # which share of the time is over then
GAME = {"win32": "dragonball.exe", "darwin": "Contents/MacOS/dragonball"}.get(sys.platform, "dragonball")
SAVED = ("saved.dat*", "saved.lock", "settings.toml*")


class Installation:
    def __init__(self, places):
        self.places = places
        self.game = places.program / GAME
        self.data = places.data / packer.FILE

    def is_there(self):
        return self.game.is_file()

    def has_good_data(self):
        return packer.is_good(self.data)

    def install(self, roms, tell, stop):
        """False if a shortcut could not be made"""
        if roms:
            Maker(roms, self.data, tell, stop).make()
        stop.check()
        tell("install", INSTALLS)
        return self.put()

    def put(self):
        """The game and the ways to it; an older one stays until the new one is complete. False if a shortcut could not be made"""
        program = self.places.program
        new, old = self._beside("new"), self._beside("old")
        try:
            program.parent.mkdir(parents=True, exist_ok=True)
            for rest in (new, old):
                shutil.rmtree(rest, ignore_errors=True)
            with tarfile.open(parts.game()) as packed:
                packed.extractall(new, filter="data")
            if program.exists():
                program.rename(old)
            try:
                (new / program.name).rename(program)
            except OSError:
                if old.exists():
                    old.rename(program)
                raise
        except OSError as error:
            raise self._problem(error) from error
        finally:
            for rest in (new, old):
                shutil.rmtree(rest, ignore_errors=True)
        return shortcuts.make(self.places, self.game)

    def remove(self, with_saved_games):
        try:
            if self.places.program.exists():
                old = self._beside("old")
                shutil.rmtree(old, ignore_errors=True)
                self.places.program.rename(old)  # all or nothing: Windows refuses it while the game runs
                shutil.rmtree(old)
            shortcuts.remove(self.places)
            self.data.unlink(missing_ok=True)
            for kind in SAVED if with_saved_games else ():
                for file in self.places.data.glob(kind):
                    file.unlink()
            if self.places.data.is_dir() and not any(self.places.data.iterdir()):
                self.places.data.rmdir()
        except OSError as error:
            raise self._problem(error) from error

    def _beside(self, kind):
        return self.places.program.with_name(f".{self.places.program.name}.{kind}")

    def _problem(self, error):
        if sys.platform == "win32" and isinstance(error, PermissionError):
            return Problem("game_runs")
        if error.errno == errno.ENOSPC:
            return Problem("no_space", path=self.places.program.parent, needed=50)
        return Problem("not_installed", path=error.filename or self.places.program, why=error.strerror or error)
