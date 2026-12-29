#!/usr/bin/env python3
"""Builds the game and the setup that holds it for the system that it runs on, tries it, and packs the download into build/setup.

    python3 Tools/Setup/build.py
"""
import argparse
import os
import pathlib
import shutil
import subprocess
import sys

from icon import write_icons

HERE = pathlib.Path(__file__).resolve().parent
sys.path.append(str(HERE.parent / "Release"))
from steps import ROOT, SYSTEM, copy, pack, pack_disk, run  # noqa: E402

OUT = ROOT / "build/setup"
PSP_GAME = ROOT / "build/release/advanced-adventure-psp.zip"  # a part of the setup, and made for no system in particular
PROGRAM = {"windows": "advanced-adventure-setup.exe", "macos": "Advanced Adventure Setup.app", "linux": "advanced-adventure-setup"}[SYSTEM]
START = "Advanced Adventure Setup.app/Contents/MacOS/setup" if SYSTEM == "macos" else PROGRAM
OLDEST_MAC = "13.0"
# `package` only reads PNG files with SDL
NOT_NEEDED = ["AUDIO", "VIDEO", "GPU", "RENDER", "CAMERA", "JOYSTICK", "HAPTIC", "HIDAPI", "POWER", "SENSOR", "DIALOG", "TRAY"]


def cmake(source, folder, *options):
    system = {
        "macos": [f"-DCMAKE_OSX_DEPLOYMENT_TARGET={OLDEST_MAC}"],
        "windows": ["-DCMAKE_C_COMPILER=gcc", "-DCMAKE_CXX_COMPILER=g++"],  # MinGW, as for the game
        "linux": [],
    }[SYSTEM]
    run("cmake", "-G", "Ninja", "-S", source, "-B", folder, "-DCMAKE_BUILD_TYPE=Release", *system, *options)


def build_package(jobs):
    """With SDL as a part of it, of which only reading pictures is needed"""
    cmake(ROOT, OUT / "cmake", "-DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=NEVER", "-DSDL_UNIX_CONSOLE_BUILD=ON", *(f"-DSDL_{part}=OFF" for part in NOT_NEEDED))
    run("cmake", "--build", OUT / "cmake", "--target", "package", "atracdenc", "--parallel", jobs)


def build_game(jobs):
    run(sys.executable, ROOT / "Tools/Release/build.py", "--jobs", jobs)


def build_program():
    write_icons(OUT / "icon")
    run(sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean", "--distpath", OUT / "program", "--workpath", OUT / "pyinstaller", HERE / "setup.spec")


def try_program():
    """Without the folders of this computer, so that nothing is found by luck"""
    few = {name: value for name, value in os.environ.items() if name.upper() in ("SYSTEMROOT", "TEMP", "TMP", "TMPDIR", "HOME", "USERPROFILE")}
    run(sys.executable, HERE / "start.py", "--selftest", env=few, timeout=120)  # first from here: the program for Windows cannot say what is wrong
    run(OUT / "program" / START, "--selftest", env=few, timeout=120)


def pack_program():
    """The program and a text that says how to use it. For Windows only the program: it is one file"""
    loaded = OUT / "cmake/_deps"
    others = [(HERE / "README.txt", "README.txt"), (ROOT / "LICENSE", "LICENSE.txt"),
              (loaded / "atracdenc-src/LICENSE", "LICENSE-atracdenc.txt"), (loaded / "gha-src/LICENSE", "LICENSE-libgha.txt"),
              (loaded / "gha-src/src/3rd/kissfft/COPYING", "LICENSE-kissfft.txt")]
    program = OUT / "program" / PROGRAM
    if SYSTEM == "macos":
        pack_disk(OUT / "advanced-adventure-macos.dmg", "Advanced Adventure", [(program, PROGRAM), *others])
    elif SYSTEM == "windows":
        copy(program, OUT / "advanced-adventure-windows.exe")
    else:
        pack(OUT / "advanced-adventure-linux.tar.gz", [(program, f"Advanced Adventure/{PROGRAM}"), *((file, f"Advanced Adventure/{name}") for file, name in others)])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--jobs", type=int, default=os.cpu_count())
    parser.add_argument("--unpacked", action="store_true", help="without the download")
    options = parser.parse_args()
    if not PSP_GAME.is_file():
        sys.exit(f"{PSP_GAME} is missing: python3 Tools/Release/build.py --for psp")
    shutil.rmtree(OUT, ignore_errors=True)
    build_package(options.jobs)
    build_game(options.jobs)
    build_program()
    try_program()
    if not options.unpacked:
        pack_program()


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        sys.exit(f"{error.cmd[0]} ended with {error.returncode}")
