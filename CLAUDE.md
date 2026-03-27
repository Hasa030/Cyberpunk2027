# CLAUDE.md — VM ubuntu-compil (10.40.0.19)

Ce fichier est le point de départ pour Claude Code sur cette VM.
Il décrit l'environnement, le projet en cours et comment travailler ici.

## Cette machine

- **Hostname** : ubuntu-compil
- **OS** : Ubuntu 25.04 Server
- **Rôle** : serveur de compilation C++ pour le projet Cyberpunk 2027 (ESAIP)
- **User SSH** : `home` (sudo disponible)
- **Connexion** : `ssh home@10.40.0.19` depuis le réseau Minthiyar

## Projet principal — Cyberpunk 2027

Un mod du jeu Diablo I via le fork **DevilutionX** (C++17, MPL-2.0), avec univers cyberpunk.
Projet Bachelor 2 ESAIP — 10 semaines (17/03 → 25/05/2026).

### Dépôt local

```
~/cyberpunk-2027/          ← dépôt git local (prototype SDL2)
├── BRIEF.md               ← lire en premier : contexte complet du projet
├── BUILD.md               ← instructions de compilation
├── CMakeLists.txt
├── src/                   ← sources C++17
│   ├── core/              ← SDL2 renderer + boucle principale
│   ├── game/              ← moteur isométrique, états, cartes
│   └── rpg/               ← stats CP2020, armes, cyberware, combat
├── include/cp2027/        ← headers
├── assets/                ← cartes .txt + polices TTF
└── build/                 ← binaire compilé (gitignore)
```

**Lire `~/cyberpunk-2027/BRIEF.md`** pour le contexte complet (équipe, planning, état du code).

### Compiler

```bash
cd ~/cyberpunk-2027
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
# Binaire : build/cyberpunk2027 (nécessite affichage pour SDL2)
```

### Tests

```bash
cd ~/cyberpunk-2027/build && ctest --output-on-failure
```

## Partage réseau — /mnt/projets

Partage SMB TrueNAS monté en `/mnt/projets` (automatique au boot).

```
/mnt/projets/
├── cyberpunk-2027-alpha-0.4.zip     ← archive build alpha
├── cyberpunk-2027-alpha-0.5.zip     ← archive build alpha
├── cyberpunk-2027-alpha-0.5-win64.zip
├── cyberpunk_hero.zip               ← assets hero
└── dossier-specification.pdf        ← CDC original
```

- **Serveur** : `//10.70.0.11/projets` (TrueNAS SCALE)
- **User** : `projets-smb` — credentials dans `/root/.projets-smb.creds`
- Si le montage est mort : `sudo mount /mnt/projets`

## Outils installés

| Outil | Version | Usage |
|-------|---------|-------|
| gcc/g++ | Ubuntu 25.04 | Compilation C++17 |
| cmake | 3.31.6 | Build system |
| make | — | Build |
| libsdl2-dev | 2.32.2 | Rendu 2D |
| libsdl2-ttf-dev | 2.24.0 | Texte SDL2 |
| git | 2.48.1 | Contrôle de version |

## Ressources réseau (accessibles depuis ce VLAN)

- **Gitea** (fork DevilutionX) : http://gitea.minthiyar.local — repo `cyberpunk-2027/cyberpunk-2027`
- **Coder** (IDE cloud) : https://coder.minthiyar.local
- **vCenter** : https://vcenter.minthiyar.local
- **PC principal** (infra Claude) : 10.10.0.185

## Notes importantes

- Fail2ban actif sur SSH — whitelist 10.10.0.0/24 et 10.50.0.0/24 configurée dans `/etc/fail2ban/jail.local`
- Si SSH refusé depuis le réseau local : quelque chose a réinitialisé jail.local — vérifier via vCenter Guest Ops
- Le binaire SDL2 nécessite un affichage (`DISPLAY=:0` ou Xvfb) pour tourner — cette VM n'a pas de DE
- Git config : `ubuntu-compil@minthiyar.local`
