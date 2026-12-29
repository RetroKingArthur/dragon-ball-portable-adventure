# Code of others

| What | Version | Where | Licence | For |
|---|---|---|---|---|
| [SDL](https://github.com/libsdl-org/SDL) | 3.4.16; or the one of the system from 3.4 on | CMake loads it at its first run, checks it and puts it into the folder of the build | zlib | window, sound and controllers on computers; reading PNG files in `Tools/Package` |
| [atracdenc](https://github.com/dcherednik/atracdenc) by Daniil Cherednik | commit cb17070, with [libgha](https://github.com/dcherednik/libgha) 00a9524 | CMake loads and checks both, as SDL | LGPL 2.1; libgha and KissFFT in them: BSD | a program of its own beside the setup: writes the music for the menu of the PSP. The game has nothing of it |
| [psp-me-core](https://github.com/mcidclan/psp-media-engine-custom-core) by mcidclan (m-c/d) | commit 0668e97 (2026-11-20), only the files that are needed | here, in `psp-me-core/` | MIT (`psp-me-core/LICENSE.md`) | starts the Media Engine, the second processor of the PSP |

atracdenc is unchanged, but for one part that it lets one choose: `atracdenc/WavInput.cpp`, our own, reads the WAV file in place of the library `libsndfile`.

Two things are changed in psp-me-core:

- `me-core.h`: the caches of the Media Engine are cleared before anything runs in them. After sleep they hold anything.
- The helper module for the kernel (`kcall.prx`) is missing. Its three functions are in `src/Backends/Audio/PSPMediaEngine/KernelAccess.cpp`, our own, and use the bridge of the custom firmware.

To build without internet, put the source of SDL somewhere and name it: `ThirdParty/CMakeLists.txt` says how.
