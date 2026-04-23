# Toolchain cross-compilation MinGW-w64 → Windows x86-64
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(CMAKE_C_COMPILER   x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER  x86_64-w64-mingw32-windres)

set(CMAKE_FIND_ROOT_PATH /usr/x86_64-w64-mingw32)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

# SDL2 paths (downloaded mingw dev packages)
set(SDL2_WIN_ROOT     /tmp/sdl2-win/SDL2-2.30.11/x86_64-w64-mingw32)
set(SDL2_TTF_WIN_ROOT /tmp/sdl2-win/SDL2_ttf-2.22.0/x86_64-w64-mingw32)
set(SDL2_IMG_WIN_ROOT /tmp/sdl2-win/SDL2_image-2.8.4/x86_64-w64-mingw32)

set(SDL2_INCLUDE_DIRS   ${SDL2_WIN_ROOT}/include/SDL2)
set(SDL2_LIBRARIES      ${SDL2_WIN_ROOT}/lib/libSDL2.dll.a)
set(SDL2MAIN_LIBRARY    ${SDL2_WIN_ROOT}/lib/libSDL2main.a)
set(SDL2_FOUND TRUE)

set(SDL2_TTF_INCLUDE_DIRS  ${SDL2_TTF_WIN_ROOT}/include/SDL2)
set(SDL2_TTF_LIBRARIES     ${SDL2_TTF_WIN_ROOT}/lib/libSDL2_ttf.dll.a)
set(SDL2_TTF_FOUND TRUE)

set(SDL2_IMAGE_INCLUDE_DIRS ${SDL2_IMG_WIN_ROOT}/include/SDL2)
set(SDL2_IMAGE_LIBRARIES    ${SDL2_IMG_WIN_ROOT}/lib/libSDL2_image.dll.a)
set(SDL2_IMAGE_FOUND TRUE)

# Prevent CMake from trying find_package SDL2 (we set it manually above)
set(SDL2_DIR     ${SDL2_WIN_ROOT}/lib/cmake/SDL2)
set(SDL2_ttf_DIR ${SDL2_TTF_WIN_ROOT}/lib/cmake/SDL2_ttf)

# SDL_main: define SDL_MAIN_HANDLED so WinMain is not required
add_definitions(-DSDL_MAIN_HANDLED)
