"""Starting programs of the system for the person"""
import os
import sys


def environment():
    """That of the person: on Linux the finished program sets its own libraries, which other programs must not load"""
    result = dict(os.environ)
    before = result.pop("LD_LIBRARY_PATH_ORIG", None)
    if before is not None:
        result["LD_LIBRARY_PATH"] = before
    elif getattr(sys, "frozen", False):
        result.pop("LD_LIBRARY_PATH", None)
    return result
