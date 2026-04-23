# CLAUDE.md — VM ubuntu-compil / cyberpunk-2027

Point de départ pour Claude Code sur cette VM. Lire entièrement avant de toucher au code.

---

## Environnement machine

| Propriété | Valeur |
|-----------|--------|
| Hostname | ubuntu-compil |
| OS | Ubuntu 25.04 Server |
| User SSH | `home` (sudo dispo) |
| User Claude Code | `teams` (pas de sudo direct) |
| IP | 10.40.0.19 |

**Toutes les commandes sur le repo doivent être préfixées `sudo`** car le repo appartient à `home`, pas à `teams`.

```bash
# Exemples
sudo cmake -S /home/home/cyberpunk-2027 ...
sudo make -C /home/home/cyberpunk-2027/build ...
sudo cat /home/home/cyberpunk-2027/src/...
```

---

## Projet — Cyberpunk 2027

Jeu isométrique 2.5D roguelike, univers cyberpunk, **C++17 / SDL2**.
Projet Bachelor 2 ESAIP (17/03 → 25/05/2026).
Équipe : Tristan MEHANDIA, Hugo VAVASSEUR, Alexandre PINAULT, Arthur LE FLOCH.

**Version actuelle : 0.14.0**

### Repo

```
/home/home/cyberpunk-2027/
├── CLAUDE.md               ← ce fichier
├── BRIEF.md                ← contexte projet (équipe, planning)
├── BUILD.md                ← instructions compilation détaillées
├── CHANGELOG.md            ← historique versions
├── CMakeLists.txt
├── cmake/
│   └── toolchain-mingw64.cmake   ← cross-compile Windows
├── src/
│   ├── main.cpp
│   ├── core/               ← sdl_renderer.cpp, application.cpp
│   ├── game/               ← game_state.cpp, level_loader.cpp, meta_save.cpp,
│   │                          isometric.cpp, tileset.cpp, tilemap.cpp, iso_renderer.cpp
│   └── rpg/                ← stats.cpp, weapons.cpp, cyberware.cpp, combat.cpp
├── include/cp2027/
│   ├── core/               ← sdl_renderer.hpp, application.hpp
│   ├── game/               ← game_state.hpp, isometric.hpp, tileset.h,
│   │                          tilemap.h, iso_renderer.h, level_loader.hpp, meta_save.hpp
│   └── rpg/                ← stats.hpp, weapons.hpp, cyberware.hpp, combat.hpp
├── assets/
│   ├── fonts/              ← *.ttf
│   ├── sprites/            ← joueur (run/dir/frame_N.png) + ennemis
│   │   └── enemies/        ← {corp_soldier,gang_banger,...}/run/{dir}/frame_N.png
│   └── ui/icons/           ← 20 icônes pixel-art 32×32 (perks, rôles, HUD)
├── tests/
│   ├── test_rpg.cpp
│   └── test_game.cpp
├── build/                  ← binaire Linux (gitignore)
└── build-win64/            ← binaire Windows (gitignore)
```

### Bibliothèques CMake

```
cp2027_rpg  ← stats, weapons, cyberware, combat
cp2027_game ← isometric, tileset, tilemap, level_loader, game_state, meta_save
cp2027_core ← sdl_renderer, application
→ exe: cyberpunk2027
```

---

## Build

### Linux

```bash
sudo cmake -S /home/home/cyberpunk-2027 \
           -B /home/home/cyberpunk-2027/build \
           -DCMAKE_BUILD_TYPE=Release
sudo make -C /home/home/cyberpunk-2027/build -j$(nproc)
```

### Windows (cross-compile mingw-w64)

