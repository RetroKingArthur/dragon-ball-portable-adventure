#!/usr/bin/env python3
"""Builds the game, into build/release: for the PSP as a download, for a computer as a part of the setup (Tools/Setup).

    python3 Tools/Release/build.py                    for the system that it runs on
    python3 Tools/Release/build.py --for windows      for Windows, also from a Mac or Linux computer with MinGW
    python3 Tools/Release/build.py --for psp          for the PSP, with the PSPSDK in PSPDEV
    python3 Tools/Release/build.py --with-tools       also the programs that the setup makes the data with
"""
import argparse
import os
import pathlib
import plistlib
import shutil
import subprocess
import sys

from steps import ROOT, SYSTEM, pack, run

HERE = pathlib.Path(__file__).resolve().parent
sys.path.append(str(HERE.parent / "Setup"))
from icon import write_icons  # noqa: E402

import game_icon  # noqa: E402

OUT = ROOT / "build/release"
FOLDER = "Advanced Adventure"
APP = "Advanced Adventure.app"
OLDEST_MAC = "13.0"
TOOLS = ["package", "atracdenc"]
VERSION = (HERE / "version.txt").read_text().strip()


def options_for(system):
    if system == "macos":
        return [f"-DCMAKE_OSX_DEPLOYMENT_TARGET={OLDEST_MAC}"]
    if system == "windows":
        if SYSTEM != "windows":
            return [f"-DCMAKE_TOOLCHAIN_FILE={ROOT / 'src/Platform/Desktop/MinGW.cmake'}"]
        return ["-DCMAKE_C_COMPILER=gcc", "-DCMAKE_CXX_COMPILER=g++"]
    if system == "psp":
        return [f"-DCMAKE_TOOLCHAIN_FILE={pathlib.Path(os.environ['PSPDEV']) / 'psp/share/pspdev.cmake'}"]
    return []


def cmake(system, source, folder, *options):
    run("cmake", "-G", "Ninja", "-S", source, "-B", folder, "-DCMAKE_BUILD_TYPE=Release", *options_for(system), *options)


def build_game(system, work, jobs, tools):
    options = ["-DWARNINGS_STOP=OFF", "-DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=NEVER"]  # SDL becomes a part of the program, so that nothing has to lie beside it
    if system == "windows":
        options.append(f"-DPROGRAM_ICON={(work / 'icon/game.ico').as_posix()}")
    cmake(system, ROOT, work / "game", *options)
    run("cmake", "--build", work / "game", "--target", "dragonball", *tools, "--parallel", jobs)


def make_app(work):
    app = work / APP
    shutil.rmtree(app, ignore_errors=True)
    for part in ("MacOS", "Resources"):
        (app / "Contents" / part).mkdir(parents=True)
    shutil.copy2(work / "game/dragonball", app / "Contents/MacOS/dragonball")
    shutil.copy2(work / "icon/game.icns", app / "Contents/Resources/game.icns")
    about = {
        "CFBundleName": FOLDER,
        "CFBundleExecutable": "dragonball",
        "CFBundleIdentifier": "fan.advanced-adventure.game",
        "CFBundleIconFile": "game",
        "CFBundlePackageType": "APPL",
        "CFBundleShortVersionString": VERSION,
        "CFBundleVersion": VERSION,
        "LSMinimumSystemVersion": OLDEST_MAC,
        "LSApplicationCategoryType": "public.app-category.games",
        "NSHighResolutionCapable": True,
        "NSLocalNetworkUsageDescription": "To find a second player in your network.",
    }
    (app / "Contents/Info.plist").write_bytes(plistlib.dumps(about))
    run("strip", "-x", app / "Contents/MacOS/dragonball")
    run("codesign", "--force", "--sign", "-", app)  # no name in it; Apple's processors start nothing without
    return app


def pack_game(system, work):
    """The PSP's is a download. The others go into the setup, which puts this folder where it belongs"""
    text, ours = HERE / "README.txt", ROOT / "LICENSE"
    if system == "psp":
        licence = ROOT / "ThirdParty/psp-me-core/LICENSE.md"
        return pack(OUT / "advanced-adventure-psp.zip", [(work / "game/PSP/GAME/DragonBall/EBOOT.PBP", "DragonBall/EBOOT.PBP"), (text, "README.txt"), (ours, "LICENSE.txt"), (licence, "LICENSE-psp-me-core.md")])
    if system == "macos":
        parts = [(make_app(work), APP)]
    elif system == "windows":
        parts = [(work / "game/dragonball.exe", f"{FOLDER}/dragonball.exe"), (ours, f"{FOLDER}/LICENSE.txt")]
    else:
        run("strip", work / "game/dragonball")
        folder = "advanced-adventure"  # as in Tools/Setup/install/places.py
        parts = [(work / "game/dragonball", f"{folder}/dragonball"), (work / "icon/game.png", f"{folder}/icon.png"), (ours, f"{folder}/LICENSE.txt")]
    pack(OUT / "game.tar.gz", parts)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--for", dest="system", choices=sorted({SYSTEM, "windows", "psp"}), default=SYSTEM)
    parser.add_argument("--jobs", type=int, default=os.cpu_count())
    parser.add_argument("--with-tools", action="store_true")
    options = parser.parse_args()
    work = OUT / options.system
    write_icons(work / "icon", "game", game_icon.pixel)
    build_game(options.system, work, options.jobs, TOOLS if options.with_tools else [])
    pack_game(options.system, work)


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        sys.exit(f"{error.cmd[0]} ended with {error.returncode}")
