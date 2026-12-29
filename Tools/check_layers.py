#!/usr/bin/env python3
"""Says which includes go the wrong way: the engine knows only itself, the game the engine without what a machine has to
provide, and only Platform/<machine>/Main.cpp and the machine itself know a machine.

    python3 Tools/check_layers.py        ninja runs it with every build

Also finds names with the wrong upper or lower case, which a Mac does not notice, and screens of the game that have no turn in TurnOrder.cpp:
the game would end when such a one opens."""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCES = "src/"  # includes are written from here, those of the tools from ROOT
BACKENDS = "Backends/"
SHARED = ["Engine/Core/", "Engine/Assets/", "Engine/Input/", "Engine/Audio/", "Engine/Renderer/"]
MACHINES = {
    "PSP": ["Platform/PSP/", BACKENDS + "Renderer/PSPGU/", BACKENDS + "Input/PSPCtrl/", BACKENDS + "Audio/PSPMediaEngine/", BACKENDS + "Network/PSP/"],
    "Desktop": ["Platform/Desktop/", BACKENDS + "Renderer/SDL/", BACKENDS + "Input/SDL/", BACKENDS + "Audio/SDL/", BACKENDS + "Network/Sockets/"],
}
SOFTWARE = BACKENDS + "Renderer/Software/"
FOR_ALL = "Platform/Shared/"

# Who may include what. The first entry that fits counts
RULES = [(f"Platform/{machine}/Main.cpp", ["App/Program.hpp", "Engine/", FOR_ALL, SOFTWARE, *folders]) for machine, folders in MACHINES.items()]
RULES += [(folder, ["Engine/", FOR_ALL, *folders]) for folders in MACHINES.values() for folder in folders]
RULES += [
    (SOFTWARE, ["Engine/", SOFTWARE]),
    (FOR_ALL, ["Engine/", FOR_ALL]),
    ("Engine/", ["Engine/"]),
    ("Game/", ["Game/", *SHARED]),
    ("App/", ["App/", "Game/", "Engine/"]),
    ("Tools/", [""]),
]
SYSTEM = re.compile(r"^(SDL|psp|sys/|unistd|signal|dlfcn|windows|winsock|ws2|io\.h|share\.h|pthread|fcntl|net/|netinet/|arpa/|ifaddrs)")
KNOWS_SYSTEM = re.compile(r"^(Backends/|Platform/(PSP|Desktop)/|Tools/)")


def fits(name, place):
    return name.startswith(place)


TURNS = "Game/Screens/TurnOrder.cpp"
HAVE_A_TURN = {"Thing", "PlayerHelper", "LevelShake"}  # all of their kinds


def screens_without_turn(files):
    parents, places = {}, {}
    for name, path in files.items():
        if not name.startswith("Game/") or not name.endswith((".cpp", ".hpp")):
            continue
        for kind, bases in re.findall(r"^\s*(?:class|struct)\s+(\w+)\s*(?:final)?\s*:\s*([^{;:]+(?:::[^{;:]+)*)\{", path.read_text(), re.M):
            parents[kind] = {base.split()[-1].split("<")[0].split("::")[-1] for base in bases.split(",") if base.split()}
            places[kind] = name

    def all_above(kind):
        above = set(parents.get(kind, ()))
        return above.union(*(all_above(base) for base in above))

    have = set(re.findall(r"typeid\((\w+)\)", files[TURNS].read_text()))
    are_bases = set().union(*parents.values())
    return [f"{places[kind]}: the screen {kind} has no turn in {TURNS}"
            for kind in parents if "Screen" in (above := all_above(kind)) and not above & HAVE_A_TURN and kind not in HAVE_A_TURN | have | are_bases]


def main():
    found = [path for folder in ("src", "Tools", "ThirdParty") for path in (ROOT / folder).rglob("*") if path.is_file()]
    files = {path.relative_to(ROOT).as_posix().removeprefix(SOURCES): path for path in found}
    ours = [name for name in files if name.endswith((".cpp", ".hpp")) and not name.startswith("ThirdParty/")]
    wrong = screens_without_turn(files)
    for name in ours:
        may = next((may for place, may in RULES if fits(name, place)), None)
        if may is None:
            wrong.append(f"{name}: Tools/check_layers.py does not know this folder")
            continue
        for mark, header in re.findall(r'^\s*#\s*include\s*([<"])([^>"]+)', files[name].read_text(), re.M):
            if mark == "<":
                if SYSTEM.match(header) and not KNOWS_SYSTEM.match(name):
                    wrong.append(f"{name} includes <{header}>, which belongs to one machine")
            elif header not in files:
                wrong.append(f"{name} includes {header}, which is written differently or not there")
            elif not any(fits(header, place) for place in may):
                wrong.append(f"{name} must not know {header}")
    print("\n".join(wrong) if wrong else f"{len(ours)} files know only what they may know")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
