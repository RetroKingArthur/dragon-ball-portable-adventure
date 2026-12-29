"""The entry of the game in the PSP's menu gets its pictures and its music from the player's own ROM. The game shows the same pictures with its saved games: it reads them from its own file."""
from psp import eboot, music, pictures

FILE = "EBOOT.PBP"


def game_in(folder):
    """The game's own file, if it lies there"""
    file = folder / FILE
    return file if file.is_file() and eboot.is_the_game(file) else None


def dress(game, folder, converted, stop):
    """The bytes of the new file; `game` itself stays as it is"""
    data = folder / converted
    song = music.song(folder, converted, stop)
    icon, background = pictures.icon(data), pictures.background(data)
    stop.check()
    return eboot.dressed(game.read_bytes(), {eboot.ICON: icon, eboot.BACKGROUND: background, eboot.MUSIC: song})
