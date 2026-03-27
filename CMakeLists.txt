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

if(NOT SDL2_FOUND)
    # Fallback: pkg-config (Linux/macOS)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)
    pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)
    set(SDL2_LIBS ${SDL2_LIBRARIES})
    set(SDL2_INCS ${SDL2_INCLUDE_DIRS})
    set(SDL2_TTF_LIBS ${SDL2_TTF_LIBRARIES})
    set(SDL2_TTF_INCS ${SDL2_TTF_INCLUDE_DIRS})
    set(SDL2_COPTS ${SDL2_CFLAGS_OTHER})
else()
    # find_package succeeded (Windows/vcpkg or system)
    if(TARGET SDL2::SDL2)
        set(SDL2_LIBS SDL2::SDL2 SDL2::SDL2main)
    else()
        set(SDL2_LIBS ${SDL2_LIBRARIES})
        set(SDL2_INCS ${SDL2_INCLUDE_DIRS})
    endif()
    if(TARGET SDL2_ttf::SDL2_ttf)
        set(SDL2_TTF_LIBS SDL2_ttf::SDL2_ttf)
    else()
        set(SDL2_TTF_LIBS ${SDL2_TTF_LIBRARIES})
        set(SDL2_TTF_INCS ${SDL2_TTF_INCLUDE_DIRS})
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
    src/game/game_state.cpp
)
target_include_directories(cp2027_game PUBLIC include)
target_link_libraries(cp2027_game PUBLIC cp2027_rpg)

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
    target_link_libraries(cyberpunk2027 PRIVATE mingw32 ${SDL2MAIN_LIBRARY} ${SDL2_LIBS} ${SDL2_TTF_LIBS})
endif()

# ── Install assets alongside binary ──────────────────────────────────────────
file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})
