# The program around the game, the same on every machine
add_library(app STATIC
    Program.cpp
    Network/LinkedPlay.cpp
    Settings/KeptButtons.cpp
    Settings/Options.cpp
    Settings/PlayerControls.cpp
    Settings/Settings.cpp
    Settings/Speech.cpp)
target_link_libraries(app PUBLIC game)
set_source_files_properties(Program.cpp PROPERTIES COMPILE_DEFINITIONS PROGRAM_VERSION="${PROJECT_VERSION}")
