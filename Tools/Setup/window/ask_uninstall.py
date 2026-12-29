"""Asks before the game is taken away, and whether the saved games shall go too"""
import tkinter
from tkinter import ttk

from words import say


def ask_uninstall(root):
    """None: it shall stay. Otherwise whether the saved games go with it"""
    box = tkinter.Toplevel(root, background=root.cget("background"))
    box.withdraw()
    box.title(say("uninstall"))
    box.transient(root)
    box.resizable(False, False)
    page = ttk.Frame(box, padding=24)
    page.grid()
    ttk.Label(page, text=say("ask_uninstall"), style="Strong.TLabel").grid(sticky="w")
    ttk.Label(page, text=say("ask_uninstall_more"), style="Quiet.TLabel", wraplength=400, justify="left").grid(sticky="w", pady=(6, 14))
    saved_too = tkinter.BooleanVar(box, False)
    ttk.Checkbutton(page, text=say("saved_too"), variable=saved_too).grid(sticky="w")
    answer = []

    def yes():
        answer.append(saved_too.get())
        box.destroy()

    buttons = ttk.Frame(page)
    buttons.grid(sticky="e", pady=(20, 0))
    stay = ttk.Button(buttons, text=say("cancel"), command=box.destroy)
    stay.pack(side="left", padx=(0, 8))
    ttk.Button(buttons, text=say("uninstall"), style="Main.TButton", command=yes).pack(side="left")
    box.bind("<Escape>", lambda event: box.destroy())
    box.update_idletasks()
    box.geometry(f"+{root.winfo_rootx() + (root.winfo_width() - box.winfo_reqwidth()) // 2}+{root.winfo_rooty() + 80}")
    box.deiconify()
    box.wait_visibility()
    box.grab_set()
    stay.focus_set()
    root.wait_window(box)
    return answer[0] if answer else None
