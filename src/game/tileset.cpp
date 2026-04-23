#include "cp2027/game/tileset.h"
#include <SDL2/SDL_log.h>

TilesetManager::~TilesetManager() {
    clear();
}

bool TilesetManager::load(SDL_Renderer *ren, const std::string &png_path,
                           int tile_w, int tile_h, int first_id) {
    SDL_Surface *surf = IMG_Load(png_path.c_str());
    if (!surf) {
        SDL_Log("TilesetManager: impossible de charger '%s': %s",
                png_path.c_str(), IMG_GetError());
        return false;
    }

    SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
    SDL_FreeSurface(surf);
    if (!tex) {
        SDL_Log("TilesetManager: CreateTexture échoué: %s", SDL_GetError());
        return false;
    }
    textures_.push_back(tex);

    int tex_w, tex_h;
    SDL_QueryTexture(tex, nullptr, nullptr, &tex_w, &tex_h);

    int cols = tex_w / tile_w;
    int rows = tex_h / tile_h;
    int id   = first_id;

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            TileDef def;
            def.id           = id;
            def.texture      = tex;
            def.src_rect     = { col * tile_w, row * tile_h, tile_w, tile_h };
            def.flags        = TILE_WALKABLE; // walkable par défaut
            def.z_offset     = 0;
            def.anim_frames  = 0;
            def.anim_delay_ms = 0;
            defs_[id]        = def;
            ++id;
        }
    }
    SDL_Log("TilesetManager: '%s' chargé → %d tiles (id %d–%d)",
            png_path.c_str(), id - first_id, first_id, id - 1);
    return true;
}

void TilesetManager::set_flags(int id, Uint32 flags, int z_offset,
                                int anim_frames, int anim_delay_ms) {
    auto it = defs_.find(id);
    if (it == defs_.end()) return;
    it->second.flags        = flags;
    it->second.z_offset     = z_offset;
    it->second.anim_frames  = anim_frames;
    it->second.anim_delay_ms = anim_delay_ms;
}

const TileDef *TilesetManager::get(int id) const {
    auto it = defs_.find(id);
    return (it != defs_.end()) ? &it->second : nullptr;
}

bool TilesetManager::load_single(SDL_Renderer *ren, const std::string &png_path, int id) {
    SDL_Surface *surf = IMG_Load(png_path.c_str());
    if (!surf) {
        SDL_Log("TilesetManager: impossible de charger '%s': %s", png_path.c_str(), IMG_GetError());
        return false;
    }
    SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
    int w = surf->w, h = surf->h;
    SDL_FreeSurface(surf);
    if (!tex) return false;
    textures_.push_back(tex);

    TileDef def;
    def.id            = id;
    def.texture       = tex;
    def.src_rect      = {0, 0, w, h};
    def.flags         = TILE_WALKABLE;
    def.z_offset      = 0;
    def.anim_frames   = 0;
    def.anim_delay_ms = 0;
    defs_[id] = def;
    return true;
}

void TilesetManager::clear() {
    defs_.clear();
    for (auto *tex : textures_) SDL_DestroyTexture(tex);
    textures_.clear();
}
