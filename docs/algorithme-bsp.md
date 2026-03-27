# Algorithme BSP — Génération Procédurale de Niveaux

## Cyberpunk 2027 — Documentation Technique

---

## Qu'est-ce que le BSP ?

**BSP** = **Binary Space Partitioning** (Partitionnement Binaire de l'Espace)

C'est un algorithme classique utilisé dans les roguelikes (Rogue, Nethack, Diablo) pour
générer des donjons aléatoires. Le principe : on prend un grand rectangle, on le coupe
en deux, puis on coupe chaque moitié en deux, etc. Dans chaque morceau final, on place
une pièce. Ensuite on relie toutes les pièces par des couloirs.

**Avantages** :
- Les pièces ne se chevauchent jamais (chaque pièce est dans sa propre partition)
- Toutes les pièces sont toujours accessibles (l'arbre garantit la connectivité)
- Chaque partie génère un niveau différent

---

## Étape 1 — Découpage récursif

On part d'un rectangle qui représente tout le niveau (ex: 80×60 tuiles).

```
┌──────────────────────────────────────┐
│                                      │
│           Niveau entier              │
│             80 × 60                  │
│                                      │
└──────────────────────────────────────┘
```

On choisit un axe de coupe :
- Si le rectangle est **plus large que haut** → coupe **verticale**
- Si le rectangle est **plus haut que large** → coupe **horizontale**
- Part d'aléatoire pour varier

Le point de coupe est choisi entre **40% et 60%** de la dimension (pour éviter
des partitions trop fines d'un côté).

```
          Coupe verticale
┌──────────────────┬───────────────────┐
│                  │                   │
│     Gauche       │      Droite       │
│     (~45%)       │      (~55%)       │
│                  │                   │
└──────────────────┴───────────────────┘
```

On répète récursivement sur chaque moitié, jusqu'à ce que les morceaux soient
trop petits pour être re-découpés (`min_size`).

```
┌──────────┬───────────────────┐
│          │                   │
│    A     │        B          │
│          │                   │
├──────────┼─────────┬─────────┤
│          │         │         │
│    C     │    D    │    E    │
│          │         │         │
└──────────┴─────────┴─────────┘

Arbre résultant :

            Racine
           /      \
         /          \
      [A,C]        [B,D,E]
      /   \        /     \
     A     C      B     [D,E]
                        /   \
                       D     E
```

### Code correspondant (`level_loader.cpp`)

```cpp
void bsp_split(BSPNode& node, int min_size, std::mt19937& rng) {
    int w = node.w;
    int h = node.h;

    // Trop petit ? → feuille, on arrête
    if (w < min_size * 2 && h < min_size * 2) return;

    // Choisir l'axe : préférer couper le côté le plus long
    bool split_h;
    if (w < min_size * 2)      split_h = true;   // trop étroit → coupe horizontale
    else if (h < min_size * 2) split_h = false;  // trop bas → coupe verticale
    else                       split_h = (rng() % 2 == 0); // aléatoire

    // Point de coupe entre 40% et 60%
    int max_pos = (split_h ? h : w) - min_size;
    int min_pos = min_size;
    int pos = min_pos + rng() % (max_pos - min_pos + 1);

    // Créer les deux enfants
    node.left  = std::make_unique<BSPNode>(...);
    node.right = std::make_unique<BSPNode>(...);

    // Récursion
    bsp_split(*node.left, min_size, rng);
    bsp_split(*node.right, min_size, rng);
}
```

---

## Étape 2 — Création des pièces

Dans chaque **feuille** de l'arbre (nœud sans enfants), on crée une pièce
rectangulaire **plus petite** que la partition :

```
Partition :                    Pièce créée :
┌──────────────┐               ┌──────────────┐
│              │               │  ┌────────┐  │
│              │       →       │  │ FLOOR  │  │
│              │               │  │ FLOOR  │  │
│              │               │  └────────┘  │
└──────────────┘               └──────────────┘
                                  ^ marge aléatoire
```

- **Position** : aléatoire dans la partition (avec marge)
- **Taille** : aléatoire mais au minimum `min_size - 2`
- Les tuiles à l'intérieur sont marquées comme `FLOOR` (sol marchable)
- Tout le reste reste en `WALL` (mur)

```
Résultat avec 5 partitions :

┌──────────┬───────────────────┐
│ ┌──────┐ │  ┌─────────────┐  │
│ │Room A│ │  │   Room B    │  │
│ └──────┘ │  └─────────────┘  │
├──────────┼─────────┬─────────┤
│ ┌────┐   │ ┌─────┐ │ ┌───┐  │
│ │ C  │   │ │  D  │ │ │ E │  │
│ └────┘   │ └─────┘ │ └───┘  │
└──────────┴─────────┴─────────┘
```

---

## Étape 3 — Corridors en L

Pour relier les pièces, on remonte l'arbre et on connecte les pièces des
sous-arbres gauche et droit. Le corridor fait la forme d'un **L** :

```
    Room A                Room B
    ┌────┐                ┌────┐
    │    │                │    │
    │  * ├────────────┐   │    │
    │    │            │   │    │
    └────┘            │   └────┘
                      │
                      │
                      └───┤    │
                          │  * │
                          └────┘

    * = centre de la pièce
    Le corridor va d'abord horizontalement, puis verticalement
```

Largeur du corridor : **2 tuiles** (pour que le joueur puisse passer).

### Code correspondant

```cpp
void carve_corridor(MapData& map, int x1, int y1, int x2, int y2) {
    // Phase 1 : horizontal (de x1 vers x2)
    int sx = (x1 < x2) ? 1 : -1;
    for (int x = x1; x != x2; x += sx) {
        map.tiles[y1][x] = TileType::FLOOR;
        map.tiles[y1 + 1][x] = TileType::FLOOR;  // largeur 2
    }

    // Phase 2 : vertical (de y1 vers y2)
    int sy = (y1 < y2) ? 1 : -1;
    for (int y = y1; y != y2; y += sy) {
        map.tiles[y][x2] = TileType::FLOOR;
        map.tiles[y][x2 + 1] = TileType::FLOOR;  // largeur 2
    }
}
```

---

## Étape 4 — Peuplement

Une fois la carte générée (pièces + couloirs), on place les entités :

```
┌────────────────────────────────────────────┐
│                                            │
│   Room 1 (spawn)     Room 2               │
│   ┌────────┐         ┌──────────┐          │
│   │ [P]    ├─────────┤ [E] [H]  │          │
│   │        │         │     [A]  │          │
│   └────────┘         └────┬─────┘          │
│                           │                │
│                           │                │
│   Room 3              Room 4 (exit)        │
│   ┌──────────┐        ┌──────────┐         │
│   │ [E] [E]  ├────────┤ [T] [X]  │         │
│   │ [C]      │        │          │         │
│   └──────────┘        └──────────┘         │
│                                            │
└────────────────────────────────────────────┘

[P] = Joueur (spawn)     [E] = Ennemi
[X] = Extraction (sortie) [H] = Pickup santé
[A] = Pickup munitions    [C] = Couverture
[T] = Terminal
```

### Règles de placement

| Élément | Quantité | Où ? |
|---------|----------|------|
| Joueur | 1 | Centre de la **première** pièce |
| Extraction | 1 | Centre de la **dernière** pièce |
| Ennemis | `2 + difficulté` | Pièces aléatoires (sauf la première) |
| Pickups santé | Aléatoire | Cases `FLOOR` libres |
| Pickups munitions | Aléatoire | Cases `FLOOR` libres |
| Dangers (acide...) | Aléatoire | Cases `FLOOR` libres |
| Couvertures | Aléatoire | Cases `FLOOR` libres |
| Terminaux | Aléatoire | Dans les pièces |

### Scaling de la difficulté

```
Niveau 1 : 3 ennemis,  types 1-4 disponibles
Niveau 2 : 4 ennemis,  types 1-5 disponibles
Niveau 3 : 5 ennemis,  types 1-6 disponibles
...
Niveau 5 : 7 ennemis,  types 1-8 disponibles (max)
```

Le pool d'ennemis s'élargit : `pool_max = min(3 + difficulté, 8)`

---

## Résumé visuel complet

```
1. ESPACE TOTAL          2. DÉCOUPAGE BSP
┌──────────────┐         ┌───────┬──────┐
│              │         │       │      │
│              │    →    ├───┬───┤      │
│              │         │   │   │      │
└──────────────┘         └───┴───┴──────┘

3. PIÈCES                4. CORRIDORS
┌───────┬──────┐         ┌───────┬──────┐
│ ┌───┐ │┌──┐  │         │ ┌───┐ │┌──┐  │
├─┤   ├─┤│  │  │    →    ├─┤   ├═╪╡  │  │
│ └───┘ │└──┘  │         │ └─╤─┘ │└──┘  │
│┌─┐│┌─┐│      │         │┌─┤│┌─┐│      │
└┴─┴┴┴─┴┴──────┘         └┴═╧┴┴─┴┴──────┘

5. PEUPLEMENT
┌───────┬──────┐
│ ┌───┐ │┌──┐  │
├─┤[P]├═╪╡E ├──│
│ └─╤─┘ │└──┘  │
│┌─┤│┌──┐      │
└┴E╧┴┤X]┴──────┘
```

---

## Références

- **Fichier source** : `src/game/level_loader.cpp`
- **Inspiration** : Algorithme utilisé dans Rogue (1980), Nethack, et Diablo (1996)
- **Article de référence** : [Procedural Dungeon Generation Algorithm](https://www.roguebasin.com/index.php/Basic_BSP_Dungeon_generation) (RogueBasin)
