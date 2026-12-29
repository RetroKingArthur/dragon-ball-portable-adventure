"""Runs Tools/Assets/convert.py in a process of its own: beside a window, in the same process, it needs five times as long, and a process can be stopped at any moment."""
import errno
import multiprocessing
import signal

from work import parts
from work.problem import Problem


def _work(roms, folder, news):
    signal.signal(signal.SIGINT, signal.SIG_IGN)  # Ctrl+C reaches both, and the other process ends this one
    try:
        converter = parts.converter()
        from rom import Rom
        plan = converter.Plan([Rom(rom) for rom in roms])
        steps = plan.steps()
        converter.write(plan, folder, tell=lambda text: None, begin=lambda step: news.send(("begin", step, steps.index(step) / len(steps))))
        news.send(("done",))
    except OSError as error:
        news.send(("no_space",) if error.errno == errno.ENOSPC else ("failed", str(error)))
    except Exception as error:
        news.send(("failed", repr(error)))


def convert(roms, folder, stop, begin):
    """`begin` hears the name of each step before it is done (convert.py: Plan.steps), and the share of all steps that is over"""
    # "spawn" on every system: a copy of a process that has a window and threads is not safe
    context = multiprocessing.get_context("spawn")
    news, send = context.Pipe(duplex=False)
    process = context.Process(target=_work, args=(roms, folder, send), daemon=True)
    process.start()
    send.close()  # so that `news` ends when the process does
    try:
        stop.watch(process.kill)
        try:
            while True:
                kind, *what = news.recv()
                if kind != "begin":
                    break
                begin(*what)
        except EOFError:
            kind, what = "failed", ["the converter ended without a word"]
    finally:
        process.kill()  # does nothing when it is over
        process.join()
        news.close()
    stop.check()
    if kind == "no_space":
        raise OSError(errno.ENOSPC, "")
    if kind == "failed":
        raise Problem("unexpected", why=what[0])
