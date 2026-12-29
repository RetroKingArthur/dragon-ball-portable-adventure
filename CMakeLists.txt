# Mac: cmake -G Ninja -B build      PSP: psp-cmake -G Ninja -B build/psp
cmake_minimum_required(VERSION 3.28)
# One number for the menu, the downloads and the release
set(version_file ${CMAKE_CURRENT_SOURCE_DIR}/Tools/Release/version.txt)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${version_file})
file(STRINGS ${version_file} version LIMIT_COUNT 1)
project(advanced_adventure VERSION ${version} LANGUAGES CXX C ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)

option(WARNINGS_STOP "a warning stops the build; off for compilers that nobody here uses" ON)
add_library(warnings INTERFACE)
target_compile_options(warnings INTERFACE -Wall -Wextra -Wpedantic -Wconversion -Wshadow $<$<COMPILE_LANGUAGE:CXX>:-Wold-style-cast> $<$<BOOL:${WARNINGS_STOP}>:-Werror>)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")  # PSP, and Windows with MinGW
    # GCC also warns about members that are left out on purpose in {.name = value}, and about more shadows than Clang. Nobody has checked yet that no memory is read as two types: -fno-strict-aliasing
    target_compile_options(warnings INTERFACE -Wno-missing-field-initializers -Wno-shadow -Wno-psabi)
    add_compile_options(-fno-strict-aliasing)
endif()
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")  # Linux; Apple's own does not know the warning about members that are left out on purpose
    target_compile_options(warnings INTERFACE -Wno-missing-designated-field-initializers)
endif()
if(PSP)
    add_compile_options(-G0 -ffunction-sections -fdata-sections)
endif()
target_include_directories(warnings INTERFACE ${PROJECT_SOURCE_DIR}/src)

add_subdirectory(ThirdParty)
add_subdirectory(src/Engine)
add_subdirectory(src/Platform)
add_subdirectory(src/Backends/Renderer/Software)
add_subdirectory(src/Game)
add_subdirectory(src/App)

add_custom_target(layers ALL COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/Tools/check_layers.py VERBATIM)

# Each machine chooses its platform and its backends
if(PSP)
    include(src/Platform/PSP/Build.cmake)
    return()
endif()
include(src/Platform/Desktop/Build.cmake)

add_subdirectory(Tools/Package)
