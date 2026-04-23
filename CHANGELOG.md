# CHANGELOG — Cyberpunk 2027

## [0.14.0] — 2026-04-23

### Boss — Phases de combat (niveau ≥ 50)
- **Phase 2** déclenchée à 50% HP pour tout boss de niveau ≥ 50
- Effets visuels phase 2 : tint rouge sprite (`SDL_SetTextureColorMod(255,60,60)`), ring magenta pulsant (30-40px, 0.18 rad/tick), inner arc
- Label `!! NOM !!` + sous-titre "PHASE 2" clignotant en rouge magenta
- Cooldown attaque ×5 en phase 2 (au lieu de ×8) — boss plus agressif
- Spawn d'un garde supplémentaire à l'entrée en phase 2 (zone/final boss)
- Champs Enemy : `max_hp_at_spawn`, `boss_phase`, `phase2_triggered`
- Collecte des spawns phase 2 dans `std::vector<Enemy> phase2_spawns` — évite l'invalidation d'itérateur sur `enemies_`

### Releases
- `cyberpunk2027-beta-0.14-linux.zip`
- `cyberpunk2027-beta-0.14-win64.zip`
- `cyberpunk2027-beta-0.14-src.tar.gz`

## [0.13.0] — 2026-04-20

### Méta-progression — Devise REP persistante
- **Devise REP** gagnée à chaque run : `max(5, (level-1)×15 + kills×3)`, +2000 si victoire complète
- **9 déblocages permanents** achetables entre les runs :
  - BIO-CACHE I & II (HP de départ), SUBDERMAL LINER (armure), NEURAL CACHE (précision)
  - ASSAULT PROTOCOL (dommages), CHROME VEINS (régén), BALLISTIC WEAVE (armure lourde)
  - PERK OVERDRIVE (4 perks au lieu de 3), ALPHA LOADOUT (arme de départ améliorée)
- Sauvegarde persistante : `~/.config/cyberpunk2027/meta.dat` (plain text, cross-platform)
- `GamePhase` : nouvelles phases `RunSummary` et `MetaScreen`
- `MetaSave` : `include/cp2027/game/meta_save.hpp` + `src/game/meta_save.cpp`
- Macro cross-platform `_mkdir` (Windows) / `mkdir` (Linux) dans meta_save.cpp

### Releases
- `cyberpunk2027-beta-0.13-linux.zip`
- `cyberpunk2027-beta-0.13-win64.zip`
- `cyberpunk2027-beta-0.13-src.tar.gz`

## [0.12.0] — 2026-04-17

### Système de progression — 100 niveaux / 10 zones
- **100 niveaux** organisés en **10 zones thématiques** (10 niveaux chacune) :
  Street → Slums → Corp Lobby → Corp Office → Server Farm → Sewer → Military → Bio Lab → Deep Grid → Core
- Difficulté progressive : HP ennemis `arch_hp × (1 + zone×0.40 + zone_lv×0.05)`, cartes jusqu à 80×80
- **Mini-boss** tous les 5 niveaux, **Zone Boss** tous les 10 niveaux (escorte ×2 gardes)
- **OMEGA DIRECTIVE** niveau 100 : purge countdown 10s — aucune survie, bypass armure
  - Countdown rouge clignotant, alerte à 5s et 2s
- Piscine ennemis thématique par zone (gangs → élites corp → drones → cyber-soldats…)

### Animations ennemis — 8 directions × 6 frames
- Tous les ennemis : animation de déplacement complète (8 dirs × 6 frames)
  Corp Soldier, Gang Banger, Netrunner, Cyber Psycho, Corp Elite, Bounty Hunter, TurretBot, Sentinel Drone
- Direction synchronisée avec le mouvement IA, frame toutes les 9 ticks (~150ms) si alert
- Idle (frame 0) quand non-alert

### UI/UX — Refonte pixel-art cyberpunk
- HUD : barres segmentées HP/HUM, progression zone 10 segments, radar, brackets pixel, tag zone
- Title screen : colonnes hex animées, titre glitché, scan diagonal
- Role select : 6 couleurs accent par rôle, badges [SOLO]/[NET]…, scan par carte
- Stats panel : brackets, barre segmentée ennemis, 2 colonnes
- Fin de partie : victoire scan vert ; défaite glitch rouge FLATLINED
- Perk select + pause : brackets pixel

