#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <unordered_map>
#include <vector>
#include <string>

// Taille d'une tile en pixels DANS le tileset source
#define TILE_W  64
#define TILE_H  32
#define TILE_Z  16   // hauteur par "niveau" de z

// Drapeaux de comportement d'une tile
#define TILE_WALKABLE   (1 << 0)
#define TILE_BLOCKER    (1 << 1)
#define TILE_ANIMATED   (1 << 2)
#define TILE_OVERLAY    (1 << 3)   // dessiné après les entités

struct TileDef {
    int         id;
    SDL_Rect    src_rect;       // position dans le tileset PNG
    SDL_Texture *texture;       // référence (non owning) au tileset
    Uint32      flags;
    int         z_offset;       // décalage vertical supplémentaire (ex: mur = 32px vers le haut)
    // Animation
    int         anim_frames;    // 0 = statique
    int         anim_delay_ms;
};

class TilesetManager {
public:
    TilesetManager() = default;
    ~TilesetManager();

    // Charge un fichier PNG et découpe les tiles automatiquement
    // tile_w/h = taille d'une tile dans le PNG source
    bool load(SDL_Renderer *ren, const std::string &png_path,
              int tile_w = TILE_W, int tile_h = TILE_H,
              int first_id = 0);

    // Charge un PNG individuel comme une seule tile (toute l'image = 1 tile)
    bool load_single(SDL_Renderer *ren, const std::string &png_path, int id);

    // Définit les flags pour un tile id
    void set_flags(int id, Uint32 flags, int z_offset = 0,
                   int anim_frames = 0, int anim_delay_ms = 0);

    // Récupère la définition d'un tile (nullptr si inconnu)
    const TileDef *get(int id) const;

    void clear();

private:
    std::vector<SDL_Texture*>           textures_;   // owning
    std::unordered_map<int, TileDef>    defs_;
};
