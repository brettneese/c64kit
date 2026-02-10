cmake_minimum_required(VERSION 3.18)

# Use the llvm-mos toolchain
set(LLVM_MOS_PLATFORM c64)
include(${CMAKE_CURRENT_SOURCE_DIR}/../tools/llvm-mos/lib/cmake/llvm-mos-sdk/llvm-mos-toolchain.cmake)

project(c64kit-sdk C)

# SDK source files
set(SDK_SOURCES
    src/banking.c
    src/bitmap.c
    src/charset.c
    src/game_loop.c
    src/input.c
    src/music_player.c
    src/multiplexer.c
    src/raster.c
    src/reu.c
    src/scroll.c
    src/sfx.c
    src/sid_freq.c
    src/sid_voice.c
    src/sprite.c
    src/stack_guard.c
    src/tilemap.c
    src/text.c
)

# Build as a static library
add_library(c64kit STATIC ${SDK_SOURCES})

# Include directories
target_include_directories(c64kit PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Compiler flags
target_compile_options(c64kit PRIVATE
    -Wall
    -Wextra
    -Wno-unused-parameter
)

# Release: optimize for size
if(CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
    target_compile_options(c64kit PRIVATE -Os)
endif()

# Debug: include debug symbols
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(c64kit PRIVATE -Og -g)
endif()
