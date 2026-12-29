add_library(software_renderer STATIC
    BackgroundLines.cpp
    ExactRenderer.cpp
    QuickRenderer.cpp
    SpriteLine.cpp)
target_link_libraries(software_renderer PUBLIC engine)
