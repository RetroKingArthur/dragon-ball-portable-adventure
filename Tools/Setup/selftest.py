"""Is the program complete? Needs no ROM and no screen, so a pipeline can ask the finished program."""
import pathlib
import subprocess
import sys
import tempfile
import tkinter
import zipfile

import window.window  # noqa: F401  only that it can be loaded
from install.installation import Installation
from install.places import Places
from install.stick import Stick
from work import packer, parts, programs
from work.problem import Problem
from work.stop import Stop


def run():
    converter = parts.converter()
    form, version = packer.versions()
    if version != converter.VERSION:
        raise Problem("parts_missing", part=f"package reads version {version}, the converter writes {converter.VERSION}")
    try:
        toolkit = tkinter.Tcl().eval("info patchlevel")  # finds its own files, but opens nothing
    except tkinter.TclError as error:
        raise Problem("parts_missing", part=f"Tcl/Tk: {error}") from error
    with tempfile.TemporaryDirectory(prefix="setup-") as folder:
        programs.run(parts.encoder(), "-h", folder=folder, stop=Stop())
    _install_and_remove()
    _update_on_stick()
    return f"converter {converter.VERSION}, package {form}, Tk {toolkit}"


def _install_and_remove():
    """The game that is packed in here, in a temporary folder: installed, started, updated and removed"""
    with tempfile.TemporaryDirectory(prefix="setup-") as folder:
        home = pathlib.Path(folder)
        name = "Advanced Adventure.app" if sys.platform == "darwin" else "advanced-adventure" if sys.platform != "win32" else "Advanced Adventure"
        ways = {} if sys.platform == "darwin" else {"desktop": home / "desktop", "menu": home / "menu"}
        there = Installation(Places(home / "programs" / name, home / "own", **ways))
        there.places.data.mkdir()
        saved = there.places.data / "saved.dat"
        for file in (saved, there.data):
            file.write_bytes(b"x")
        for _ in range(2):  # the second time over the first
            if not there.put():
                raise Problem("parts_missing", part="shortcuts")
        if sys.platform != "win32":  # there it has no window for text, and would open one
            subprocess.run([there.game, "--help"], check=True, capture_output=True, timeout=60)
        there.remove(with_saved_games=False)
        left = {file.name for file in home.rglob("*") if file.is_file()}
        if left != {"saved.dat"}:
            raise Problem("parts_missing", part=f"uninstalling leaves {sorted(left)}")
        there.remove(with_saved_games=True)
        if there.places.data.exists():
            raise Problem("parts_missing", part="uninstalling leaves the saved games")


def _update_on_stick():
    """Without a ROM: a game with data is there already"""
    with tempfile.TemporaryDirectory(prefix="setup-") as folder:
        root = pathlib.Path(folder)
        (root / "PSP/GAME/DragonBall").mkdir(parents=True)
        stick = Stick(root / "PSP/GAME")
        with zipfile.ZipFile(parts.psp_game()) as packed:
            stick.game.write_bytes(packed.read("DragonBall/EBOOT.PBP"))
        stick.data.write_bytes(packer.LETTERS + packer.versions()[0].to_bytes(4, "little"))
        before = stick.game.read_bytes()
        stick.install([], lambda step, share: None, Stop())
        if not stick.has_good_data() or stick.game.read_bytes() != before:
            raise Problem("parts_missing", part="the game for the PSP")
        stick.remove(with_saved_games=False)
        if stick.folder.exists():
            raise Problem("parts_missing", part="uninstalling from the PSP leaves something")
