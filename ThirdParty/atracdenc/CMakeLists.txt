# A program of its own beside `package`: it turns a WAV file into the format that the menu of the PSP plays. Nothing of it becomes a part of the game.
# Its own CMakeLists.txt wants libsndfile only to read WAV files; WavInput.cpp does that instead, so SOURCE_SUBDIR names a folder without one.
FetchContent_Declare(gha
    URL https://github.com/dcherednik/libgha/archive/00a95243254cfb1e43b05888ebc68e9aa401507a.tar.gz
    URL_HASH SHA256=ace7ff1553fed57f47c3baf45175c9f10f456ffb707a47f0ef1a16962063a7e1
    SOURCE_SUBDIR none)
FetchContent_Declare(atracdenc
    URL https://github.com/dcherednik/atracdenc/archive/cb170709f836cb43dc0312455188c791159d81dc.tar.gz
    URL_HASH SHA256=64c8febd3cde0c4225611bd3ed399b5aa7a1c2eced2a13f61403c17e88d7c207
    SOURCE_SUBDIR none)
FetchContent_MakeAvailable(gha atracdenc)
set(from ${atracdenc_SOURCE_DIR}/src)

add_executable(atracdenc WavInput.cpp ${gha_SOURCE_DIR}/src/gha.c ${gha_SOURCE_DIR}/src/sle.c)
foreach(file
        main.cpp help.cpp wav.cpp aea.cpp env.cpp oma.cpp rm.cpp at3.cpp raw.cpp
        transient_detector.cpp transient_spectral_upsampler.cpp atrac1denc.cpp atrac3denc.cpp
        atrac/atrac_scale.cpp atrac/atrac_enc_cache.cpp atrac/atrac_psy_common.cpp
        atrac/at1/atrac1.cpp atrac/at1/atrac1_bitalloc.cpp atrac/at1/atrac1_dequantiser.cpp
        atrac/at3/atrac3.cpp atrac/at3/atrac3_bitstream.cpp
        atrac/atrac3plus_pqf/atrac3plus_pqf.c atrac/at3p/ff/atrac3plusdsp.c atrac/at3p/at3p.cpp
        atrac/at3p/at3p_bitstream.cpp atrac/at3p/at3p_gha.cpp atrac/at3p/at3p_mdct.cpp atrac/at3p/at3p_tables.cpp
        lib/mdct/mdct.cpp lib/bs_encode/encode.cpp lib/bitstream/bitstream.cpp lib/liboma/src/liboma.c
        lib/fft/kissfft_impl/kiss_fft.c lib/fft/kissfft_impl/tools/kiss_fftr.c qmf/qmf.cpp)
    target_sources(atracdenc PRIVATE ${from}/${file})
endforeach()
# The code asks for libgha in a folder where only a git submodule would put it
file(COPY ${gha_SOURCE_DIR}/include DESTINATION ${from}/lib/libgha)
target_include_directories(atracdenc PRIVATE ${gha_SOURCE_DIR} ${from} ${from}/lib ${from}/lib/liboma/include ${from}/lib/fft/kissfft_impl)
target_compile_definitions(atracdenc PRIVATE kiss_fft_scalar=float $<$<BOOL:${WIN32}>:PLATFORM_WINDOWS LIBGHA_PLATFORM_WINDOWS> $<$<BOOL:${UNIX}>:LIBGHA_HAVE_ALLOCA_H>)
set_target_properties(atracdenc PROPERTIES CXX_STANDARD 17 C_STANDARD 11 C_EXTENSIONS ON RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/Tools/Package)
target_compile_options(atracdenc PRIVATE -w $<$<COMPILE_LANGUAGE:C>:-ffp-contract=off>)
if(WIN32)
    target_include_directories(atracdenc PRIVATE ${from}/platform/win/getopt)
    target_link_libraries(atracdenc PRIVATE shell32)
    target_link_options(atracdenc PRIVATE -static -s)
elseif(NOT APPLE)
    target_link_libraries(atracdenc PRIVATE m)
endif()
