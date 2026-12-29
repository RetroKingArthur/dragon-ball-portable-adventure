# The game for the Mac and for other computers, with SDL 3
find_package(Threads REQUIRED)

add_executable(dragonball
    src/Platform/Desktop/Main.cpp
    src/Platform/Desktop/Files/FileSystem.cpp
    src/Platform/Desktop/Log/ComputerMessages.cpp
    src/Platform/Desktop/Saving/ComputerSaves.cpp
    src/Platform/Desktop/System/Platform.cpp
    src/Platform/Desktop/System/Time.cpp
    src/Backends/Audio/SDL/Speaker.cpp
    src/Backends/Input/SDL/Controller.cpp
    src/Backends/Input/SDL/Controls.cpp
    src/Backends/Input/SDL/Gamepad.cpp
    src/Backends/Input/SDL/PadNames.cpp
    src/Backends/Input/SDL/Keyboard.cpp
    src/Backends/Network/Sockets/ComputerNetwork.cpp
    src/Backends/Network/Sockets/SystemSockets.cpp
    src/Backends/Network/Sockets/UpnpRouter.cpp
    src/Backends/Renderer/SDL/PixelGrid.cpp
    src/Backends/Renderer/SDL/Window.cpp)
target_link_libraries(dragonball PRIVATE app platform software_renderer SDL3::SDL3 Threads::Threads)
set_source_files_properties(src/Backends/Audio/SDL/Speaker.cpp PROPERTIES COMPILE_OPTIONS -Wno-old-style-cast)  # inside a macro of SDL
if(WIN32)
    target_link_libraries(dragonball PRIVATE ws2_32 iphlpapi)  # sockets
    set_target_properties(dragonball PROPERTIES WIN32_EXECUTABLE ON)  # without a window for text
    # Nothing has to lie beside the program. What is needed to look for mistakes stays out: it is ten times as large as the program
    target_link_options(dragonball PRIVATE -static -s)
    set(PROGRAM_ICON "" CACHE FILEPATH "an .ico file for the program")
    if(PROGRAM_ICON)
        enable_language(RC)
        file(WRITE ${PROJECT_BINARY_DIR}/icon.rc "1 ICON \"${PROGRAM_ICON}\"\n")
        target_sources(dragonball PRIVATE ${PROJECT_BINARY_DIR}/icon.rc)
    endif()
endif()
