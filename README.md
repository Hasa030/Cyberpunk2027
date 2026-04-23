# Cyberpunk 2027

Roguelike isométrique 2.5D en C++17 / SDL2. Univers cyberpunk, systèmes RPG inspirés de CP2020, 100 niveaux procéduraux.

> Projet Bachelor 2 — ESAIP (17/03 → 25/05/2026)  
> Équipe : Tristan Mehandia · Hugo Vavasseur · Alexandre Pinault · Arthur Le Floch

---

## Aperçu

- **Rendu isométrique 2.5D** — painter's algorithm, murs 3 faces, ambient occlusion de contact, fog of war
- **100 niveaux / 10 zones** générés procéduralement (BSP), difficulté progressive
- **Roguelike** — 12 perks cumulables par run, extraction conditionnelle, boss à phases
- **RPG CP2020** — 5 rôles, 16 armes, 13 cyberware, système de stats complet
- **Méta-progression** — devise REP persistante, 9 déblocages permanents entre les runs
- **Build cross-platform** — Linux natif + Windows via cross-compilation mingw-w64

---

## Compilation

### Prérequis

| Linux | Windows (cross-compile) |
|-------|------------------------|
| `cmake >= 3.16` | `mingw-w64` |
| `libsdl2-dev` | SDL2 2.30.11 mingw |
| `libsdl2-ttf-dev` | SDL2_ttf 2.22.0 mingw |
| `libsdl2-image-dev` | SDL2_image 2.8.4 mingw |

### Linux

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/cyberpunk2027
```

### Windows (cross-compile depuis Linux)

```bash
# Télécharger les SDK SDL2 mingw
wget https://github.com/libsdl-org/SDL/releases/download/release-2.30.11/SDL2-devel-2.30.11-mingw.tar.gz
wget https://github.com/libsdl-org/SDL_ttf/releases/download/release-2.22.0/SDL2_ttf-devel-2.22.0-mingw.tar.gz
wget https://github.com/libsdl-org/SDL_image/releases/download/release-2.8.4/SDL2_image-devel-2.8.4-mingw.tar.gz

mkdir -p /tmp/sdl2-win && tar xf SDL2-devel-2.30.11-mingw.tar.gz -C /tmp/sdl2-win
tar xf SDL2_ttf-devel-2.22.0-mingw.tar.gz -C /tmp/sdl2-win
tar xf SDL2_image-devel-2.8.4-mingw.tar.gz -C /tmp/sdl2-win

cmake -S . -B build-win64 \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw64.cmake \
  -DCMAKE_BUILD_TYPE=Release \
  "-DCMAKE_PREFIX_PATH=/tmp/sdl2-win/SDL2-2.30.11/x86_64-w64-mingw32;\
/tmp/sdl2-win/SDL2_ttf-2.22.0/x86_64-w64-mingw32;\
/tmp/sdl2-win/SDL2_image-2.8.4/x86_64-w64-mingw32"
cmake --build build-win64 -j$(nproc)
```

Le runtime MinGW est lié statiquement — aucune DLL MinGW nécessaire dans le zip de release.

### Tests

```bash
cd build && ctest --output-on-failure
```

---

## Contrôles

| Touche | Action |
|--------|--------|
| Flèches / ZQSD | Se déplacer |
| Espace | Attaquer |
| Tab | Changer d'arme |
| Entrée | Valider / Passer au niveau suivant |
| R | Recommencer |
| M | Ouvrir le Meta Shop (REP) |
| F11 | Plein écran / fenêtre |
| ESC | Menu pause |

---

## Gameplay

### Boucle de jeu

```
Title → RoleSelect → Playing → [PerkSelect] → Playing → ...
                                     ↓ mort ou victoire
                                RunSummary → MetaScreen
                                     ↓ Entrée
                                Title (nouvelle run)
