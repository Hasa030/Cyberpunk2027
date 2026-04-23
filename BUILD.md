# Build — Cyberpunk 2027

## Sur cette VM (ubuntu-compil, user `teams`)

Toutes les commandes nécessitent `sudo` (repo appartient à `home`).

### Linux

```bash
sudo cmake -S /home/home/cyberpunk-2027 \
           -B /home/home/cyberpunk-2027/build \
           -DCMAKE_BUILD_TYPE=Release
sudo make -C /home/home/cyberpunk-2027/build -j$(nproc)
```

Binaire : `/home/home/cyberpunk-2027/build/cyberpunk2027`
Assets copiés automatiquement dans le dossier build par CMake.

### Windows (cross-compile mingw-w64)

Les SDK SDL2 mingw sont dans `/tmp/sdl2-win/` — à retélécharger si le serveur a redémarré :

```bash
# SDL2 2.30.11
wget -q https://github.com/libsdl-org/SDL/releases/download/release-2.30.11/SDL2-devel-2.30.11-mingw.tar.gz \
     -O /tmp/SDL2-devel-2.30.11-mingw.tar.gz
# SDL2_ttf 2.22.0
wget -q https://github.com/libsdl-org/SDL_ttf/releases/download/release-2.22.0/SDL2_ttf-devel-2.22.0-mingw.tar.gz \
     -O /tmp/SDL2_ttf-devel-2.22.0-mingw.tar.gz
# SDL2_image 2.8.4
wget -q https://github.com/libsdl-org/SDL_image/releases/download/release-2.8.4/SDL2_image-devel-2.8.4-mingw.tar.gz \
     -O /tmp/SDL2_image-devel-2.8.4-mingw.tar.gz

mkdir -p /tmp/sdl2-win
tar xf /tmp/SDL2-devel-2.30.11-mingw.tar.gz   -C /tmp/sdl2-win
tar xf /tmp/SDL2_ttf-devel-2.22.0-mingw.tar.gz -C /tmp/sdl2-win
tar xf /tmp/SDL2_image-devel-2.8.4-mingw.tar.gz -C /tmp/sdl2-win
```

Compilation :

```bash
sudo cmake -S /home/home/cyberpunk-2027 \
           -B /home/home/cyberpunk-2027/build-win64 \
           -DCMAKE_TOOLCHAIN_FILE=/home/home/cyberpunk-2027/cmake/toolchain-mingw64.cmake \
           -DCMAKE_BUILD_TYPE=Release \
           "-DCMAKE_PREFIX_PATH=/tmp/sdl2-win/SDL2-2.30.11/x86_64-w64-mingw32;\
/tmp/sdl2-win/SDL2_ttf-2.22.0/x86_64-w64-mingw32;\
/tmp/sdl2-win/SDL2_image-2.8.4/x86_64-w64-mingw32"
sudo make -C /home/home/cyberpunk-2027/build-win64 -j$(nproc)
```

Le runtime MinGW est lié statiquement (`-static-libgcc -static-libstdc++`) → le zip ne nécessite pas de DLLs MinGW.

### Tests

```bash
cd /home/home/cyberpunk-2027/build && sudo ctest --output-on-failure
```

---

## Release (procédure complète)

```bash
VER="0.14"
RDIR="/mnt/projets/release"

# Vérifier que Samba est monté
ls /mnt/projets/ || sudo mount -t cifs //10.70.0.11/projets /mnt/projets \
  -o username=projets-smb,password=A5c8jfIPuPR2gLPAKLDy,vers=2.1,sec=ntlmssp,uid=1001,gid=1001

# Zip Linux
cd /home/home/cyberpunk-2027/build
sudo zip -r "$RDIR/cyberpunk2027-beta-${VER}-linux.zip" cyberpunk2027 assets/

# Zip Windows (avec DLLs SDL2)
cd /home/home/cyberpunk-2027/build-win64
sudo zip -r "$RDIR/cyberpunk2027-beta-${VER}-win64.zip" cyberpunk2027.exe assets/ \
  /tmp/sdl2-win/SDL2-2.30.11/x86_64-w64-mingw32/bin/SDL2.dll \
  /tmp/sdl2-win/SDL2_ttf-2.22.0/x86_64-w64-mingw32/bin/SDL2_ttf.dll \
  /tmp/sdl2-win/SDL2_image-2.8.4/x86_64-w64-mingw32/bin/SDL2_image.dll

# Archive source
cd /home/home
sudo tar czf "$RDIR/cyberpunk2027-beta-${VER}-src.tar.gz" \
  --exclude=cyberpunk-2027/build --exclude=cyberpunk-2027/build-win64 \
  cyberpunk-2027/
```

---

## Contrôles (en jeu)

| Touche | Action |
|--------|--------|
| Flèches / ZQSD | Se déplacer |
| Espace | Attaquer |
| Tab | Changer d'arme |
| Entrée | Valider / Démarrer |
| R | Recommencer |
| M | Meta Shop |
| ESC | Menu pause |
