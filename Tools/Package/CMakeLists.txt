# Makes the one file with the data of the game. It runs on a computer, for the games of all machines
add_library(open_data STATIC
    Folder/Blocks.cpp
    Folder/CutTiles.cpp
    Folder/FolderAssets.cpp
    Folder/Pictures.cpp
    Folder/Sounds.cpp
    Folder/Sprites.cpp
    Formats/Midi.cpp
    Formats/PngReader.cpp
    Formats/Wav.cpp)
target_include_directories(open_data PUBLIC ../..)
target_link_libraries(open_data PUBLIC engine PRIVATE SDL3::SDL3)

add_executable(package
    MenuMusic.cpp
    Package.cpp
    PackageMaker.cpp
    Squeeze.cpp)
target_link_libraries(package PRIVATE open_data)
if(WIN32)
    target_link_options(package PRIVATE -static -s)
endif()