### Sprites — Nouveaux ennemis
- Corp Elite, Bounty Hunter, TurretBot, Sentinel Drone : sprites + animations PixelLab

### Releases
- `cyberpunk2027-beta-0.12-linux.zip`
- `cyberpunk2027-beta-0.12-win64.zip`
- `cyberpunk2027-beta-0.12-src.tar.gz`

## [0.11.0] — 2026-04-10

### Roguelike — Boucle de progression
- **Écran de sélection de perk** entre chaque niveau : 3 implants proposés au hasard, navigation clavier ou touches 1/2/3
  - 12 perks disponibles : NANO-REGEN, SUBDERMAL+, MUSCLE GRAFT, TARGETING AI, BERSERKER, STIM OVERLOAD, REFLEX BOOST, ARMOR WEAVE, ADRENAL PUMP, NANO-REGEN II, AMMO PRINTER, NEURAL HACK
  - Effets : HP max, armure, bonus attaque, précision, régénération, capacité munitions, multiplicateur XP
  - Perks cumulables — chaque run peut aboutir à des builds radicalement différents
- **Extraction conditionnelle** : la sortie ne s'active que quand TOUS les ennemis sont éliminés
- **Level Up** donne désormais +10 HP max + soin complet + +1 précision (au lieu de +5 HP symbolique)
- Régénération par perk appliquée toutes les 60 ticks

### Ennemis — Scaling par niveau
- HP ennemis : `arch_hp × (1 + niveau × 0.18)` — les niveaux tardifs sont nettement plus difficiles
- Nombre d'ennemis croissant, plafonné à 12 par salle
- Boss tous les **5 niveaux** (était tous les 3 — plus de respiration entre les pics de difficulté)
- Boss : HP `arch_hp × (2.5 + niveau × 0.2)` — boss de niveau 20 = ~5× plus coriace qu'un ennemi normal
- Boss alerté dès le spawn, ring de feu animé (pulsation neon orange), nom en surbrillance `>> NOM <<`

### Rendu
- Z-ordering corrigé : entités triées avec les blocs par profondeur `x+y` — le joueur passe derrière les murs
- Version affichée : **beta 0.11**

## [0.10.0] — 2026-04-10

