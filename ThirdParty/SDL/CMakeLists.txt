# The one that the system has, if it is new enough; otherwise it is loaded and becomes a part of the program.
# -DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=NEVER: always the loaded one, as in the downloads
set(SDL_SHARED OFF CACHE BOOL "")
set(SDL_STATIC ON CACHE BOOL "")
set(SDL_TEST_LIBRARY OFF CACHE BOOL "")
FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.16/SDL3-3.4.16.tar.gz
    URL_HASH SHA256=7322236cd12090c3eb40b9728be4d49c76f66ad17d04369584d4ecad5cf77c68
    SYSTEM
    EXCLUDE_FROM_ALL
    FIND_PACKAGE_ARGS 3.4 CONFIG GLOBAL)
FetchContent_MakeAvailable(SDL3)
