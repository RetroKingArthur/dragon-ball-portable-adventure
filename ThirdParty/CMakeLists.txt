# SDL and atracdenc are not in this repository: CMake loads them at its first run, always the same version, into the folder of the build.
# Without internet: -DFETCHCONTENT_SOURCE_DIR_SDL3=FOLDER, and the same with ATRACDENC and GHA
if(PSP)
    add_subdirectory(psp-me-core)
else()
    include(FetchContent)
    add_subdirectory(SDL)
    add_subdirectory(atracdenc)
endif()
