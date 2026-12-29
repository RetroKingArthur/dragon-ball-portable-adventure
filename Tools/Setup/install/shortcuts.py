"""The ways to the game: on the desktop and in the menu of the programs. A Mac needs none."""
import os
import subprocess
import sys

from install.game_folder import NAME
from work.person import environment

LINUX_FILE = "advanced-adventure.desktop"
LINK = """
$link = (New-Object -ComObject WScript.Shell).CreateShortcut($env:LINK_FILE)
$link.TargetPath = $env:LINK_TO
$link.WorkingDirectory = Split-Path $env:LINK_TO
$link.Save()
"""


def _files(places):
    name = f"{NAME}.lnk" if sys.platform == "win32" else LINUX_FILE
    return [folder / name for folder in (places.desktop, places.menu) if folder]


def make(places, game):
    """False if one could not be made: the game is installed all the same"""
    good = True
    for file in _files(places):
        try:
            file.parent.mkdir(parents=True, exist_ok=True)
            (_windows_link if sys.platform == "win32" else _linux_entry)(file, game)
        except (OSError, subprocess.SubprocessError):
            good = False
    return good


def remove(places):
    for file in _files(places):
        file.unlink(missing_ok=True)


def _windows_link(file, game):
    powershell = os.path.join(os.environ["SYSTEMROOT"], r"System32\WindowsPowerShell\v1.0\powershell.exe")
    subprocess.run([powershell, "-NoProfile", "-NonInteractive", "-Command", LINK], check=True, timeout=60, capture_output=True,
                   env={**os.environ, "LINK_FILE": str(file), "LINK_TO": str(game)}, creationflags=subprocess.CREATE_NO_WINDOW)
    if not file.is_file():
        raise FileNotFoundError(file)


def _in_quotes(path):
    """As the rules for these files want it: first for the command, then for the file"""
    for sign in '\\"`$':
        path = path.replace(sign, "\\" + sign)
    return '"' + path.replace("\\", "\\\\").replace("%", "%%") + '"'


def _linux_entry(file, game):
    icon = str(game.parent / "icon.png").replace("\\", "\\\\")
    file.write_text(f"[Desktop Entry]\nType=Application\nName={NAME}\nExec={_in_quotes(str(game))}\nIcon={icon}\nCategories=Game;\nTerminal=false\n", encoding="utf-8")
    file.chmod(0o755)
    try:  # GNOME asks otherwise before it starts something from the desktop
        subprocess.run(["gio", "set", str(file), "metadata::trusted", "true"], capture_output=True, timeout=10, env=environment())
    except (OSError, subprocess.TimeoutExpired):
        pass
