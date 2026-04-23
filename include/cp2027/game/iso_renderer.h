#pragma once
#include <SDL2/SDL.h>
#include "cp2027/game/tileset.h"
#include "cp2027/game/tilemap.h"

// ─── Camera ──────────────────────────────────────────────────────────────────
struct Camera {
    float offset_x = 0.f;   // décalage écran en pixels
    float offset_y = 0.f;
    float zoom     = 1.f;   // 1.0 = taille normale

    void move(float dx, float dy) { offset_x += dx; offset_y += dy; }
    void center_on(int map_x, int map_y, int screen_w, int screen_h);
};

// ─── IsoRenderer ─────────────────────────────────────────────────────────────
class IsoRenderer {
public:
    IsoRenderer(SDL_Renderer *ren, int screen_w, int screen_h);

    // Projette des coordonnées de grille → pixels écran
    // z_offset : décalage vertical supplémentaire en pixels (murs, objets hauts)
    SDL_Point world_to_screen(int map_x, int map_y,
                               int z_level = 0,
                               int z_offset_px = 0) const;

    // Projette des coordonnées écran → grille (picking)
    // Retourne false si hors de la grille
    bool screen_to_world(int sx, int sy,
                          int &out_map_x, int &out_map_y,
                          int z_level = 0) const;

    // Rendu complet de la tilemap (tous les layers, dans l'ordre painter)
    void render(const TileMap &map, const TilesetManager &tilesets,
                Uint32 elapsed_ms);

    // Surligne la tile sous le curseur (debug / éditeur)
    void highlight_tile(int map_x, int map_y,
                         SDL_Color color = {255, 220, 50, 120});

    Camera camera;

private:
    void draw_tile(const TileDef &def, int sx, int sy, Uint32 elapsed_ms);
    void draw_layer(const MapLayer &layer, const TilesetManager &ts, Uint32 ms);

    SDL_Renderer *ren_;
    int screen_w_, screen_h_;
    int tile_w_ = TILE_W;
    int tile_h_ = TILE_H;
};
