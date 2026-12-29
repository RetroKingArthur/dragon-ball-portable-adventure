# Advanced Adventure <a href="https://buymeacoffee.com/retrokingarthur"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy Me a Coffee" height="32"></a>

A fan-made version of the Game Boy Advance game *Dragon Ball: Advanced Adventure* that runs directly on **Mac, Windows, Linux and PSP**. It is no emulator: the whole game is written anew in C++20.

**It holds nothing of the original.** No pictures, music, texts or levels are in this repository or in the downloads. You need your own ROM of the original, and a tool makes the game's data from it on your own computer. Any of its four versions (USA, Europe, Japan, Korea) is enough.

**Download, installing, controls, two players: https://retrokingarthur.github.io/dragon-ball-portable-adventure/**

Here is the code, and what is needed to build it.

This is an unofficial project by a fan. It is not made, supported or approved by the owners of Dragon Ball or the makers of the original game. All names belong to their owners.

## Build

Needed: Python 3, CMake 3.28, Ninja, Git and a compiler (Xcode's tools, GCC 13, Clang 19 or newer; MinGW for Windows). On a Mac: `brew install cmake ninja`. The first `cmake --preset` loads atracdenc, and SDL 3 if your system does not have it ([ThirdParty](ThirdParty/README.md)).

```sh
cmake --preset mac && cmake --build --preset mac                       # or linux, windows, psp
python3 Tools/Setup/start.py --rom YOUR.gba --out data        # makes data/dragonball.data; --rom once for each version you have; without options in a window
build/mac/dragonball
```

The PSP version needs the open [PSPSDK](https://github.com/pspdev/pspdev) in `~/pspdev`; the result is `build/psp/PSP/GAME/DragonBall`, and with `--out` the setup puts the data there. `python3 Tools/Setup/build.py` builds the setup for your system; before it, `python3 Tools/Release/build.py --for psp` makes the PSP's part of it.
VS Code finds the presets by itself; it asks for the extensions CMake Tools, clangd and LLDB DAP.

`data/` is ignored by git. Never commit a ROM or anything that was made from one.

## Changes

`main` only takes pull requests with a green build. GitHub builds all systems for each of them (`.github/workflows/build.yml`); `release.yml` makes the draft of a release with the number in `Tools/Release/version.txt`. The website in `Website/` goes online when it changes on `main`.

## What is where

| | |
|---|---|
| `src/App/` | starts the program and keeps it going: the loop, settings, the network for the game |
| `src/Game/` | the game itself; knows no machine |
| `src/Engine/` | pictures, sound, buttons, network, saving, reading the data; knows nothing of the game |
| `src/Platform/` | the operating system: `Desktop` (Mac, Windows, Linux), `PSP`, and `Shared` for all |
| `src/Backends/` | libraries and chips: SDL 3, sockets, the PSP's graphics chip and second processor, our own renderers |
| `Tools/` | `Assets/` and `Package/` make the data from the ROM, `Setup/` is both in a program for players, `Release/` builds the downloads |
| `Website/` | the page for the downloads |
| `ThirdParty/` | code of others |

`Tools/check_layers.py` runs with each build and says when a part includes what it may not know.

## Licence

The code is under the [MIT licence](LICENSE). It gives no rights to the original game or its names.
Used from others ([ThirdParty](ThirdParty/README.md)): [SDL 3](https://libsdl.org) (zlib licence), [psp-me-core](https://github.com/mcidclan/psp-media-engine-custom-core) (MIT licence), and in the setup [atracdenc](https://github.com/dcherednik/atracdenc), a program of its own (LGPL 2.1).
