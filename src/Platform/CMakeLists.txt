# What needs only the C++ library, for every machine that wants it. Platform/*/Build.cmake adds the machine.
add_library(platform STATIC
    Shared/Log/Console.cpp
    Shared/Files/FileSystem.cpp
    Shared/Saving/SaveFolder.cpp)
target_link_libraries(platform PUBLIC engine)
