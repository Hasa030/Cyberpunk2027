#include <cmath>
#include "cp2027/game/iso_renderer.h"
#include <SDL2/SDL_log.h>
#include <algorithm>

// ─── Camera ──────────────────────────────────────────────────────────────────

void Camera::center_on(int map_x, int map_y, int screen_w, int screen_h) {
    // Calcule la position écran sans offset, puis recentre
    float sx = (float)(map_x - map_y) * (TILE_W / 2);
    float sy = (float)(map_x + map_y) * (TILE_H / 2);
    offset_x = (float)(screen_w  / 2) - sx * zoom;
    offset_y = (float)(screen_h  / 4) - sy * zoom;
}

// ─── IsoRenderer ─────────────────────────────────────────────────────────────

IsoRenderer::IsoRenderer(SDL_Renderer *ren, int screen_w, int screen_h)
    : ren_(ren), screen_w_(screen_w), screen_h_(screen_h) {}

SDL_Point IsoRenderer::world_to_screen(int mx, int my,
                                         int z_level, int z_offset_px) const {
    // Projection isométrique standard 2:1
    float sx = (float)(mx - my) * (tile_w_ / 2.f) * camera.zoom;
    float sy = (float)(mx + my) * (tile_h_ / 2.f) * camera.zoom;
    sy -= (float)(z_level * TILE_Z + z_offset_px) * camera.zoom;

    return SDL_Point{
        (int)(sx + camera.offset_x),
        (int)(sy + camera.offset_y)
    };
}

bool IsoRenderer::screen_to_world(int sx, int sy,
                                    int &out_x, int &out_y,
                                    int z_level) const {
    // Inverse la projection
    float rx = (sx - camera.offset_x) / camera.zoom;
    float ry = (sy - camera.offset_y) / camera.zoom;
    ry += (float)(z_level * TILE_Z);

    float map_x_f = (rx / (tile_w_ / 2.f) + ry / (tile_h_ / 2.f)) / 2.f;
    float map_y_f = (ry / (tile_h_ / 2.f) - rx / (tile_w_ / 2.f)) / 2.f;

    out_x = (int)std::floor(map_x_f);
    out_y = (int)std::floor(map_y_f);
    return true;
}

void IsoRenderer::draw_tile(const TileDef &def, int sx, int sy, Uint32 elapsed_ms) {
    SDL_Rect src = def.src_rect;

    // Animation : décale dans la spritesheet horizontalement
    if (def.anim_frames > 1 && def.anim_delay_ms > 0) {
        int frame = (elapsed_ms / def.anim_delay_ms) % def.anim_frames;
        src.x += frame * src.w;
    }

    int dst_w = (int)(src.w * camera.zoom);
    int dst_h = (int)(src.h * camera.zoom);

    // Aligner horizontalement au centre de la tile, verticalement au bas
    SDL_Rect dst {
        sx - dst_w / 2,
        sy - dst_h + (int)((tile_h_ / 2.f) * camera.zoom),
        dst_w,
        dst_h
    };

    SDL_RenderCopy(ren_, def.texture, &src, &dst);
}

void IsoRenderer::draw_layer(const MapLayer &layer,
                               const TilesetManager &ts,
                               Uint32 ms) {
    // Ordre painter : y croissant, puis x croissant dans chaque rangée
    // → les tiles du fond sont dessinées avant celles du premier plan
    for (int y = 0; y < layer.height; ++y) {
        for (int x = 0; x < layer.width; ++x) {
            int tile_id = layer.get(x, y);
            if (tile_id == TILE_EMPTY) continue;

            const TileDef *def = ts.get(tile_id);
            if (!def) continue;

            // Ignore les overlays au premier passage (dessinés après entités)
            if (def->flags & TILE_OVERLAY) continue;

            SDL_Point p = world_to_screen(x, y, layer.z_level, def->z_offset);

            // Culling simple : ne rend pas ce qui est hors de l'écran
            int margin = (int)(tile_h_ * 2 * camera.zoom);
            if (p.x < -margin || p.x > screen_w_ + margin) continue;
            if (p.y < -margin || p.y > screen_h_ + margin) continue;

            draw_tile(*def, p.x, p.y, ms);
        }
    }
}

void IsoRenderer::render(const TileMap &map,
                          const TilesetManager &tilesets,
                          Uint32 elapsed_ms) {
    // Trier les layers par z_level avant le rendu
    // (on copie juste les pointeurs pour ne pas toucher à l'original)
    std::vector<const MapLayer*> sorted;
    for (const auto &l : map.layers())
        sorted.push_back(&l);
    std::stable_sort(sorted.begin(), sorted.end(),
        [](const MapLayer *a, const MapLayer *b){
            return a->z_level < b->z_level;
        });

    // Passe 1 : tous les layers non-overlay
    for (const auto *layer : sorted)
        draw_layer(*layer, tilesets, elapsed_ms);

    // Passe 2 : overlays (transparences, lumières, …)
    for (const auto *layer : sorted) {
        for (int y = 0; y < layer->height; ++y) {
            for (int x = 0; x < layer->width; ++x) {
                int tile_id = layer->get(x, y);
                if (tile_id == TILE_EMPTY) continue;
                const TileDef *def = tilesets.get(tile_id);
                if (!def || !(def->flags & TILE_OVERLAY)) continue;
                SDL_Point p = world_to_screen(x, y, layer->z_level, def->z_offset);
                draw_tile(*def, p.x, p.y, elapsed_ms);
            }
        }
    }
}

void IsoRenderer::highlight_tile(int map_x, int map_y, SDL_Color color) {
    SDL_Point center = world_to_screen(map_x, map_y);
    int hw = (int)(tile_w_ / 2.f * camera.zoom);
    int hh = (int)(tile_h_ / 2.f * camera.zoom);

    // Losange isométrique
    SDL_Point pts[5] = {
        { center.x,      center.y - hh },
        { center.x + hw, center.y      },
        { center.x,      center.y + hh },
        { center.x - hw, center.y      },
        { center.x,      center.y - hh },
    };

    SDL_SetRenderDrawColor(ren_, color.r, color.g, color.b, color.a);
    SDL_SetRenderDrawBlendMode(ren_, SDL_BLENDMODE_BLEND);
    SDL_RenderDrawLines(ren_, pts, 5);
}
