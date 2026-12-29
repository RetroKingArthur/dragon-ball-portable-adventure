"""The four versions of the game: which of them were added, and which languages each brings"""
from tkinter import ttk

from words import say, say_brings, say_edition
from work.roms import all_editions


class RomList(ttk.Frame):
    def __init__(self, page, roms, choose, remove):
        super().__init__(page)
        self._roms = roms
        self.columnconfigure(1, weight=1)
        ttk.Label(self, text=say("roms")).grid(row=0, column=0, columnspan=2, sticky="w", pady=(0, 4))
        self._add = ttk.Button(self, text=say("add_roms"), command=choose)
        self._add.grid(row=0, column=2, sticky="e", pady=(0, 4))
        self._rows = {edition: self._row(row, edition, remove) for row, edition in enumerate(all_editions(), 1)}
        self.show()

    def _row(self, row, edition, remove):
        name = ttk.Label(self)
        name.grid(row=row, column=0, sticky="w", padx=(0, 16))
        about = ttk.Label(self, text=say_brings(edition))
        about.grid(row=row, column=1, sticky="w")
        button = ttk.Button(self, text=say("remove"), style="Small.TButton", command=lambda: remove(edition))
        button.grid(row=row, column=2, sticky="e", pady=1)
        self.rowconfigure(row, minsize=button.winfo_reqheight() + 2)  # it comes and goes, and nothing moves
        return name, about, button

    def show(self):
        for edition, (name, about, button) in self._rows.items():
            is_there = self._roms.path_of(edition) is not None
            name.configure(text=f"{'✓' if is_there else '–'}  {say_edition(edition)}", style="Good.TLabel" if is_there else "Quiet.TLabel")
            about.configure(style="TLabel" if is_there else "Quiet.TLabel")
            if is_there:
                button.grid()
            else:
                button.grid_remove()

    def lock(self, is_locked):
        for button in (self._add, *(row[2] for row in self._rows.values())):
            button.state(["disabled" if is_locked else "!disabled"])