```bash
# SDL2 mingw dev packages dans /tmp/sdl2-win/ — peuvent disparaître au reboot !
# Si absents : retélécharger depuis libsdl.org (SDL2-2.30.11, SDL2_ttf-2.22.0, SDL2_image-2.8.4)
sudo cmake -S /home/home/cyberpunk-2027 \
           -B /home/home/cyberpunk-2027/build-win64 \
           -DCMAKE_TOOLCHAIN_FILE=/home/home/cyberpunk-2027/cmake/toolchain-mingw64.cmake \
           -DCMAKE_BUILD_TYPE=Release \
           "-DCMAKE_PREFIX_PATH=/tmp/sdl2-win/SDL2-2.30.11/x86_64-w64-mingw32;\
/tmp/sdl2-win/SDL2_ttf-2.22.0/x86_64-w64-mingw32;\
/tmp/sdl2-win/SDL2_image-2.8.4/x86_64-w64-mingw32"
sudo make -C /home/home/cyberpunk-2027/build-win64 -j$(nproc)
```

Runtime MinGW lié **statiquement** (`-static-libgcc -static-libstdc++`) → pas de DLLs MinGW dans le zip.

### Tests

```bash
cd /home/home/cyberpunk-2027/build && sudo ctest --output-on-failure
```

---

## Partage Samba — Releases

- Serveur : `//10.70.0.11/projets` (TrueNAS SCALE), monté sur `/mnt/projets/`
- Credentials : user `projets-smb` / mdp `A5c8jfIPuPR2gLPAKLDy`
- Montage (si démonté) :
  ```bash
  sudo mount -t cifs //10.70.0.11/projets /mnt/projets \
    -o username=projets-smb,password=A5c8jfIPuPR2gLPAKLDy,vers=2.1,sec=ntlmssp,uid=1001,gid=1001
  ```
  **Important** : `vers=3.0` échoue sur ce TrueNAS — toujours utiliser `vers=2.1`.
- Releases dans `/mnt/projets/release/`

### Releases actuelles (v0.14)

| Fichier | Description |
|---------|-------------|
| `cyberpunk2027-beta-0.14-linux.zip` | Binaire Linux + assets |
| `cyberpunk2027-beta-0.14-win64.zip` | .exe + SDL2 DLLs + assets |
| `cyberpunk2027-beta-0.14-src.tar.gz` | Code source complet |

**Procédure release** : build Linux → build Windows → zipper (avec assets/) → uploader Samba → mettre CHANGELOG en tête.

---

## Architecture — État v0.14

### Rendu isométrique

- Isométrique 2.5D, painter's algorithm, `kTW=128 kTH=64 kWallHeight=80`
- Z-ordering : pass 1 tiles plates, pass 2 blocs+entités triés par `depth = x+y`
- Murs 3 faces (top diamond + latéral + arêtes), AO contact shadows
- TilesetManager : 3 textures cyber + 6 tiles indoor PixelLab

### Gameplay roguelike

- **100 niveaux / 10 zones** (10 niveaux par zone)
  `Street → Slums → CorpLobby → CorpOffice → ServerFarm → Sewer → Military → BioLab → DeepGrid → Core`
- `zone = (level-1)/10`, `zone_lv = (level-1)%10`
- Mini-boss `level%5==0`, Zone Boss `level%10==0` (+2 gardes), Final Boss `level==100`
- HP ennemis : `arch_hp × (1 + zone×0.40 + zone_lv×0.05)`
- Zone Boss : `arch_hp × (5.0 + zone×1.5)` +2 gardes
- **OMEGA DIRECTIVE (level 100)** : `purge_countdown_=600` ticks, mort forcée à expiration
- Extraction conditionnelle (tous ennemis tués), 12 perks, Level Up +10HP+heal+précision

### Boss — Phases (v0.14)

Champs Enemy : `max_hp_at_spawn`, `boss_phase`, `phase2_triggered`

- Phase 2 déclenchée à 50% HP pour tout boss de niveau ≥ 50
- Effets : tint rouge sprite (`SDL_SetTextureColorMod(255,60,60)`), ring magenta (30-40px, 0.18 rad/tick), inner arc, label `!! NOM !!` + "PHASE 2" clignotant, cooldown attaque ×5 (au lieu de ×8), +1 garde spawné (zone/final boss)
- Phase 2 spawn : collecté en `std::vector<Enemy> phase2_spawns` pour éviter invalidation de l'itérateur sur `enemies_`

