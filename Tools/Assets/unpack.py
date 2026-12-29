"""The packing of the GBA's own library: single bytes, and copies from what was unpacked before."""


def unpack(rom, address):
    kind, size = rom.byte(address), rom.word(address) >> 8
    if kind != 0x10:
        raise ValueError(f"{address:#x} is not packed")
    at = address + 4
    out = bytearray()
    while len(out) < size:
        flags = rom.byte(at)
        at += 1
        for bit in range(7, -1, -1):
            if len(out) >= size:
                break
            if flags >> bit & 1:
                first, second = rom.byte(at), rom.byte(at + 1)
                at += 2
                back = ((first & 15) << 8 | second) + 1
                for _ in range((first >> 4) + 3):
                    out.append(out[-back])
            else:
                out.append(rom.byte(at))
                at += 1
    return bytes(out[:size])
