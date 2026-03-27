# BRIEF — Cyberpunk 2027

## Contexte

Projet Bachelor 2 ESAIP — mod du jeu Diablo I via le fork **DevilutionX** (MPL-2.0), avec univers cyberpunk.
Durée : 10 semaines (17/03 → 25/05/2026), 7 jalons.
Tuteur : Benoit Girault (ESAIP).

## Equipe

| Pseudo AD | Prenom | Role |
|-----------|--------|------|
| minthiyar | Tristan | Chef de projet / infra |
| hugo | Hugo | Gameplay / classes (Street Samurai) |
| alex | Alexandre | Ennemis / graphismes (retextures) |
| arthur | Arthur | Documentation / tests |

## Ce depot

Ce depot contient le **prototype standalone SDL2** (version merged).
C'est une base technique independante de DevilutionX, utilisee pour :

- Valider les mecaniques de jeu (mouvement, combat, stats RPG)
- Servir de reference pour l'integration dans DevilutionX
- Compiler et tester rapidement sans `DIABDAT.MPQ`

Il est distinct du fork DevilutionX (voir Gitea : `http://gitea.minthiyar.local/cyberpunk-2027/cyberpunk-2027`).

## Architecture du code

```
cyberpunk-2027/
├── src/
│   ├── main.cpp                  # Point d'entree
│   ├── core/
│   │   ├── application.cpp       # Boucle principale SDL2
│   │   └── sdl_renderer.cpp      # Rendu isometrique + HUD
│   ├── game/
│   │   ├── game_state.cpp        # Etats : Running / Victory / Defeat
│   │   ├── isometric.cpp         # Projection grille -> isometrique
│   │   └── level_loader.cpp      # Chargement cartes .txt
│   └── rpg/
│       ├── stats.cpp             # Statistiques personnage (CP2020)
│       ├── weapons.cpp           # Armes et degats
│       ├── cyberware.cpp         # Augmentations cybernetiques
│       └── combat.cpp            # Systeme de combat
├── include/cp2027/               # Headers correspondants
├── assets/
│   ├── maps/                     # Cartes texte (corp-district.txt, server-farm.txt)
│   └── fonts/                    # DejaVuSansMono (SDL_ttf)
├── docs/                         # Documentation technique
├── tests/                        # Tests unitaires
├── CMakeLists.txt                # Build cross-platform (Linux + Windows/vcpkg)
└── BUILD.md                      # Instructions de compilation
```

## Compilation (cette VM — ubuntu-compil)

```bash
# Dependances deja installees : libsdl2-dev libsdl2-ttf-dev cmake g++
cd ~/cyberpunk-2027
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)

# Lancer (necessite un ecran ou Xvfb)
./build/cyberpunk2027

# Tests unitaires
cd build && ctest --output-on-failure
```

## Controles

| Touche | Action |
|--------|--------|
| Fleches / ZQSD | Deplacement |
| Espace | Attaque |
| Tab | Changer d'arme |
| Entree | Valider / Demarrer / Niveau suivant |
| R | Recommencer |
| Echap | Quitter |

## Etat actuel (27/03/2026)

### Fonctionnel (v0.3 prototype)
- Moteur isometrique SDL2 + SDL_ttf
- 2 niveaux : `corp-district.txt` (16x16) et `server-farm.txt` (21x20)
- HUD complet : HP/EN/ATK/DEF avec barres colorees
- Systeme RPG : stats CP2020, armes, cyberware, combat avec cooldown
- IA ennemie (poursuite + degats de proximite)
- Etats de partie : Menu → Running → Victory/Defeat
- Minimap en bas a droite
- 9 tests unitaires passants

### Modules RPG (version merged)
- `stats.cpp` — Street Samurai : FOR 8, REF 9, INT 6, COOL 7, LUCK 5, MA 7, EMP 4, TECH 5, ATT 6, RUN 21
- `weapons.cpp` — Monoblade, Handgun (degats/portee/type)
- `cyberware.cpp` — Neural Processing Chip, Mantis Blades, Reflex Boosters (slots, bonus stats)
- `combat.cpp` — calcul degats avec armure, cooldown, chance de critique

### Prochaines etapes (planning J2-J7)
- **J2 (28/03)** : build DevilutionX fonctionnel (necessite `DIABDAT.MPQ`)
- **J3 (11/04)** : Hugo — `itemdat.tsv` (Neural Processing Chip, Monoblade, Combat Stim Pack)
- **J5 (02/05)** : Alex — sprites CEL 8-bit (Sentinel Drone + Corp-Soldier)
- **J7 (25/05)** : rendu final ESAIP

## Ressources

- **Gitea** (fork DevilutionX) : http://gitea.minthiyar.local/cyberpunk-2027/cyberpunk-2027
- **Coder** (IDE cloud) : https://coder.minthiyar.local
- **CDC** : `/home/shared/cyberpunk-2027/CDC-Cyberpunk2027.pdf` (sur PC principal)
- **DevilutionX upstream** : https://github.com/diasurgical/devilutionX
