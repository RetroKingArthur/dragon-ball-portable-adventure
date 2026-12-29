#!/usr/bin/env python3
"""The setup: installs the game with the data from your own ROMs, updates it and takes it away.

    python3 Tools/Setup/start.py                      the window
    python3 Tools/Setup/start.py --rom X              installs without a window; --rom can be given several times
    python3 Tools/Setup/start.py --rom X --out Y      only makes dragonball.data
"""
import multiprocessing
import sys

import command_line
import console


def main():
    # The Finder of older Macs adds a number of the process
    arguments = [word for word in sys.argv[1:] if not word.startswith("-psn_")]
    if any(word.startswith("-") for word in arguments):
        console.open_for_text()
        return command_line.run(arguments)
    from window.window import Window  # only here: the command line also works where there is no screen
    Window(arguments).run()
    return 0


if __name__ == "__main__":
    multiprocessing.freeze_support()  # the finished program is also started for the converter
    sys.exit(main())
