cmake_minimum_required(VERSION 3.16)
project(cyberpunk2027-merged
    VERSION 1.0.0
    LANGUAGES CXX
    DESCRIPTION "Cyberpunk 2027 — Merged Edition (SDL2 + CP2020 RPG Systems)")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ── Dependencies (cross-platform SDL2 detection) ─────────────────────────────
# Try CMake find_package first (works with vcpkg on Windows, system SDL2 on Linux/macOS)
# Fall back to pkg-config on Linux/macOS if find_package doesn't work
find_package(SDL2 QUIET)
find_package(SDL2_ttf QUIET)
find_package(SDL2_image QUIET)

if(NOT SDL2_FOUND)
    # Fallback: pkg-config (Linux/macOS)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)
    pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)
    pkg_check_modules(SDL2_IMAGE REQUIRED SDL2_image)
    set(SDL2_LIBS ${SDL2_LIBRARIES})
    set(SDL2_INCS ${SDL2_INCLUDE_DIRS})
    set(SDL2_TTF_LIBS ${SDL2_TTF_LIBRARIES})
    set(SDL2_TTF_INCS ${SDL2_TTF_INCLUDE_DIRS})
    set(SDL2_IMAGE_LIBS ${SDL2_IMAGE_LIBRARIES})
    set(SDL2_IMAGE_INCS ${SDL2_IMAGE_INCLUDE_DIRS})
    set(SDL2_COPTS ${SDL2_CFLAGS_OTHER})
else()
    # find_package succeeded (Windows/vcpkg or system)
    if(TARGET SDL2::SDL2)
        # SDL_MAIN_HANDLED: we provide our own main(), skip SDL2main to avoid linker conflict
        if(WIN32 AND MINGW)
            set(SDL2_LIBS SDL2::SDL2)
        else()
            set(SDL2_LIBS SDL2::SDL2 SDL2::SDL2main)
        endif()
        # SDL2_INCLUDE_DIRS has both include/ and include/SDL2/ — needed for <SDL2/SDL.h>
        set(SDL2_INCS ${SDL2_INCLUDE_DIRS})
    else()
        set(SDL2_LIBS ${SDL2_LIBRARIES})
        set(SDL2_INCS ${SDL2_INCLUDE_DIRS})
    endif()
    if(TARGET SDL2_ttf::SDL2_ttf)
        set(SDL2_TTF_LIBS SDL2_ttf::SDL2_ttf)
        set(SDL2_TTF_INCS ${SDL2_ttf_INCLUDE_DIRS})
    else()
        set(SDL2_TTF_LIBS ${SDL2_TTF_LIBRARIES})
        set(SDL2_TTF_INCS ${SDL2_TTF_INCLUDE_DIRS})
    endif()
    if(TARGET SDL2_image::SDL2_image)
        set(SDL2_IMAGE_LIBS SDL2_image::SDL2_image)
        # SDL2_image target only exposes include/SDL2 — also add the parent include/ for <SDL2/SDL_image.h>
        get_target_property(_sdl2img_incdir SDL2_image::SDL2_image INTERFACE_INCLUDE_DIRECTORIES)
        get_filename_component(_sdl2img_parent "${_sdl2img_incdir}" DIRECTORY)
        set(SDL2_IMAGE_INCS "${_sdl2img_parent};${_sdl2img_incdir}")
        unset(_sdl2img_incdir)
        unset(_sdl2img_parent)
    else()
        set(SDL2_IMAGE_LIBS ${SDL2_image_LIBRARIES})
        set(SDL2_IMAGE_INCS ${SDL2_image_INCLUDE_DIRS})
    endif()
    set(SDL2_COPTS "")
endif()

# ── RPG Library (standalone CP2020 systems) ───────────────────────────────────
add_library(cp2027_rpg STATIC
    src/rpg/stats.cpp
    src/rpg/weapons.cpp
    src/rpg/cyberware.cpp
    src/rpg/combat.cpp
)
target_include_directories(cp2027_rpg PUBLIC include)

# ── Game Library ──────────────────────────────────────────────────────────────
add_library(cp2027_game STATIC
    src/game/isometric.cpp
    src/game/level_loader.cpp
    src/game/meta_save.cpp
    src/game/game_state.cpp
    src/game/tileset.cpp
    src/game/tilemap.cpp
    src/game/iso_renderer.cpp
)
target_include_directories(cp2027_game PUBLIC include ${SDL2_INCS} ${SDL2_IMAGE_INCS})
target_link_libraries(cp2027_game PUBLIC cp2027_rpg ${SDL2_LIBS} ${SDL2_IMAGE_LIBS})

# ── Core (SDL2 renderer + application) ────────────────────────────────────────
add_library(cp2027_core STATIC
    src/core/sdl_renderer.cpp
    src/core/application.cpp
)
target_include_directories(cp2027_core PUBLIC include ${SDL2_INCS} ${SDL2_TTF_INCS})
target_link_libraries(cp2027_core PUBLIC cp2027_game ${SDL2_LIBS} ${SDL2_TTF_LIBS})
if(SDL2_COPTS)
    target_compile_options(cp2027_core PRIVATE ${SDL2_COPTS})
endif()

# On Windows, link filesystem explicitly for older MSVC
if(MSVC)
    target_compile_options(cp2027_rpg PRIVATE /W3)
    target_compile_options(cp2027_game PRIVATE /W3)
    target_compile_options(cp2027_core PRIVATE /W3)
endif()

# ── Executable ────────────────────────────────────────────────────────────────
add_executable(cyberpunk2027 src/main.cpp)
target_link_libraries(cyberpunk2027 PRIVATE cp2027_core)

# On Windows with MinGW, SDL2main must be linked correctly
if(WIN32 AND MINGW)
    # mingw32 must come first; SDL2MAIN is skipped (SDL_MAIN_HANDLED defined in toolchain)
    target_link_libraries(cyberpunk2027 PRIVATE mingw32 ${SDL2_LIBS} ${SDL2_TTF_LIBS})
    # Statically link MinGW runtime — no libstdc++/libgcc DLLs needed in the release zip
    target_link_options(cyberpunk2027 PRIVATE -static-libgcc -static-libstdc++)
    target_link_options(cp2027_core   PRIVATE -static-libgcc -static-libstdc++)
    target_link_options(cp2027_game   PRIVATE -static-libgcc -static-libstdc++)
    target_link_options(cp2027_rpg    PRIVATE -static-libgcc -static-libstdc++)
endif()

# ── Install assets alongside binary ──────────────────────────────────────────
file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})





# ── Tests unitaires ──────────────────────────────────────────────────────────
enable_testing()

add_executable(test_rpg tests/test_rpg.cpp)
target_link_libraries(test_rpg PRIVATE cp2027_rpg)
add_test(NAME test_rpg COMMAND test_rpg)

add_executable(test_game tests/test_game.cpp)
target_include_directories(test_game PRIVATE include ${SDL2_INCS} ${SDL2_IMAGE_INCS})
target_link_libraries(test_game PRIVATE cp2027_game)
add_test(NAME test_game COMMAND test_game)
