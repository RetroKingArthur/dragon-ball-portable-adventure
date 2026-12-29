"""Runs Tools/Package, which makes one file of the converted folder"""
import subprocess

from work import parts, programs
from work.problem import Problem

FOLDER = "extracted"
FILE = "dragonball.data"
LETTERS = b"DBAA"  # it begins with them and its form: src/Engine/Assets/Package/Form.hpp


def _start(*words, folder=None):
    return programs.start(parts.packer(), *words, folder=folder)


def versions():
    """The form of the file that it writes, and the version of the converter that it reads"""
    try:
        answer = _start("--version").communicate(timeout=30)[0]
        name, form, version = answer.split()
        if name == "package":
            return int(form), int(version)
    except (OSError, ValueError, subprocess.TimeoutExpired) as error:
        raise Problem("parts_missing", part=f"{parts.PACKER}: {error}") from error
    raise Problem("parts_missing", part=f"{parts.PACKER}: {answer.strip()}")


def pack(folder, stop, tell):
    """Makes FILE of FOLDER, both inside of `folder`. `tell` hears a share from 0 to 1.
    Only these two names are given to the program: it would not understand every letter that the path to them may have on Windows."""
    last = ""
    process = _start("--steps", FOLDER, FILE, folder=folder)
    with process:
        try:
            stop.watch(process.kill)
            for line in process.stdout:
                words = line.split()
                if len(words) == 3 and words[0] == "step":
                    tell(int(words[1]) / int(words[2]))
                elif words:
                    last = line.strip()
        except BaseException:
            process.kill()
            raise
    stop.check()
    if process.returncode != 0:
        raise Problem("packer_failed", why=last or f"it ended with {process.returncode}")
    return folder / FILE


def is_good(file):
    """Is it there, and made for this version of the game? Then an update needs no ROM"""
    size = len(LETTERS) + 4
    try:
        with file.open("rb") as data:
            head = data.read(size)
    except OSError:
        return False
    return len(head) == size and head.startswith(LETTERS) and int.from_bytes(head[-4:], "little") == versions()[0]