### Assets — Nettoyage final cyberpunk
- **Suppression totale des tiles chatgpt** : `cover_low.png`, `cover_high.png`, `wall_door.png`, `stairs.png`, `wall_window.png`, `floor_stone.png` (style medieval/pierre, incompatible avec l'esthétique cyberpunk) — supprimés du disque
- **Suppression des tiles outdoor PixelLab** : `pixellab/outdoor/tile_0-5.png` (bois/nature) — supprimés du disque
- Seules 3 textures tiles restent : `cyber-concrete-block-neon.png`, `cyber-wall-neon-sign.png`, `cyber-floor-holo-grid.png` + 6 tiles indoor PixelLab

### Rendu — Fallback procédural neon
- `CoverLow`, `CoverHigh`, `Door`, `Stairs`, `Vent` n'ont plus de texture atlas : rendu procédural neon (polygones colorés avec faces 2.5D) — cohérence visuelle garantie même sans asset
- Toutes les zones (Street/Corp/ServerFarm/DeepGrid) utilisent désormais les 6 tiles indoor PixelLab pour le sol (variété déterministe hash x,y)
- Correction color mod murs : 155/140/150 au lieu de 85/75/80 (faces latérales trop sombres/brunâtres)
- Correction alpha arêtes : 60-90 au lieu de 180-220 (quadrillage blanc trop visible)

### Build
- **Build Windows (x86-64)** : toolchain `cmake/toolchain-mingw64.cmake` (mingw-w64 13.2)
  - SDL2 2.30.11 + SDL2_ttf 2.22.0 + SDL2_image 2.8.4 (DLLs incluses)
  - `SDL_MAIN_HANDLED` — exécutable autonome sans dépendance WinMain
  - Release : `cyberpunk2027-beta-0.10-win64.zip`

## [0.9.0] — 2026-04-10

### Architecture
- **Migration TilesetManager** : les 15 pointeurs SDL_Texture* de tiles remplacés par un seul `TilesetManager tileset_`
  - Chaque tile a un ID stable (enum `kTidFloor`, `kTidWall`, `kTidIndoor0`…)
  - Flags déclaratifs : `TILE_BLOCKER` sur murs/portes, `TILE_ANIMATED` sur HazardElectric
  - Destruction propre via `tileset_.clear()` — plus de risque de double-free
- **Headers déplacés dans `include/`** : `tileset.h`, `tilemap.h`, `iso_renderer.h` accessibles depuis tout le projet
  - `renderer.cpp/h` renommé `iso_renderer.cpp/h` pour éviter la confusion avec `sdl_renderer`
- `textures_` (cache entity sprites) désormais exclusivement pour player/ennemis

## [0.8.0] — 2026-04-10

### Assets
- **Suppression des assets hors-sujet** : `floor_grass.png`, `floor_road.png` (herbe/route, rien a voir avec le cyberpunk), ainsi que `floor_dark.png`, `floor_stone2.png`, `wall_corner.png`, `wall_front.png`, `vent.png` — présents mais jamais chargés
- **Suppression des cartes statiques** `corp-district.txt` et `server-farm.txt` (remplacées par la procgen BSP depuis la 0.3)
- **Suppression des doublons de sol** `pixellab/floor_street/corp/server.png` — supersédés par les 12 tiles indoor/outdoor de la 0.7

### Rendu 2.5D
- **Murs décomposés en 3 faces** : face supérieure (diamant, luminosité pleine) + faces latérales (teinte sombre 85/75/80) + arêtes tracées — donne un vrai effet de bloc cubique au lieu d'un rectangle étiré
- **Cover et portes extrudés** : `CoverLow`, `CoverHigh`, `Door` utilisent maintenant la même décomposition 3 faces avec hauteur proportionnelle (1/5, 1/2, 3/4 de kWallHeight)
- **Ombres de contact (AO simulé)** : les dalles de sol adjacentes à un mur reçoivent un dégradé sombre sur leur bord exposé — estompe la jonction mur/sol
- **Hauteur des murs** : `kWallHeight` 52 → 80 px (murs nettement plus imposants, lecture de la carte améliorée)

## [0.7.0] — 2026-04-10

### Ajouts
- **Animation running joueur** : le personnage s'anime en 6 frames lorsqu'il se deplace (8 directions)
  - Sprites issus de PixelLab (`cyberpunk_hero_running-6`) — extraits depuis GIF multi-frames
  - Cadence 120ms/frame, retour au sprite idle a l'arret
  - Detection automatique du mouvement par comparaison de position
- **Tiles de sol varies par zone** : chaque case de sol pioche parmi 6 tiles PixelLab generes
  - Zone Street : outdoor tiles (6 variantes)
  - Zone Corp : indoor tiles (6 variantes)
  - Zone ServerFarm : mix outdoor/indoor
  - Zone DeepGrid : indoor dark (6 variantes) — la 4e zone avait un fallback generique, corrige
  - Variete deterministe (hash x,y) : la map garde toujours le meme aspect
- **Tiles animees** :
  - `HazardElectric` : scintillement neon incoherent par tile (flicker stochastique via frame_count)
  - `Terminal` : pulsation scan-line bleue (cycle 4 niveaux de luminosite)
- **Sous-systeme tilemap** integre (`TilesetManager`, `TileMap`, `IsoRenderer`) — base pour l'editeur de map futur
- 48 frames de run + 12 tiles indoor/outdoor ajoutes dans `assets/`

## [0.6.0] — 2026-04-03

### Ajouts
- **Menu pause ESC** : appuyer sur ESC pendant la partie ouvre un menu avec 4 options
  - Reprendre (Resume)
  - Plein ecran (toggle fullscreen)
  - Menu principal (remet le jeu a zero)
  - Quitter
- Navigation au clavier : fleches Haut/Bas pour selectionner, Entree pour confirmer
- **Build Windows (x86-64)** : compilation croisee mingw-w64
  - Executable `cyberpunk2027.exe` autonome avec SDL2.dll, SDL2_ttf.dll, SDL2_image.dll
  - Toolchain CMake dedie : `cmake/toolchain-mingw64.cmake`
  - Fix SDL_main linkage : `SDL_MAIN_HANDLED` + neutralisation de SDL2::SDL2main en cross-compile
- Phase `GamePhase::Paused` ajoutee au state machine
- Methodes `GameState::pause()` et `GameState::resume()`
- Direction du joueur (`facing`) : 8 directions (S, SE, E, NE, N, NW, W, SW) pour les sprites

---

## [0.4.0] — 2026-04-03

### Ajouts
- **Textures scales correctement** : toutes les tuiles sont maintenant etirees aux dimensions ecran
  - Tuiles sol : `128 x 64` px ecran
  - Tuiles mur/bloc : `128 x 116` px ecran (kTH + kWallHeight)
  - Correction du bug beta 0.3 ou les textures restaient a 64x64 natif
- **Plein ecran au demarrage** : `SDL_WINDOW_FULLSCREEN_DESKTOP` + `SDL_RenderSetLogicalSize(1280, 720)`
- Touche F11 pour basculer plein ecran / fenetre
- Tinting cyberpunk sur tuiles explorees (teinte sombre bleue 60/60/80)
- 17 textures chargees au demarrage depuis `assets/tiles/`

---

## [0.3.0] — 2026-04-03

### Ajouts
- **Vue isometrique style Diablo** : zoom x2 (tuiles 128x64, murs 52px de hauteur)
  - Avant : tuiles 64x32 — trop petites, vue aerienne
  - Apres : tuiles 128x64 + extrusion 2.5D, on se sent vraiment dans le jeu
- **Generation procedurale BSP** a tous les niveaux (fini les cartes statiques)
  - Taille de carte croissante : `28 + (niveau * 4)`, max 60x60
  - Placement de portes aux choke-points de couloir
  - Plus de couverture (CoverHigh), plus de dangers par salle, aeration (vents)
  - Nombre d'ennemis : `2 + difficulte`
- Ombres portees sous les entites
- Silhouettes 2.5D pour le joueur et les ennemis
- Rendu avec algorithme du peintre (painter's algorithm) pour l'isometrie correcte

---

## [0.2.0] — 2026-04-03

### Ajouts
- **Integration textures pixel art** : SDL2_image ajoute au projet
  - Tuiles depuis `assets/tiles/chatgpt/` (extraites de spritesheet via Pillow)
    - `floor_stone`, `floor_stone2`, `floor_dark`, `floor_road`, `floor_grass`
    - `wall_front`, `wall_door`, `wall_window`, `wall_corner`
    - `stairs`, `cover_low`, `cover_high`, `vent`
  - Tuiles PixelLab depuis `assets/tiles/indoor/` et `assets/tiles/outdoor/` (6 tiles chacun)
  - Sprite joueur 8 directions depuis `assets/sprites/player/`
- SDL2_image detecte via find_package + fallback pkg-config (cross-platform)
- Fallback procedurale si texture manquante (tuile coloree)
- Minimap ajoutee en bas a droite
- Legende des controles affichee en bas

---

## [0.1.0] — 2026-04-03 (base)

### Etat initial
- Rendu isometrique 100% procedurale (pas de textures)
- Systemes RPG CP2020 : stats, armes, cyberware, combat
- Chargement de cartes depuis fichiers `.txt` (`assets/maps/`)
- Generation BSP de base
- HUD : PV, munitions, arme active, journal de combat
- Ecran titre, selection de role (Solo, Netrunner, Techie, Nomad, Fixer)
- Phases : Menu → RoleSelect → Running → Combat → Victory / Defeat
- Armes : Pistolet, Fusil a pompe, Mitraillette, Fusil de precision, Corps-a-corps
- Ramassage d'items : munitions, medkit, cyberware
