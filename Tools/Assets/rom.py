"""Reads the ROM by address."""
import hashlib
import struct

import editions

START = 0x08000000


class Rom:
    """`places`: where things lie in it, for the language that is chosen"""

    def __init__(self, path):
        self.path = path
        self.data = path.read_bytes()
        self.sha1 = hashlib.sha1(self.data).hexdigest()
        self.edition = editions.of(self.sha1)
        if self.edition is None:
            raise ValueError(f"{path} is none of the versions of the game that are known")
        self.speak(self.edition.languages[0])

    def speak(self, language):
        self.language = language
        self.places = self.edition.places(language)

    def bytes(self, address, size):
        at = address - START
        if at < 0 or at + size > len(self.data):
            raise ValueError(f"{address:#x} is not in the ROM")
        return self.data[at:at + size]

    def read(self, form, address):
        """Several values, `form` as in Python's struct"""
        form = "<" + form
        return struct.unpack(form, self.bytes(address, struct.calcsize(form)))

    def byte(self, address):
        return self.data[address - START]

    def word(self, address):
        return self.read("I", address)[0]

    def look(self, form, address):
        """Animation and variant, with the numbers of the USA version"""
        return self.places.ANIMATIONS.look(*self.read(form, address))
