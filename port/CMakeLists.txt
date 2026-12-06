cmake_minimum_required(VERSION 3.16)
project(bruce_lee_native C)

set(CMAKE_C_STANDARD 11)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL3 REQUIRED sdl3)
pkg_check_modules(OPENGL REQUIRED gl)

file(GLOB GEN_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/gen/*.c")

add_executable(bruce_lee_native
    gba_runtime.c
    gba_ppu.c
    boss_player.c
    platform_sdl3_gl.c
    ${GEN_SOURCES}
)

target_include_directories(bruce_lee_native PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${SDL3_INCLUDE_DIRS}
    ${OPENGL_INCLUDE_DIRS}
)

target_compile_options(bruce_lee_native PRIVATE
    -O2
    -Wno-int-to-pointer-cast
    -Wno-pointer-to-int-cast
    -Wno-unused-variable
    -Wno-unused-but-set-variable
    -Wno-unused-label
    -Wno-uninitialized
    -Wno-maybe-uninitialized
    -Wno-builtin-declaration-mismatch
)

target_link_libraries(bruce_lee_native PRIVATE
    ${SDL3_LIBRARIES}
    ${OPENGL_LIBRARIES}
    m
)
