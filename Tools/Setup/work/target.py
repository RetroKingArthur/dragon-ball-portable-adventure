"""The place for the finished file. Whatever is there stays until the new file is complete."""
import errno
import os
import pathlib
import shutil

from install.game_folder import own_folder
from psp import menu
from work.packer import FILE
from work.problem import Problem

NEEDED = 20 * 1024 * 1024


def check_space(folder, needed):
    if shutil.disk_usage(folder).free < needed:
        raise no_space(folder, needed)


def no_space(folder, needed):
    return Problem("no_space", path=folder, needed=needed // (1024 * 1024))


class Target:
    """With `with`: takes a place in the folder at the beginning, so that a folder that cannot be written to is noticed before all the work"""

    def __init__(self, path, with_psp_game=False):
        path = pathlib.Path(path).absolute()
        self.path = path / FILE if path.is_dir() else path
        self.folder = self.path.parent
        self.psp_game = self.folder / menu.FILE if with_psp_game else menu.game_in(self.folder)
        self._new = self._beside(self.path)

    @staticmethod
    def _beside(path):
        return path.with_name(f".{path.name}.{os.getpid()}.new")

    def refuse_rom(self, rom):
        if self.path.exists() and self.path.samefile(rom):
            raise Problem("out_is_rom")

    def __enter__(self):
        if self.folder == own_folder():  # not there before the first start of the game
            try:
                self.folder.mkdir(parents=True, exist_ok=True)
            except OSError as error:
                raise self._problem(error) from error
        if not self.folder.is_dir():
            raise Problem("out_no_folder", path=self.folder)
        try:
            if self.path.is_dir():
                raise IsADirectoryError(errno.EISDIR, os.strerror(errno.EISDIR))
            check_space(self.folder, NEEDED)
            self._new.touch()
        except OSError as error:
            raise self._problem(error) from error
        return self

    def __exit__(self, *_):
        self._new.unlink(missing_ok=True)
        if self.psp_game:
            self._beside(self.psp_game).unlink(missing_ok=True)

    def put(self, file, psp_game=None):
        """`psp_game`: the bytes of the game for the PSP with the new menu, if it lies there"""
        try:
            self._write(self._new, file.read_bytes())
            if psp_game:
                self._write(self._beside(self.psp_game), psp_game)
                os.replace(self._beside(self.psp_game), self.psp_game)
            os.replace(self._new, self.path)
        except OSError as error:
            raise self._problem(error) from error
        return self.path

    @staticmethod
    def _write(path, data):
        with path.open("wb") as end:
            end.write(data)
            end.flush()
            os.fsync(end.fileno())

    def _problem(self, error):
        if error.errno == errno.ENOSPC:
            return no_space(self.folder, NEEDED)
        return Problem("out_unwritable", path=self.folder, why=error.strerror)
