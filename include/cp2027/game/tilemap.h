#pragma once
#include <vector>
#include <string>
#include <cstdint>

// Valeur spéciale : case vide / transparente
#define TILE_EMPTY  -1

// Un layer est une grille 2D de tile_id
struct MapLayer {
    std::string         name;       // "ground", "walls", "decor" …
    int                 z_level;    // niveau de hauteur (multiplié par TILE_Z au rendu)
    std::vector<std::vector<int>>  tiles; // tiles[y][x]
    int                 width  = 0;
    int                 height = 0;

    void resize(int w, int h, int fill = TILE_EMPTY);
    int  get(int x, int y) const;
    void set(int x, int y, int tile_id);
    bool in_bounds(int x, int y) const;
};

// La tilemap entière = N layers empilés
class TileMap {
public:
    int width  = 0;
    int height = 0;

    void add_layer(const std::string &name, int z_level = 0);
    MapLayer       *get_layer(const std::string &name);
    const MapLayer *get_layer(const std::string &name) const;
    const std::vector<MapLayer> &layers() const { return layers_; }

    // Utilitaire : remplir un rectangle d'un layer avec un tile_id
    void fill_rect(const std::string &layer, int x, int y, int w, int h, int tile_id);

private:
    std::vector<MapLayer> layers_;
};

// Charge / sauvegarde au format CSV simple : un fichier par layer
// Format CSV : chaque ligne = une rangée Y, valeurs séparées par des virgules
namespace MapIO {
    bool load_csv(TileMap &map, const std::string &layer_name,
                  int z_level, const std::string &path);
    bool save_csv(const TileMap &map, const std::string &layer_name,
                  const std::string &path);
}
