"""The game's own folder on this computer, with its saved games. It looks for its data there first, so it may lie anywhere itself."""
import os
import pathlib
import sys

NAME = "Advanced Adventure"  # as in src/Platform/Desktop/Files/FileSystem.cpp


def own_folder():
    """The same as SDL_GetPrefPath gives the game. None: this system does not say where"""
    if sys.platform == "win32":
        place = os.environ.get("APPDATA")
        return pathlib.Path(place) / NAME if place else None
    try:
        home = pathlib.Path.home()
    except RuntimeError:
        return None
    if sys.platform == "darwin":
        return home / "Library/Application Support" / NAME
    return pathlib.Path(os.environ.get("XDG_DATA_HOME") or home / ".local/share") / NAME
