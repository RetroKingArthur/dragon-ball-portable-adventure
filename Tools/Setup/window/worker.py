"""Does the work in a thread of its own, so that the window stays alive. The window asks for news: only its own thread may touch it."""
import queue
import threading

from work.problem import Problem, Stopped
from work.stop import Stop


class Worker:
    def __init__(self, job):
        self._news = queue.SimpleQueue()
        self._stop = Stop()
        self._job = job  # install/jobs.py
        threading.Thread(target=self._work, daemon=True).start()

    def stop(self):
        self._stop.now()

    def news(self):
        """All since the last time: ("step", name, share), and one of these as the last: ("done", what the job gives), ("stopped",), ("problem", Problem)"""
        found = []
        while not self._news.empty():
            found.append(self._news.get())
        return found

    def _work(self):
        try:
            self._news.put(("done", self._job(lambda step, share: self._news.put(("step", step, share)), self._stop)))
        except Stopped:
            self._news.put(("stopped",))
        except Problem as problem:
            self._news.put(("problem", problem))
        except Exception as error:  # the window must not wait for ever
            self._news.put(("problem", Problem("unexpected", why=repr(error))))
