"""The wish to stop, from another thread than the one that works"""
import threading

from work.problem import Stopped


class Stop:
    def __init__(self):
        self._wanted = threading.Event()
        self._kill = None

    def now(self):
        self._wanted.set()
        if self._kill:
            self._kill()

    def check(self):
        if self._wanted.is_set():
            raise Stopped

    def watch(self, kill):
        """How to end the process that works now. Called again when it is over already, `kill` has to do nothing"""
        self._kill = kill
        if self._wanted.is_set():  # it came while the process was starting
            kill()
