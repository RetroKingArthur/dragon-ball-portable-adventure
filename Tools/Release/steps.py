"""What the builders of the downloads share: Tools/Release/build.py for the game, Tools/Setup/build.py for the setup"""
import hashlib
import pathlib
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
SYSTEM = {"win32": "windows", "darwin": "macos"}.get(sys.platform, "linux")


def run(*command, **more):
    print("+", *command, flush=True)
    subprocess.run([str(word) for word in command], check=True, **more)


def _nobody(entry):  # the download shall not name who has built it
    entry.uid = entry.gid = 0
    entry.uname = entry.gname = ""
    return entry


def pack(archive, parts):
    """`parts`: pairs of a file or folder and its name in the archive. A .tar.gz keeps links and the right to be started, a .zip does not"""
    if archive.suffix == ".zip":
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as file:
            for part, name in parts:
                file.write(part, name)
    else:
        with tarfile.open(archive, "w:gz") as file:
            for part, name in parts:
                file.add(part, name, filter=_nobody)
    _show_sum(archive)


def copy(file, to):
    shutil.copy2(file, to)
    _show_sum(to)


def _show_sum(file):
    print(f"{hashlib.sha256(file.read_bytes()).hexdigest()}  {file.name}")


def pack_disk(image, title, parts):
    """For a Mac: a disk that opens with a click, with the program in it"""
    with tempfile.TemporaryDirectory(prefix="disk-") as folder:
        disk = pathlib.Path(folder)
        for part, name in parts:
            if part.is_dir():
                shutil.copytree(part, disk / name, symlinks=True)
            else:
                shutil.copy2(part, disk / name)
        command = ["hdiutil", "create", "-ov", "-volname", title, "-fs", "HFS+", "-format", "UDZO", "-uid", "0", "-gid", "0", "-srcfolder", disk, image]
        for attempts_left in (2, 1, 0):  # "Resource busy" happens when the system still looks at the disk
            try:
                run(*command)
                break
            except subprocess.CalledProcessError:
                if attempts_left == 0:
                    raise
                time.sleep(5)
    _show_sum(image)
