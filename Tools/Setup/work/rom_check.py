"""Which version of the game is this? If it is none, says as plainly as possible what it is instead"""
import hashlib

from work import parts
from work.problem import Problem

SIZE = 16 * 1024 * 1024
ARCHIVES = (b"PK\x03\x04", b"7z\xbc\xaf\x27\x1c", b"Rar!", b"\x1f\x8b")
OUR_DATA = b"DBAA"
# The head of a cartridge: three letters for the game, one for the region
CODE_PLACE = slice(0xAC, 0xB0)
CODES = {b"BDVE": "USA", b"BDVP": "Europe", b"BDVJ": "Japan", b"BDVK": "Korea"}


def _what_it_is(head, found, editions):
    code = head[CODE_PLACE]
    if head.startswith(ARCHIVES):
        return Problem("rom_is_archive")
    if head.startswith(OUR_DATA):
        return Problem("rom_is_data")
    if code in CODES:
        edition = next(edition for edition in editions if edition.name == CODES[code])
        return Problem("rom_changed", edition=edition.name, sha1=edition.sha1)
    return Problem("rom_other", size=f"{SIZE:,}", found=f"{found:,}")


def edition_of(path):
    parts.converter()
    import editions
    edition = None
    try:
        if path.is_dir():
            raise Problem("rom_is_folder", path=path)
        size = path.stat().st_size
        with path.open("rb") as file:
            head = file.read(CODE_PLACE.stop)
            file.seek(0)
            if size == SIZE:  # another size is not read as a whole: it may be a film
                edition = editions.of(hashlib.file_digest(file, "sha1").hexdigest())
    except FileNotFoundError:
        raise Problem("rom_missing", path=path) from None
    except OSError as error:
        raise Problem("rom_unreadable", path=path, why=error.strerror) from error
    if edition is None:
        raise _what_it_is(head, size, editions.ALL)
    return edition
