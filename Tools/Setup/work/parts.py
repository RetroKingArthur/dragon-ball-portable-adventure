"""Where the parts are that do the work: inside of the finished program, or in this repository"""
import importlib
import pathlib
import sys

from work.problem import Problem

FROZEN = getattr(sys, "frozen", False)
ROOT = pathlib.Path(sys._MEIPASS) if FROZEN else pathlib.Path(__file__).resolve().parents[3]
ENDING = ".exe" if sys.platform == "win32" else ""
PACKER = f"package{ENDING}"
ENCODER = f"atracdenc{ENDING}"
BUILDS = {"win32": ("windows", "release/windows/game"), "darwin": ("mac", "release/macos/game")}.get(sys.platform, ("linux", "release/linux/game"))


def converter():
    """Tools/Assets/convert.py"""
    folder = str(ROOT / "Tools/Assets")
    if not FROZEN and folder not in sys.path:
        sys.path.append(folder)
    return importlib.import_module("convert")


def _program(name):
    places = [ROOT] if FROZEN else [ROOT / "build" / build / "Tools/Package" for build in BUILDS]
    for place in places:
        if (place / name).is_file():
            return place / name
    raise Problem("parts_missing", part=name)


def packer():
    """Tools/Package"""
    return _program(PACKER)


def encoder():
    """ThirdParty/atracdenc"""
    return _program(ENCODER)


def icon():
    return ROOT / "setup.png" if FROZEN else ROOT / "build/setup/icon/setup.png"


def game():
    """The packed game for this system: Tools/Release/build.py"""
    return _packed("game.tar.gz")


def psp_game():
    return _packed("advanced-adventure-psp.zip")


def _packed(name):
    file = (ROOT if FROZEN else ROOT / "build/release") / name
    if not file.is_file():
        raise Problem("parts_missing", part=file.name)
    return file
