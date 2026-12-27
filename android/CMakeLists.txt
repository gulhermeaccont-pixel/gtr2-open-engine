# SPDX-License-Identifier: MPL-2.0
cmake_minimum_required(VERSION 3.22)
project(opengtr2_android C)
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
add_subdirectory("${SDL_DIR}" sdl)
set(G "${CMAKE_CURRENT_LIST_DIR}/../game")
add_library(main SHARED main.c ${G}/mas.c ${G}/image.c ${G}/jpeg.c ${G}/png.c ${G}/common.c)
target_include_directories(main PRIVATE ${G})
target_compile_options(main PRIVATE -ffunction-sections -fdata-sections -fvisibility=hidden)
# Only SDL_main is exported (hidden visibility), so unused engine functions are dropped and their dependencies (modfs,
# the platform layer) are not needed yet; any symbol still missing fails the link.
target_link_options(main PRIVATE -Wl,--gc-sections -Wl,--no-undefined)
target_link_libraries(main PRIVATE SDL3::SDL3 z m)
