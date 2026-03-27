# Build — Cyberpunk 2027

## Linux (Arch/Ubuntu/Fedora)

```bash
# Installer les dependances
# Arch:   sudo pacman -S sdl2 sdl2_ttf cmake
# Ubuntu: sudo apt install libsdl2-dev libsdl2-ttf-dev cmake g++
# Fedora: sudo dnf install SDL2-devel SDL2_ttf-devel cmake gcc-c++

# Compiler
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)

# Lancer
cd build && ./cyberpunk2027
```

## Windows (Visual Studio 2022 + vcpkg)

```powershell
# 1. Installer vcpkg (une seule fois)
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
# Ajouter C:\vcpkg au PATH et definir VCPKG_ROOT=C:\vcpkg

# 2. Installer SDL2 via vcpkg
vcpkg install sdl2 sdl2-ttf --triplet=x64-windows

# 3. Compiler le projet
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release

# 4. Lancer
cd build\Release
cyberpunk2027.exe
```

## Windows (alternative CMake GUI)

1. Ouvrir CMake GUI
2. Source = dossier du projet, Build = `build/`
3. Ajouter variable `CMAKE_TOOLCHAIN_FILE` = `C:/vcpkg/scripts/buildsystems/vcpkg.cmake`
4. Configure > Generate > Open Project (Visual Studio)
5. Build > Run

## Controles

| Touche | Action |
|--------|--------|
| Fleches / ZQSD | Se deplacer |
| Espace | Attaquer |
| Tab | Changer d'arme |
| Entree | Valider / Demarrer |
| R | Recommencer |
| Echap | Quitter |