### RPG CP2020

- 5 rôles (Solo, Netrunner, Techie, Fixer, Nomad)
- 16 armes, 13 cyberware, système stats CP2020
- 12 perks cumulables par run

### Méta-progression (v0.13)

- **Devise REP** persistante : `max(5, (level-1)×15 + kills×3)`, +2000 si victoire
- 9 déblocages permanents (BIO-CACHE I/II, SUBDERMAL LINER, NEURAL CACHE, ASSAULT PROTOCOL, CHROME VEINS, BALLISTIC WEAVE, PERK OVERDRIVE, ALPHA LOADOUT)
- Sauvegarde : `~/.config/cyberpunk2027/meta.dat` (plain text, cross-platform)
- `GamePhase` : `RunSummary` + `MetaScreen` en plus des phases existantes
- `MetaSave` dans `include/cp2027/game/meta_save.hpp` + `src/game/meta_save.cpp`

### Animations ennemis

- `SDL_Texture* tex_enemy_*[8][6]` (direction × frame) dans SdlRenderer
- Champs Enemy : `facing {0}`, `anim_frame {0}`
- Tick toutes les 9 ticks (~150ms) si alert, idle (frame 0) sinon
- 8 ennemis : Corp Soldier, Gang Banger, Netrunner, Cyber Psycho, Corp Elite, Bounty Hunter, TurretBot, Sentinel Drone

### UI — Icônes pixel-art

- 20 icônes 32×32 dans `assets/ui/icons/` (générées via PixelLab MCP)
  - 12 perks : `perk_nano-regen.png` … `perk_neural-hack.png`
  - 5 rôles : `role-solo.png` … `role-nomad.png`
  - 3 HUD : `hud-hp.png`, `hud-armor.png`, `hud-humanity.png`

---

## GamePhase — Machine d'états

```
Title → RoleSelect → Playing → PerkSelect → Playing → ...
                                   ↓ mort/victoire
                              RunSummary → MetaScreen → RunSummary
                                   ↓ Enter
                              Title (restart)
```

Dispatch dans `SdlRenderer::render()` et `Application::handle_event()`.

---

## PixelLab MCP

Clé API bearer : `1b628958-f23d-4512-82e2-0d0a34319a45`
Génère : tiles iso, characters, animations, tilesets top-down/sidescroller.
Résultats individuels (pas de sheet) — charger chaque PNG directement.

---

## Pièges et règles importantes

1. **`sudo` obligatoire** pour tout accès à `/home/home/cyberpunk-2027/`.
2. **Nouvelles fonctions SDL renderer** : toujours dans `namespace cp2027::core {}` dans `sdl_renderer.cpp`.
3. **Helpers dans game_state.cpp** : les fonctions helper (ex: `apply_perk_to_player`) doivent être définies *avant* leur premier appelant dans le fichier — pas de forward-declaration implicite en C++17 static.
4. **Boss HP bar** : utiliser `max_hp_at_spawn` (snapshot au spawn) comme dénominateur, pas `arch.hp` (base non scalé).
5. **Push_back pendant range-for** : si on spawne des ennemis pendant `update_enemies()`, collecter dans un vecteur temporaire et appliquer après la boucle.
6. **MinGW `mkdir`** : `_mkdir(path)` (1 arg) sous Windows, `mkdir(path, 0755)` sous Linux — macro cross-platform dans meta_save.cpp.
7. **Samba `vers=2.1`** : ne jamais utiliser `vers=3.0` sur ce TrueNAS.
8. **SDL2 mingw dans `/tmp/sdl2-win/`** : peut disparaître au reboot — retélécharger si absent.
9. **CHANGELOG** : nouvelle entrée toujours en tête (après la ligne `# CHANGELOG`).
10. **Toujours builder Linux + Windows** avant toute release.
