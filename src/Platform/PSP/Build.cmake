# The game for the PSP: build/psp/PSP/GAME/DragonBall/EBOOT.PBP. The data beside it comes from Tools/Package.
# The pictures of the menu are our own; the setup puts those of the player's ROM in their place
set(menu ${PROJECT_SOURCE_DIR}/src/Platform/PSP/Pictures)

add_executable(dragonball
    src/Platform/PSP/Main.cpp
    src/Platform/PSP/Files/FileSystem.cpp
    src/Platform/PSP/Log/Log.cpp
    src/Platform/PSP/Pictures/MenuPictures.cpp
    src/Platform/PSP/System/Platform.cpp
    src/Platform/PSP/Saving/SavedList.cpp
    src/Platform/PSP/System/Time.cpp
    src/Backends/Audio/PSPMediaEngine/KernelAccess.cpp
    src/Backends/Audio/PSPMediaEngine/Loudspeaker.cpp
    src/Backends/Audio/PSPMediaEngine/MediaEngine.cpp
    src/Backends/Input/PSPCtrl/Pad.cpp
    src/Backends/Network/PSP/AdhocPort.cpp
    src/Backends/Network/PSP/HandheldNetwork.cpp
    src/Backends/Network/PSP/HandheldPort.cpp
    src/Backends/Network/PSP/WifiPort.cpp
    src/Backends/Renderer/PSPGU/ChipCanvas.cpp
    src/Backends/Renderer/PSPGU/GuRenderer.cpp
    src/Backends/Renderer/PSPGU/GuScreen.cpp
    src/Backends/Renderer/PSPGU/MixedPalettes.cpp)
target_include_directories(dragonball SYSTEM PRIVATE ${PSPDEV}/psp/sdk/include)
set_source_files_properties(
    src/Platform/PSP/Files/FileSystem.cpp
    src/Platform/PSP/Log/Log.cpp
    src/Platform/PSP/System/Platform.cpp
    src/Platform/PSP/Saving/SavedList.cpp
    src/Backends/Input/PSPCtrl/Pad.cpp
    src/Backends/Audio/PSPMediaEngine/KernelAccess.cpp
    src/Backends/Audio/PSPMediaEngine/MediaEngine.cpp
    src/Backends/Network/PSP/AdhocPort.cpp
    src/Backends/Network/PSP/HandheldNetwork.cpp
    src/Backends/Network/PSP/HandheldPort.cpp
    src/Backends/Network/PSP/WifiPort.cpp
    PROPERTIES COMPILE_OPTIONS -Wno-pedantic)  # for headers of the PSPSDK and of psp-me-core
target_link_options(dragonball PRIVATE -Wl,--gc-sections)
target_link_libraries(dragonball PRIVATE app platform software_renderer me_core pspdebug pspdisplay pspge pspgu pspctrl pspaudio psppower psprtc psputility pspnet pspnet_inet pspnet_apctl pspnet_adhoc pspnet_adhocctl pspwlan pspkubridge pspsystemctrl_user)

set(PSP_TITLE "Dragon Ball: Advanced Adventure" CACHE STRING "in the menu of the PSP")
# The menu shows a version as two numbers of two digits: 1.2.3 becomes 01.23
if(NOT PROJECT_VERSION MATCHES "^([0-9][0-9]?)\\.([0-9])\\.([0-9])$")
    message(FATAL_ERROR "version.txt has ${PROJECT_VERSION}. For the PSP the second and the third number need one digit each")
endif()
set(version_in_menu ${CMAKE_MATCH_1}.${CMAKE_MATCH_2}${CMAKE_MATCH_3})
if(CMAKE_MATCH_1 LESS 10)
    string(PREPEND version_in_menu 0)
endif()
set(folder ${PROJECT_BINARY_DIR}/PSP/GAME/DragonBall)
file(MAKE_DIRECTORY ${folder})
create_pbp_file(TARGET dragonball TITLE "${PSP_TITLE}" VERSION ${version_in_menu} ICON_PATH ${menu}/icon.png BACKGROUND_PATH ${menu}/background.png OUTPUT_DIR ${folder} BUILD_PRX MEMSIZE 1)
