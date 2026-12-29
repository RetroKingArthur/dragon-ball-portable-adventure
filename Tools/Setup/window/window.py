"""The window: which ROMs, where to, one button, and what comes of it"""
import pathlib
import sys
import tkinter
from tkinter import filedialog, ttk

from install import jobs
from install.installation import Installation
from install.places import of_this_computer
from install.stick import Stick, connected
from window import look
from window.ask_uninstall import ask_uninstall
from window.rom_list import RomList
from window.worker import Worker
from words import say, say_content, say_edition, say_problem, say_step
from work import parts
from work.problem import Problem
from work.roms import Roms

WIDTH = 640
EDGE = 24
ASK_FOR_NEWS = 50  # milliseconds


class Window:
    def __init__(self, files=(), dark=None):
        look.sharp_on_windows()
        self.root = tkinter.Tk()
        self.root.withdraw()
        self.root.title(say("title"))
        if sys.platform != "darwin" and parts.icon().is_file():  # a Mac takes that of the program
            self.root.iconphoto(True, tkinter.PhotoImage(file=parts.icon()))
        look.dress(self.root, look.system_is_dark() if dark is None else dark)
        self.roms = Roms()
        self.out = tkinter.StringVar()
        self.where = tkinter.StringVar(value="on_computer")
        self.installation = Installation(of_this_computer())
        self.worker = None
        self.closing = False
        self._build()
        self._keys()
        self._show_ready()
        self.root.update_idletasks()
        self.root.minsize(WIDTH, self.root.winfo_reqheight())
        self.root.deiconify()
        if files:
            self.root.after_idle(self.take_roms, files)

    def run(self):
        self.root.mainloop()

    # What there is to see

    def _build(self):
        self.root.columnconfigure(0, weight=1)
        self.root.rowconfigure(0, weight=1)
        page = ttk.Frame(self.root, padding=EDGE)
        page.grid(sticky="nsew")
        page.columnconfigure(0, weight=1)
        ttk.Label(page, text=say("title"), style="Title.TLabel").grid(sticky="w", columnspan=2)
        self._text(page, say("intro"), "Quiet.TLabel").grid(sticky="w", columnspan=2, pady=(6, 16))
        self.list = RomList(page, self.roms, self.choose_roms, self.remove_rom)
        self.list.grid(sticky="ew", columnspan=2, pady=(0, 12))
        self.choices = self._places(page)

        self.bar = ttk.Progressbar(page, maximum=1.0)
        self.bar.grid(sticky="ew", pady=(14, 10), columnspan=2)
        self.headline = self._text(page, "", "Strong.TLabel")
        self.headline.grid(sticky="w", columnspan=2)
        self.detail = self._text(page, "", "Quiet.TLabel")
        self.detail.grid(sticky="nw", columnspan=2, pady=(2, 0))
        page.rowconfigure(self.detail.grid_info()["row"], weight=1, minsize=70)

        buttons = ttk.Frame(page)
        buttons.grid(sticky="e", columnspan=2, pady=(16, 0))
        self.uninstall_button = ttk.Button(buttons, text=say("uninstall"), command=self.uninstall)
        self.cancel_button = ttk.Button(buttons, text=say("cancel"), command=self.cancel)
        self.begin_button = ttk.Button(buttons, text=say("install"), style="Main.TButton", command=self.begin)
        self.begin_button.pack(side="right")

    def _text(self, page, text, style):
        return ttk.Label(page, text=text, style=style, wraplength=WIDTH - 2 * EDGE, justify="left")

    def _places(self, page):
        ttk.Label(page, text=say("where")).grid(sticky="w", columnspan=2, pady=(0, 4))
        ways = [ttk.Radiobutton(page, text=say(where), value=where, variable=self.where, command=self._change_place) for where in ("on_computer", "on_psp")]
        for way in ways:
            way.grid(sticky="w", columnspan=2)
        self.stick = ttk.Entry(page, textvariable=self.out), ttk.Button(page, text=say("choose_out"), command=self.choose_out)
        field, button = self.stick
        field.grid(sticky="ew", pady=(6, 0))
        self.out.trace_add("write", lambda *_: self.root.after_idle(field.xview_moveto, 1))  # the end of a long path says more
        button.grid(row=field.grid_info()["row"], column=1, padx=(8, 0), pady=(6, 0), sticky="ns")
        return *ways, *self.stick

    def _keys(self):
        for button in ("<Return>", "<KP_Enter>"):
            self.root.bind_class("TButton", button, lambda event: event.widget.invoke())
            self.root.bind_class("TEntry", button, lambda event: self.begin())
        self.root.bind("<Escape>", lambda event: self.cancel())
        self.root.bind("<Command-o>" if sys.platform == "darwin" else "<Control-o>", lambda event: self.choose_roms())
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        if sys.platform == "darwin":
            self.root.createcommand("::tk::mac::OpenDocument", lambda *files: self.take_roms(files))  # dragged onto the program
            self.root.createcommand("::tk::mac::Quit", self.close)

    # The choices

    def choose_roms(self):
        if self.worker:
            return
        files = filedialog.askopenfilenames(parent=self.root, title=say("choose_rom_title"), filetypes=[(say("kind_rom"), "*.gba"), (say("kind_all"), "*")])
        if files:
            self.take_roms(files)

    def choose_out(self):
        folder = filedialog.askdirectory(parent=self.root, title=say("choose_out_title"), initialdir=self.out.get() or None)
        if folder:
            self.out.set(str(pathlib.Path(folder)))
            self._show_ready()

    def take_roms(self, files):
        """Says at once which cannot be used; the others are on the list all the same"""
        if self.worker:
            return
        added, problems = [], []
        for file in files:
            try:
                added.append(say_edition(self.roms.add(pathlib.Path(file).absolute())))
            except Problem as problem:
                problems.append((pathlib.Path(file).name, problem))
        self._show_roms()
        if problems:
            self._show_problems(problems)
        else:
            self._show_ready(say("added", editions=", ".join(added)))
            self.begin_button.focus_set()

    def remove_rom(self, edition):
        self.roms.remove(edition)
        self._show_roms()
        self._show_ready(say("removed", edition=say_edition(edition)))

    def _show_roms(self):
        self.list.show()

    # The work

    def begin(self):
        if self.worker:
            return
        try:
            job = jobs.install(self._place(), self.roms.paths())
        except Problem as problem:
            return self._show_problem(problem)
        self.worker = Worker(job)
        self._show_working()
        self._ask_for_news()

    def uninstall(self):
        saved_too = ask_uninstall(self.root)
        if saved_too is None:
            return
        try:
            self._place().remove(saved_too)
        except Problem as problem:
            return self._show_problem(problem)
        self._rest()
        stay = say("saved_stay_psp") if self._is_for_psp() else say("saved_stay", path=self.installation.places.data)
        self._say("Good.TLabel", say("uninstalled"), say("nothing_stays") if saved_too else stay)

    def _is_for_psp(self):
        return self.where.get() == "on_psp"

    def _place(self):
        """Where the game goes, or a Problem while there is none"""
        if not self._is_for_psp():
            return self.installation
        if not self.out.get().strip():
            raise Problem("no_stick_chosen")
        return Stick(self.out.get().strip())

    def _change_place(self):
        if self._is_for_psp() and not self.out.get().strip():
            self.out.set(str(connected() or ""))
        self._show_ready()

    def cancel(self):
        if self.worker:
            self.worker.stop()
            self.cancel_button.state(["disabled"])
            self._say("Strong.TLabel", say("cancelling"))

    def close(self):
        """The work has to clean up first; the window goes when it says that it is over"""
        if self.worker:
            self.closing = True
            self.cancel()
        else:
            self.root.destroy()

    def _ask_for_news(self):
        for kind, *what in self.worker.news():
            if kind == "step":
                self._show_step(*what)
                continue
            self.worker = None
            if self.closing:
                self.root.destroy()
            elif kind == "done":
                self._show_done(*what)
            elif kind == "problem":
                self._show_problem(*what)
            else:
                self._show_ready(say("stopped"))
            return
        self.root.after(ASK_FOR_NEWS, self._ask_for_news)

    # What the lower half says

    def _say(self, style, headline, detail=""):
        self.headline.configure(style=style, text=headline)
        self.detail.configure(text=detail)

    def _rest(self):
        """As before the work: everything can be chosen"""
        for part in self.choices:
            part.state(["!disabled"])
        self.list.lock(False)
        self.cancel_button.pack_forget()
        self.uninstall_button.pack_forget()
        for part in self.stick:
            part.grid() if self._is_for_psp() else part.grid_remove()
        try:
            is_there = self._place().is_there()
        except Problem:
            is_there = False
        self.begin_button.configure(text=say("update" if is_there else "install"))
        self.begin_button.pack(side="right")
        if is_there:
            self.uninstall_button.pack(side="right", padx=(0, 8))
        self.bar.configure(value=0)

    def _show_ready(self, headline=""):
        self._rest()
        try:
            place = self._place()
        except Problem as problem:
            if self.out.get().strip():
                return self._show_problem(problem)
            return self._say("Strong.TLabel", headline, say("choose_stick"))
        if self.roms:
            what = "ready_psp" if self._is_for_psp() else "ready"
        elif not place.is_there():
            what = "ready_first"
        else:
            what = "ready_update" if place.has_good_data() else "ready_again"
        self._say("Strong.TLabel", headline, "\n".join([*([say_content(self.roms)] if self.roms else []), say(what)]))

    def _show_working(self):
        self._rest()
        for part in self.choices:
            part.state(["disabled"])
        self.list.lock(True)
        self.begin_button.pack_forget()
        self.uninstall_button.pack_forget()
        self.cancel_button.state(["!disabled"])
        self.cancel_button.pack(side="right")
        self.cancel_button.focus_set()
        self._say("Strong.TLabel", "")

    def _show_step(self, step, share):
        self.bar.configure(value=share)
        if not self.cancel_button.instate(["disabled"]):
            self._say("Strong.TLabel", say_step(step), f"{share:.0%}")

    def _show_done(self, all_shortcuts):
        self._rest()
        self.bar.configure(value=1)
        if self._is_for_psp():
            return self._say("Good.TLabel", say("done_psp"), say("find_psp"))
        places = self.installation.places
        if sys.platform == "darwin":
            return self._say("Good.TLabel", say("done"), say("find_mac", path=places.program.parent))
        self._say("Good.TLabel", say("done"), say("find") if all_shortcuts else say("find_folder", path=self.installation.game))

    def _show_problem(self, problem):
        self._rest()
        self._say("Bad.TLabel", say("failed"), say_problem(problem))

    def _show_problems(self, problems):
        """Of files that were to be added"""
        self._rest()
        self._say("Bad.TLabel", say("not_added"), "\n".join(f"{name}: {say_problem(problem)}" for name, problem in problems))
