"""Text for the terminal, also from the program for Windows, which is built without a console and has nowhere to write to."""
import os
import sys


def _attach_windows_console():
    import ctypes
    parent = -1
    if ctypes.windll.kernel32.AttachConsole(parent):
        return open("CONOUT$", "w", encoding="utf-8", errors="replace", buffering=1)
    return None


def open_for_text():
    if sys.stdout is None or sys.stderr is None:
        there = _attach_windows_console() if sys.platform == "win32" else None
        nowhere = there or open(os.devnull, "w", encoding="utf-8")
        sys.stdout = sys.stdout or nowhere
        sys.stderr = sys.stderr or nowhere
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(errors="replace")  # a path may have letters that the terminal does not know
