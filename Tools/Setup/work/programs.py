"""Starts the programs that lie beside this one"""
import subprocess
import sys

from work.problem import Problem


def start(program, *words, folder=None):
    # stderr comes with the rest: nobody would read a second pipe, and the program would wait when it is full
    return subprocess.Popen([str(program), *words], cwd=folder, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            encoding="utf-8", errors="replace", creationflags=subprocess.CREATE_NO_WINDOW if sys.platform == "win32" else 0)


def run(program, *words, folder, stop):
    with start(program, *words, folder=folder) as process:
        try:
            stop.watch(process.kill)
            said = process.communicate()[0].split("\n")
        except BaseException:
            process.kill()
            raise
    stop.check()
    if process.returncode != 0:
        raise Problem("packer_failed", why=next((line for line in reversed(said) if line.strip()), f"{program.name} ended with {process.returncode}"))
