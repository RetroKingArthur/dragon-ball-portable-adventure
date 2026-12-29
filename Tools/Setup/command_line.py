"""The setup without a window, for people and for a pipeline. It ends with 0 when all went well, 1 when not, 2 for wrong options, 130 when it was stopped."""
import argparse
import pathlib
import signal
import sys

from install import jobs
from install.installation import Installation
from install.places import of_this_computer
from install.stick import Stick
from words import say, say_content, say_problem, say_step
from work.problem import Problem, Stopped
from work.roms import Roms
from work.stop import Stop


def _options(arguments):
    parser = argparse.ArgumentParser(prog="setup", description=say("help"))
    parser.add_argument("files", nargs="*", type=pathlib.Path, help=say("help_file"))
    parser.add_argument("--rom", action="append", default=[], type=pathlib.Path, help=say("help_rom"))
    parser.add_argument("--out", type=pathlib.Path, help=say("help_out"))
    parser.add_argument("--psp", type=pathlib.Path, help=say("help_psp"))
    parser.add_argument("--uninstall", action="store_true", help=say("help_uninstall"))
    parser.add_argument("--saved-games-too", action="store_true", help=say("help_saved_too"))
    parser.add_argument("--selftest", action="store_true", help=say("help_selftest"))
    options = parser.parse_args(arguments)
    options.rom += options.files
    if not options.rom and not options.selftest and not options.uninstall:
        parser.error(say("out_needs_rom"))
    return options


class _Steps:
    """Shows how far it is: a line for each step, and the percents where they can be written over"""

    def __init__(self):
        self.step = None
        self.live = sys.stdout.isatty()

    def __call__(self, step, share):
        if step != self.step:
            if self.step and self.live:
                print()
            self.step = step
            print(f"{say_step(step)}", end="" if self.live else "\n", flush=True)
        if self.live:
            print(f"\r{share:4.0%}  {say_step(step)}", end="", flush=True)

    def end(self):
        if self.step and self.live:
            print()


def _stop_like_a_key(*_):
    raise KeyboardInterrupt


def _place(psp):
    return Stick(psp) if psp else Installation(of_this_computer())


def _uninstall(place, saved_games_too):
    if not place.is_there():
        raise Problem("not_there")
    place.remove(saved_games_too)
    print(say("uninstalled"))


def _install(files, out, psp):
    roms = Roms(files)
    place = None if out else _place(psp)
    print(say_content(roms))
    steps = _Steps()
    signal.signal(signal.SIGTERM, _stop_like_a_key)
    try:
        job = jobs.make_file(out, roms.paths()) if out else jobs.install(place, roms.paths())
        made = job(steps, Stop())
    finally:
        steps.end()
    if out:
        print(say("written", path=made))
    else:
        print(say("written" if made else "find_folder", path=place.game))


def run(arguments):
    options = _options(arguments)
    try:
        if options.selftest:
            import selftest  # only here: it needs the library of the window, the work does not
            print(say("selftest_good", what=selftest.run()))
        elif options.uninstall:
            _uninstall(_place(options.psp), options.saved_games_too)
        else:
            _install(options.rom, options.out, options.psp)
        return 0
    except Problem as problem:
        print(say_problem(problem), file=sys.stderr)
        return 1
    except (KeyboardInterrupt, Stopped):
        print(say("stopped"), file=sys.stderr)
        return 130
    except Exception as error:  # a program without a console would show a window and wait
        print(say("unexpected", why=repr(error)), file=sys.stderr)
        return 1
