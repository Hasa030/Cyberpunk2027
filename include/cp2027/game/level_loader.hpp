#pragma once

#include <string>
#include <vector>

#include "cp2027/game/game_state.hpp"

namespace cp2027::game {

struct LoadedLevel {
    MapData map;
    TileCoord player_spawn {0, 0};
    std::vector<Enemy> enemies;
    std::vector<Pickup> pickups;
};

LoadedLevel load_level_from_file(const std::string& path);

/// Generate a procedural cyberpunk level using BSP
LoadedLevel generate_procedural_level(int width, int height, int difficulty,
                                      LevelTheme theme = LevelTheme::Street,
                                      bool is_boss = false);

}  // namespace cp2027::game
