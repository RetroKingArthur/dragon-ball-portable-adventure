"""What the button of the window or a command does. A job hears `tell` (a step and the share that is done) and `stop`"""
from work.maker import Maker
from work.problem import Problem
from work.roms import Roms


def install(place, roms):
    """`place`: an Installation or a Stick. Without ROMs only the game, when its data is there. Says whether all shortcuts could be made"""
    if not roms and not place.has_good_data():
        raise Problem("no_rom_chosen")
    return lambda tell, stop: place.install(roms, tell, stop)


def make_file(out, roms):
    roms = Roms(roms).paths()
    return lambda tell, stop: Maker(roms, out, tell, stop).make()
