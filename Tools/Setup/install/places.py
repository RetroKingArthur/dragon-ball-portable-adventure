"""Where the game and the ways to it lie on this computer. All of it belongs to the person alone, so no password is needed."""
import dataclasses
import os
import pathlib
import subprocess
import sys

from install.game_folder import NAME, own_folder
from work.person import environment

MAC_APP = f"{NAME}.app"
IN_LINUX = "advanced-adventure"


@dataclasses.dataclass(frozen=True)
class Places:
    program: pathlib.Path  # a folder; on a Mac the .app
    data: pathlib.Path  # the own folder of the game: dragonball.data, saved games, settings
    desktop: pathlib.Path | None = None  # folders for shortcuts
    menu: pathlib.Path | None = None


def of_this_computer():
    data = own_folder()
    if sys.platform == "darwin":
        return Places(_mac_programs() / MAC_APP, data)
    if sys.platform == "win32":
        return Places(pathlib.Path(os.environ["LOCALAPPDATA"]) / "Programs" / NAME, data, desktop=_windows_folder(0x10), menu=_windows_folder(0x02))
    home = pathlib.Path.home()
    return Places(home / ".local/opt" / IN_LINUX, data, desktop=_linux_desktop(home), menu=data.parent / "applications")


def _mac_programs():
    """Who may not write to the usual folder has one of their own. A game that is there already stays in its place"""
    usual, own = pathlib.Path("/Applications"), pathlib.Path.home() / "Applications"
    if (own / MAC_APP).exists() and not (usual / MAC_APP).exists():
        return own
    return usual if os.access(usual, os.W_OK) else own


def _windows_folder(number):
    """The desktop can lie elsewhere, in OneDrive for example: only the system knows"""
    import ctypes
    path = ctypes.create_unicode_buffer(260)
    found = ctypes.windll.shell32.SHGetFolderPathW(None, number, None, 0, path) == 0
    return pathlib.Path(path.value) if found and path.value else None


def _linux_desktop(home):
    try:
        answer = subprocess.run(["xdg-user-dir", "DESKTOP"], capture_output=True, text=True, timeout=5, env=environment()).stdout.strip()
    except (OSError, subprocess.TimeoutExpired):
        answer = ""
    folder = pathlib.Path(answer) if answer else home / "Desktop"
    return folder if folder.is_dir() and folder != home else None  # it names the home folder when there is none
