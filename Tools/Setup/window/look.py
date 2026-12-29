"""Colours and forms of the window, the same on all three systems, light or dark as the system is"""
import subprocess
import sys
from tkinter import font, ttk

LIGHT = {"back": "#f6f6f4", "field": "#ffffff", "text": "#1f2328", "quiet": "#5c636b", "line": "#c9ccd0", "button": "#e9eaeb", "over": "#dddfe1",
         "accent": "#1f6f63", "accent_over": "#185a50", "on_accent": "#ffffff", "good": "#1f6f63", "bad": "#a8321f"}
DARK = {"back": "#1e2124", "field": "#282c30", "text": "#e8eaec", "quiet": "#a3aab1", "line": "#474d53", "button": "#343a3f", "over": "#40474d",
        "accent": "#6cc5b3", "accent_over": "#86d3c4", "on_accent": "#10201d", "good": "#6cc5b3", "bad": "#f0907c"}


def _answer(*command):
    try:
        return subprocess.run(command, capture_output=True, text=True, timeout=2).stdout
    except (OSError, subprocess.TimeoutExpired):
        return ""


def system_is_dark():
    if sys.platform == "darwin":
        return "Dark" in _answer("/usr/bin/defaults", "read", "-g", "AppleInterfaceStyle")
    if sys.platform == "win32":
        import winreg
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Microsoft\Windows\CurrentVersion\Themes\Personalize") as key:
                return winreg.QueryValueEx(key, "AppsUseLightTheme")[0] == 0
        except OSError:
            return False
    return "dark" in _answer("gsettings", "get", "org.gnome.desktop.interface", "color-scheme")


def sharp_on_windows():
    """Otherwise Windows makes the window larger as a picture. Before the window opens"""
    if sys.platform == "win32":
        import ctypes
        try:
            ctypes.windll.shcore.SetProcessDpiAwareness(1)
        except (AttributeError, OSError):
            pass


def dress(root, dark):
    """The styles that window.py uses"""
    c = DARK if dark else LIGHT
    root.configure(background=c["back"])
    normal = font.nametofont("TkDefaultFont")
    size = normal.actual("size")
    fonts = {name: normal.copy() for name in ("title", "strong")}
    fonts["title"].configure(size=round(size * 1.7), weight="bold")
    fonts["strong"].configure(weight="bold")
    root.fonts = fonts  # they are gone when nobody holds them

    style = ttk.Style(root)
    style.theme_use("clam")  # the only one that takes all of these colours on every system
    style.configure(".", background=c["back"], foreground=c["text"], font=normal, bordercolor=c["line"], focuscolor=c["accent"])
    style.configure("Title.TLabel", font=fonts["title"])
    style.configure("Strong.TLabel", font=fonts["strong"])
    style.configure("Quiet.TLabel", foreground=c["quiet"])
    style.configure("Good.TLabel", foreground=c["good"], font=fonts["strong"])
    style.configure("Bad.TLabel", foreground=c["bad"], font=fonts["strong"])

    flat = {"lightcolor": c["field"], "darkcolor": c["field"]}
    style.configure("TEntry", fieldbackground=c["field"], insertcolor=c["text"], selectbackground=c["accent"], selectforeground=c["on_accent"], padding=6, **flat)
    style.map("TEntry", bordercolor=[("focus", c["accent"])], lightcolor=[("focus", c["accent"])], fieldbackground=[("disabled", c["back"])],
              foreground=[("disabled", c["quiet"])])

    for name, face, over, text in (("TButton", c["button"], c["over"], c["text"]), ("Main.TButton", c["accent"], c["accent_over"], c["on_accent"])):
        style.configure(name, background=face, foreground=text, lightcolor=face, darkcolor=face, padding=(14, 6), focuscolor=text)
        style.map(name, background=[("disabled", c["back"]), ("active", over)], lightcolor=[("disabled", c["back"]), ("active", over)],
                  darkcolor=[("disabled", c["back"]), ("active", over)], foreground=[("disabled", c["quiet"])])
    style.configure("Main.TButton", font=fonts["strong"])
    style.configure("Small.TButton", padding=(8, 1))
    for name in ("TRadiobutton", "TCheckbutton"):
        style.configure(name, indicatorbackground=c["field"], indicatorforeground=c["accent"], padding=2)
        style.map(name, background=[("active", c["back"])], foreground=[("disabled", c["quiet"])], indicatorbackground=[("disabled", c["back"])])
    style.configure("Horizontal.TProgressbar", background=c["accent"], troughcolor=c["button"], lightcolor=c["accent"], darkcolor=c["accent"], thickness=10)