```

### Les 10 zones

| Zone | Niveaux | Ambiance |
|------|---------|----------|
| Street | 1–10 | Territoire de gangs |
| Slums | 11–20 | Souterrains désespérés |
| Corp Lobby | 21–30 | Périmètre corporate |
| Corp Office | 31–40 | Étages élite |
| Server Farm | 41–50 | Défenses automatisées |
| Sewer | 51–60 | Réseau souterrain |
| Military | 61–70 | Puissance de feu lourde |
| Bio Lab | 71–80 | Expériences cybernétiques |
| Deep Grid | 81–90 | Kill zones virtuelles |
| Core | 91–100 | Commandement corporate |

- **Mini-boss** tous les 5 niveaux, **Zone Boss** tous les 10 niveaux (escorte ×2 gardes)
- **OMEGA DIRECTIVE** au niveau 100 : countdown 10 secondes — aucune survie possible

### Boss — Phases de combat

Les boss de niveau ≥ 50 passent en **Phase 2** à 50% HP :
- Tint rouge, ring magenta pulsant, label `!! NOM !!`
- Cooldown d'attaque réduit (×5 au lieu de ×8)
- Spawn d'un garde supplémentaire

### Perks (roguelike)

Entre chaque niveau, choisissez 1 perk parmi 3 proposés :

| Perk | Effet |
|------|-------|
| NANO-REGEN / NANO-REGEN II | Régénération HP par tick |
| SUBDERMAL+ / ARMOR WEAVE / BALLISTIC WEAVE | Bonus armure SP |
| MUSCLE GRAFT / STIM OVERLOAD | Bonus HP max |
| TARGETING AI / REFLEX BOOST | Bonus précision |
| BERSERKER / ADRENAL PUMP | Bonus dommages |
| AMMO PRINTER | +20 munitions par pickup |
| NEURAL HACK | XP ×2 sur les kills |

### Méta-progression (REP)

La devise **REP** est gagnée à chaque run et persiste entre les parties (`~/.config/cyberpunk2027/meta.dat`) :

| Déblocage | Coût REP | Effet |
|-----------|----------|-------|
| BIO-CACHE I | 150 | +15 HP de départ |
| SUBDERMAL LINER | 250 | +2 SP Armure de départ |
| NEURAL CACHE | 350 | 1 perk gratuit par run |
| ASSAULT PROTOCOL | 500 | Assault Rifle disponible |
| BIO-CACHE II | 700 | +25 HP supplémentaires |
| CHROME VEINS | 900 | 1 cyberware gratuit par run |
| BALLISTIC WEAVE | 1100 | +4 SP Armure supplémentaires |
| PERK OVERDRIVE | 1400 | Perk bonus auto par niveau |
| ALPHA LOADOUT | 2000 | Arme T2 + cyberware de départ |

---

## Architecture

```
cyberpunk-2027/
├── src/
│   ├── main.cpp
│   ├── core/
│   │   ├── application.cpp       # Boucle principale SDL2, gestion événements
│   │   └── sdl_renderer.cpp      # Rendu isométrique, HUD, UI, animations
│   ├── game/
│   │   ├── game_state.cpp        # Machine d'états, logique gameplay
│   │   ├── level_loader.cpp      # Génération procédurale BSP
│   │   ├── isometric.cpp         # Projection grille → coordonnées ISO
│   │   ├── tileset.cpp / tilemap.cpp / iso_renderer.cpp   # Sous-système tilemap
│   │   └── meta_save.cpp         # Persistance méta-progression
│   └── rpg/
│       ├── stats.cpp             # Statistiques CP2020
│       ├── weapons.cpp           # 16 armes
│       ├── cyberware.cpp         # 13 augmentations
│       └── combat.cpp            # Calcul dommages, cooldowns, critiques
├── include/cp2027/               # Headers publics (core/, game/, rpg/)
├── assets/
│   ├── fonts/                    # DejaVuSansMono (SDL_ttf)
│   ├── sprites/
│   │   ├── player/               # 8 directions × 6 frames (run)
│   │   └── enemies/              # 8 types × 8 directions × 6 frames
│   ├── tiles/                    # Textures ISO cyberpunk (PixelLab)
│   └── ui/icons/                 # 20 icônes pixel-art 32×32
├── cmake/
│   └── toolchain-mingw64.cmake   # Cross-compilation Windows
└── tests/
    ├── test_rpg.cpp
    └── test_game.cpp
```

### Bibliothèques CMake

```
cp2027_rpg  ←  stats, weapons, cyberware, combat
cp2027_game ←  cp2027_rpg + isometric, tileset, tilemap, level_loader, game_state, meta_save
cp2027_core ←  cp2027_game + sdl_renderer, application
cyberpunk2027 (exe) ← cp2027_core
```

### Ennemis

8 types avec sprites animés (8 directions × 6 frames, ~150ms/frame) :

`Corp Soldier` · `Gang Banger` · `Netrunner` · `Cyber Psycho` · `Corp Elite` · `Bounty Hunter` · `TurretBot` · `Sentinel Drone`

---

## Rôles jouables

| Rôle | Profil CP2020 |
|------|--------------|
| Solo | Combat pur — FOR/REF élevés |
| Netrunner | Hack et subtilité — INT élevée |
| Techie | Ingénierie — TECH élevée |
| Fixer | Polyvalent — COOL/LUCK élevés |
| Nomad | Survie — MA/RUN élevés |

---

## Changelog

Voir [CHANGELOG.md](CHANGELOG.md) pour l'historique complet des versions (v0.1 → v0.14).

---

## Licence

Projet académique — ESAIP Bachelor 2, 2026.
