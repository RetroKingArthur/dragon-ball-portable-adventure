"""All of the work from the ROMs to dragonball.data. Knows no window."""
import errno
import pathlib
import tempfile

from psp import menu
from work import packer
from work.converting import convert
from work.problem import Problem
from work.roms import Roms
from work.target import Target, check_space, no_space

NEEDED = 100 * 1024 * 1024  # in the temporary folder
# Which share of the time is over when a part begins, as measured
CONVERTED = 0.25
PACKED = 0.95
DRESSED = 0.98


class Maker:
    """`tell` hears the name of a step (words.py: say_step) and the share of the work that is done, from 0 to 1"""

    def __init__(self, roms, out, tell, stop, psp_game=None):
        """`psp_game`: the game for the PSP, that is put beside the data. Otherwise one that lies there already only gets its menu"""
        self.roms = [pathlib.Path(rom) for rom in roms]
        self.out = out
        self.tell = tell
        self.stop = stop
        self.psp_game = psp_game

    def make(self):
        self.tell("rom", 0)
        roms = Roms(self.roms).paths()  # again: they can have changed since they were chosen
        target = Target(self.out, with_psp_game=self.psp_game is not None)
        for rom in roms:
            target.refuse_rom(rom)
        with target, tempfile.TemporaryDirectory(prefix="setup-", ignore_cleanup_errors=True) as folder:
            made, psp_game = self._make_in(pathlib.Path(folder), roms, self.psp_game or target.psp_game)
            self.stop.check()
            self.tell("put", DRESSED)
            return target.put(made, psp_game)

    def _make_in(self, folder, roms, psp_game):
        try:
            check_space(folder.parent, NEEDED)
            convert(roms, folder / packer.FOLDER, self.stop, lambda step, share: self.tell(f"convert {step}", CONVERTED * share))
            made = packer.pack(folder, self.stop, lambda share: self.tell("pack", CONVERTED + share * (PACKED - CONVERTED)))
            if psp_game:
                self.tell("dress", PACKED)
                psp_game = menu.dress(psp_game, folder, packer.FOLDER, self.stop)
            return made, psp_game
        except OSError as error:
            raise (no_space(folder.parent, NEEDED) if error.errno == errno.ENOSPC else Problem("unexpected", why=error)) from error
        except Problem as problem:
            if problem.name == "packer_failed":
                check_space(folder.parent, NEEDED // 4)  # the packer itself only says that it cannot write
            raise
