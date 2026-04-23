#include "cp2027/game/tilemap.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <SDL2/SDL_log.h>
#include <algorithm>

// ─── MapLayer ────────────────────────────────────────────────────────────────

void MapLayer::resize(int w, int h, int fill) {
    width  = w;
    height = h;
    tiles.assign(h, std::vector<int>(w, fill));
}

int MapLayer::get(int x, int y) const {
    if (!in_bounds(x, y)) return TILE_EMPTY;
    return tiles[y][x];
}

void MapLayer::set(int x, int y, int tile_id) {
    if (!in_bounds(x, y)) return;
    tiles[y][x] = tile_id;
}

bool MapLayer::in_bounds(int x, int y) const {
    return x >= 0 && y >= 0 && x < width && y < height;
}

// ─── TileMap ─────────────────────────────────────────────────────────────────

void TileMap::add_layer(const std::string &name, int z_level) {
    MapLayer layer;
    layer.name    = name;
    layer.z_level = z_level;
    if (width > 0 && height > 0)
        layer.resize(width, height);
    layers_.push_back(std::move(layer));
}

MapLayer *TileMap::get_layer(const std::string &name) {
    for (auto &l : layers_)
        if (l.name == name) return &l;
    return nullptr;
}

const MapLayer *TileMap::get_layer(const std::string &name) const {
    for (const auto &l : layers_)
        if (l.name == name) return &l;
    return nullptr;
}

void TileMap::fill_rect(const std::string &layer_name,
                         int x, int y, int w, int h, int tile_id) {
    auto *layer = get_layer(layer_name);
    if (!layer) return;
    for (int ry = y; ry < y + h; ++ry)
        for (int rx = x; rx < x + w; ++rx)
            layer->set(rx, ry, tile_id);
}

// ─── MapIO ───────────────────────────────────────────────────────────────────

namespace MapIO {

bool load_csv(TileMap &map, const std::string &layer_name,
              int z_level, const std::string &path) {
    std::ifstream f(path);
    if (!f.is_open()) {
        SDL_Log("MapIO: impossible d'ouvrir '%s'", path.c_str());
        return false;
    }

    std::vector<std::vector<int>> data;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        std::vector<int> row;
        std::stringstream ss(line);
        std::string cell;
        while (std::getline(ss, cell, ',')) {
            try { row.push_back(std::stoi(cell)); }
            catch (...) { row.push_back(TILE_EMPTY); }
        }
        data.push_back(std::move(row));
    }

    if (data.empty()) return false;

    int h = (int)data.size();
    int w = 0;
    for (auto &row : data) w = std::max(w, (int)row.size());

    // Met à jour les dimensions globales de la map si nécessaire
    if (map.width == 0)  map.width  = w;
    if (map.height == 0) map.height = h;

    map.add_layer(layer_name, z_level);
    auto *layer = map.get_layer(layer_name);
    layer->resize(map.width, map.height);

    for (int ry = 0; ry < h && ry < map.height; ++ry)
        for (int rx = 0; rx < (int)data[ry].size() && rx < map.width; ++rx)
            layer->set(rx, ry, data[ry][rx]);

    SDL_Log("MapIO: layer '%s' chargé depuis '%s' (%dx%d)",
            layer_name.c_str(), path.c_str(), w, h);
    return true;
}

bool save_csv(const TileMap &map, const std::string &layer_name,
              const std::string &path) {
    const auto *layer = map.get_layer(layer_name);
    if (!layer) return false;

    std::ofstream f(path);
    if (!f.is_open()) return false;

    for (int y = 0; y < layer->height; ++y) {
        for (int x = 0; x < layer->width; ++x) {
            f << layer->get(x, y);
            if (x < layer->width - 1) f << ',';
        }
        f << '\n';
    }
    return true;
}

} // namespace MapIO
