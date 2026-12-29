# The recipe for PyInstaller: Python, the window, the converter and this system's `package` in one program.
# build.py calls it, after it has built `package`, the game and the icon.
import os
import sys

ROOT = os.path.dirname(os.path.dirname(SPECPATH))
MADE = os.path.join(ROOT, "build", "setup")
MAC = sys.platform == "darwin"
SYSTEM = {"win32": "windows", "darwin": "macos"}.get(sys.platform, "linux")
PROGRAMS = [os.path.join(ROOT, "build", "release", SYSTEM, "game", "Tools", "Package", name + (".exe" if sys.platform == "win32" else "")) for name in ("package", "atracdenc")]
ICON = os.path.join(MADE, "icon", "setup")

with open(os.path.join(ROOT, "Tools", "Release", "version.txt")) as file:
    VERSION = file.read().strip()

# As a "binary", so that PyInstaller also takes the libraries that it needs and lets it find them there
a = Analysis(
    [os.path.join(SPECPATH, "start.py")],
    pathex=[SPECPATH, os.path.join(ROOT, "Tools", "Assets")],
    binaries=[(program, ".") for program in PROGRAMS],
    datas=[(ICON + ".png", "."), *((os.path.join(ROOT, "build", "release", name), ".") for name in ("game.tar.gz", "advanced-adventure-psp.zip"))],
    hiddenimports=["convert", "editions", "rom", "png"],  # loaded by name (work/parts.py)
    excludes=["ssl", "sqlite3", "unittest", "pydoc", "lib2to3"],
)
pyz = PYZ(a.pure)
if MAC:
    exe = EXE(pyz, a.scripts, [], exclude_binaries=True, name="setup", console=False, upx=False)
    folder = COLLECT(exe, a.binaries, a.datas, name="setup-parts", upx=False)
    app = BUNDLE(
        folder,
        name="Advanced Adventure Setup.app",
        icon=ICON + ".icns",
        bundle_identifier="fan.advanced-adventure.setup",
        info_plist={
            "CFBundleDisplayName": "Advanced Adventure Setup",
            "CFBundleShortVersionString": VERSION,
            "LSMinimumSystemVersion": "13.0",
            "NSRequiresAquaSystemAppearance": False,  # dark when the system is dark
            # So that a ROM can be dragged onto the program
            "CFBundleDocumentTypes": [{"CFBundleTypeName": "Game Boy Advance ROM", "CFBundleTypeRole": "Viewer", "LSHandlerRank": "Alternate",
                                       "CFBundleTypeExtensions": ["gba"], "LSItemContentTypes": ["public.data"]}],
        },
    )
else:
    exe = EXE(pyz, a.scripts, a.binaries, a.datas, [], name="advanced-adventure-setup", icon=ICON + ".ico", console=False, upx=False)
