"""WAV files with one channel of 8 bits. Where the sound repeats stands in the `smpl` part."""
import struct


def _part(name, data):
    return name + struct.pack("<I", len(data)) + data + b"\0" * (len(data) % 2)


def write(path, samples, rate, loop_start):
    """`samples`: signed bytes; `loop_start`: None if it does not repeat. The note at this rate is middle C."""
    parts = _part(b"fmt ", struct.pack("<HHIIHH", 1, 1, rate, rate, 1, 8))
    loops = [] if loop_start is None else [struct.pack("<6I", 0, 0, loop_start, len(samples) - 1, 0, 0)]
    parts += _part(b"smpl", struct.pack("<9I", 0, 0, round(1e9 / rate), 60, 0, 0, 0, len(loops), 0) + b"".join(loops))
    parts += _part(b"data", bytes(sample ^ 0x80 for sample in samples))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"RIFF" + struct.pack("<I", 4 + len(parts)) + b"WAVE" + parts)


def read(path):
    data = path.read_bytes()
    at = 12
    samples = rate = loop_start = None
    while at < len(data):
        name, size = struct.unpack_from("<4sI", data, at)
        part = data[at + 8:at + 8 + size]
        at += 8 + size + size % 2
        if name == b"fmt ":
            rate = struct.unpack_from("<I", part, 4)[0]
        elif name == b"smpl" and struct.unpack_from("<I", part, 28)[0]:
            loop_start = struct.unpack_from("<I", part, 36 + 8)[0]
        elif name == b"data":
            samples = bytes(sample ^ 0x80 for sample in part)
    return samples, rate, loop_start
