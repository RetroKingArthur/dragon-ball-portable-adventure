add_library(me_core STATIC me-lib.c me-core-custom.c me-core-mapping.c context.S)
target_compile_options(me_core PRIVATE -Os -fno-pic -w)
target_include_directories(me_core SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
