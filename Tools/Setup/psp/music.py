"""What the menu of the PSP plays while the game is chosen: the beginning of the title's song, in a format that the menu knows."""
import struct

from work import packer, parts, programs
from work.problem import Problem

TITLE_SONG = 1
SECONDS = 16  # 265 KB. On a real PSP 25 seconds (414 KB) stay silent
LARGEST = 350 * 1000  # as much as games that were sold have

SAMPLES_OF_FRAME = 1024
DELAY = 2048  # samples that a decoder gives before the first of the song
DECODER_KEEPS = 69  # samples that never come out at the end


def chunks(file):
    """name: (where its content begins, size)"""
    found, at = {}, 12
    while at + 8 <= len(file):
        name, size = struct.unpack_from("<4sI", file, at)
        found[name] = at + 8, size
        at += 8 + size + size % 2
    return found


def with_loop(made):
    """atracdenc's file has no loop and does not name the delay; without them the menu stays silent"""
    file = bytearray(made)
    there = chunks(file)
    frame = struct.unpack_from("<H", file, there[b"fmt "][0] + 12)[0]
    samples = there[b"data"][1] // frame * SAMPLES_OF_FRAME - DELAY - DECODER_KEEPS
    fact, size = there[b"fact"]
    struct.pack_into("<2I", file, fact, samples, DELAY)
    # Length of a sample in ns, note 60, one loop, 24 bytes for it: from the first sample to the last, for ever
    loop = struct.pack("<15I", 0, 0, 22676, 60, 0, 0, 0, 1, 24, 0, 0, DELAY, DELAY + samples - 1, 0, 0)
    file[fact + size:fact + size] = struct.pack("<4sI", b"smpl", len(loop)) + loop
    struct.pack_into("<I", file, 4, len(file) - 8)
    return bytes(file)


def song(folder, converted, stop):
    """`converted`: the name of the converted data in `folder`"""
    programs.run(parts.packer(), "--song", converted, str(TITLE_SONG), str(SECONDS), "menu.wav", folder=folder, stop=stop)
    programs.run(parts.encoder(), "-e", "atrac3", "-i", "menu.wav", "-o", "menu.at3", folder=folder, stop=stop)
    made = (folder / "menu.at3").read_bytes()
    if not made.startswith(b"RIFF") or not {b"fmt ", b"fact", b"data"} <= chunks(made).keys() or len(made) > LARGEST:
        raise Problem("packer_failed", why=f"the music for the menu has {len(made)} bytes")
    return with_loop(made)
