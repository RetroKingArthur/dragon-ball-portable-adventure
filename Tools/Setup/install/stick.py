"""The game on the memory stick of a PSP: the same as installation.py for the computer"""
import errno
import pathlib
import shutil
import string
import sys
import tempfile
import zipfile

from psp import eboot, menu
from work import packer, parts
from work.maker import Maker
from work.problem import Problem

GAME = "PSP/GAME"
FOLDER = "DragonBall"
SAVED = "PSP/SAVEDATA"
SAVED_NAME = "DBAA00001*"  # src/Platform/PSP/Saving/SavedList.cpp


def connected():
    """A stick that is there now, or None"""
    if sys.platform == "win32":
        places = [pathlib.Path(f"{letter}:/") for letter in string.ascii_uppercase[3:]]
    elif sys.platform == "darwin":
        places = _folders_in("/Volumes")
    else:
        places = [disk for above in ("/media", "/run/media") for person in _folders_in(above) for disk in (person, *_folders_in(person))]
    return next((place for place in places if _is_stick(place)), None)


def _folders_in(folder):
    try:
        return sorted(place for place in pathlib.Path(folder).iterdir() if place.is_dir())
    except OSError:
        return []


def _is_stick(folder):
    try:
        return (folder / GAME).is_dir()
    except OSError:  # a drive without a disk
        return False


class Stick:
    def __init__(self, chosen):
        """`chosen`: the stick or a folder on it"""
        chosen = pathlib.Path(chosen).expanduser().absolute()
        self.root = next((folder for folder in (chosen, *chosen.parents) if _is_stick(folder)), None)
        if self.root is None and (chosen / "PSP").is_dir():
            self.root = chosen  # nothing was ever installed on it
        if self.root is None:
            raise Problem("no_stick", path=chosen)
        self.folder = self.root / GAME / FOLDER
        self.game = self.folder / menu.FILE
        self.data = self.folder / packer.FILE

    def is_there(self):
        return menu.game_in(self.folder) is not None

    def has_good_data(self):
        return self.is_there() and packer.is_good(self.data)

    def install(self, roms, tell, stop):
        if self.game.exists() and not self.is_there():
            raise Problem("other_game", path=self.game)
        with tempfile.TemporaryDirectory(prefix="setup-") as folder:
            new = pathlib.Path(folder) / menu.FILE
            with zipfile.ZipFile(parts.psp_game()) as packed:
                new.write_bytes(packed.read(f"{FOLDER}/{menu.FILE}"))
            if not roms:
                return self._update(new, tell)
            is_new = not self.folder.exists()
            try:
                self.folder.mkdir(parents=True, exist_ok=True)
                Maker(roms, self.data, tell, stop, psp_game=new).make()
            except OSError as error:
                raise self._problem(error) from error
            finally:
                if is_new and not self.data.exists():
                    shutil.rmtree(self.folder, ignore_errors=True)
        return True

    def _update(self, new, tell):
        """The menu keeps its pictures and its music, which are from the person's ROM"""
        tell("install", 0.5)
        beside = self.game.with_name(f".{self.game.name}.new")
        try:
            beside.write_bytes(eboot.with_menu_of(new.read_bytes(), self.game.read_bytes()))
            beside.replace(self.game)
        except OSError as error:
            raise self._problem(error) from error
        finally:
            beside.unlink(missing_ok=True)
        return True

    def remove(self, with_saved_games):
        try:
            for file in (self.game, self.data, *self.folder.glob("log*.txt"), *([self.folder / "settings.toml"] if with_saved_games else [])):
                file.unlink(missing_ok=True)
            for saved in (self.root / SAVED).glob(SAVED_NAME) if with_saved_games else ():
                shutil.rmtree(saved)
            if self.folder.is_dir() and not any(self.folder.iterdir()):
                self.folder.rmdir()
        except OSError as error:
            raise self._problem(error) from error

    def _problem(self, error):
        if error.errno == errno.ENOSPC:
            return Problem("no_space", path=self.root, needed=20)
        return Problem("not_installed", path=error.filename or self.folder, why=error.strerror or error)
