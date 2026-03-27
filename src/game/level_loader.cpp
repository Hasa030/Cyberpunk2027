#include "cp2027/game/level_loader.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace cp2027::game {

// ============================================================================
// FILE-BASED LEVEL LOADING (from v0.3)
// ============================================================================

static rpg::EnemyType char_to_enemy_type(char c) {
    switch (c) {
        case 'D': return rpg::EnemyType::SentinelDrone;
        case 'E': return rpg::EnemyType::CorpSoldier;
        case 'G': return rpg::EnemyType::GangBanger;
        case 'C': return rpg::EnemyType::CyberPsycho;
        case 'L': return rpg::EnemyType::CorpElite;
        case 'N': return rpg::EnemyType::Netrunner;
        case 'T': return rpg::EnemyType::TurretBot;
        case 'B': return rpg::EnemyType::BountyHunter;
        default: return rpg::EnemyType::SentinelDrone;
    }
}

LoadedLevel load_level_from_file(const std::string& path) {
    std::ifstream input(path);
    if (!input.is_open())
        throw std::runtime_error("Unable to open level file: " + path);

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty()) lines.push_back(line);
    }
    if (lines.empty())
        throw std::runtime_error("Level file is empty: " + path);

    const std::size_t width = lines.front().size();

    LoadedLevel level;
    level.map.width = static_cast<int>(width);
    level.map.height = static_cast<int>(lines.size());
    level.map.tiles.assign(width * lines.size(), TileType::Floor);

    for (std::size_t y = 0; y < lines.size(); ++y) {
        for (std::size_t x = 0; x < width && x < lines[y].size(); ++x) {
            const char cell = lines[y][x];
            const TileCoord pos {static_cast<int>(x), static_cast<int>(y)};
            const std::size_t idx = y * width + x;

            switch (cell) {
                case '.': level.map.tiles[idx] = TileType::Floor; break;
                case '#': level.map.tiles[idx] = TileType::Wall; break;
                case 'X': level.map.tiles[idx] = TileType::Extraction; break;
                case 'P':
                    level.map.tiles[idx] = TileType::Floor;
                    level.player_spawn = pos;
                    break;
                case 'H': // Hazard
                    level.map.tiles[idx] = TileType::HazardElectric;
                    break;
                case 'c': // Low cover
                    level.map.tiles[idx] = TileType::CoverLow;
                    break;
                case 'K': // High cover
                    level.map.tiles[idx] = TileType::CoverHigh;
                    break;
                case 'O': // Door
                    level.map.tiles[idx] = TileType::Door;
                    break;
                case 'V': // Vent
                    level.map.tiles[idx] = TileType::Vent;
                    break;
                case 'W': // Terminal
                    level.map.tiles[idx] = TileType::Terminal;
                    break;
                case 'D': case 'E': case 'G': case 'C':
                case 'L': case 'N': case 'T': case 'B': {
                    level.map.tiles[idx] = TileType::Floor;
                    auto etype = char_to_enemy_type(cell);
                    const auto& arch = rpg::enemy_archetype(etype);
                    level.enemies.push_back({
                        .type = etype,
                        .position = pos,
                        .current_hp = arch.hp,
                        .attack_cooldown = 0,
                        .alive = true,
                        .alert = false,
                    });
                    break;
                }
                case 'A': {
                    level.map.tiles[idx] = TileType::Floor;
                    level.pickups.push_back({
                        .type = PickupType::HealthStim,
                        .name = "Stim-Pack",
                        .description = "Restaure 20 HP.",
                        .position = pos,
                        .collected = false,
                        .amount = 20,
                    });
                    break;
                }
                default:
                    level.map.tiles[idx] = TileType::Floor;
                    break;
            }
        }
    }
    return level;
}

// ============================================================================
// PROCEDURAL BSP LEVEL GENERATION (adapted from night_city.cpp)
// ============================================================================

namespace {

struct BSPNode {
    int x, y, w, h;
    int room_x, room_y, room_w, room_h;
    BSPNode* left {nullptr};
    BSPNode* right {nullptr};
    bool has_room {false};
};

void bsp_split(BSPNode* node, int min_size, int depth) {
    if (depth <= 0 || node->w < min_size * 2 || node->h < min_size * 2)
        return;

    bool split_horizontal = (std::rand() % 2) == 0;
    if (node->w > node->h * 1.5f) split_horizontal = false;
    if (node->h > node->w * 1.5f) split_horizontal = true;

    if (split_horizontal) {
        int split = node->y + min_size + std::rand() % (node->h - min_size * 2 + 1);
        node->left = new BSPNode{node->x, node->y, node->w, split - node->y, 0,0,0,0};
        node->right = new BSPNode{node->x, split, node->w, node->y + node->h - split, 0,0,0,0};
    } else {
        int split = node->x + min_size + std::rand() % (node->w - min_size * 2 + 1);
        node->left = new BSPNode{node->x, node->y, split - node->x, node->h, 0,0,0,0};
        node->right = new BSPNode{split, node->y, node->x + node->w - split, node->h, 0,0,0,0};
    }

    bsp_split(node->left, min_size, depth - 1);
    bsp_split(node->right, min_size, depth - 1);
}

void bsp_create_rooms(BSPNode* node, int min_room) {
    if (node->left == nullptr && node->right == nullptr) {
        // Leaf: create room
        int rw = min_room + std::rand() % std::max(1, node->w - min_room - 1);
        int rh = min_room + std::rand() % std::max(1, node->h - min_room - 1);
        if (rw > node->w - 2) rw = node->w - 2;
        if (rh > node->h - 2) rh = node->h - 2;
        if (rw < 3) rw = 3;
        if (rh < 3) rh = 3;
        int rx = node->x + 1 + std::rand() % std::max(1, node->w - rw - 1);
        int ry = node->y + 1 + std::rand() % std::max(1, node->h - rh - 1);
        node->room_x = rx;
        node->room_y = ry;
        node->room_w = rw;
        node->room_h = rh;
        node->has_room = true;
        return;
    }
    if (node->left) bsp_create_rooms(node->left, min_room);
    if (node->right) bsp_create_rooms(node->right, min_room);
}

void bsp_get_room_center(BSPNode* node, int& cx, int& cy) {
    if (node->has_room) {
        cx = node->room_x + node->room_w / 2;
        cy = node->room_y + node->room_h / 2;
        return;
    }
    if (node->left) { bsp_get_room_center(node->left, cx, cy); return; }
    if (node->right) { bsp_get_room_center(node->right, cx, cy); return; }
    cx = node->x + node->w / 2;
    cy = node->y + node->h / 2;
}

void carve_corridor(std::vector<TileType>& tiles, int w,
                     int x1, int y1, int x2, int y2)
{
    // L-shaped corridor
    int cx = x1, cy = y1;
    while (cx != x2) {
        if (cx >= 0 && cx < w && cy >= 0)
            tiles[cy * w + cx] = TileType::Floor;
        cx += (x2 > cx) ? 1 : -1;
    }
    while (cy != y2) {
        if (cx >= 0 && cx < w && cy >= 0)
            tiles[cy * w + cx] = TileType::Floor;
        cy += (y2 > cy) ? 1 : -1;
    }
}

void bsp_connect(BSPNode* node, std::vector<TileType>& tiles, int map_w) {
    if (!node->left || !node->right) return;
    bsp_connect(node->left, tiles, map_w);
    bsp_connect(node->right, tiles, map_w);

    int lx, ly, rx, ry;
    bsp_get_room_center(node->left, lx, ly);
    bsp_get_room_center(node->right, rx, ry);
    carve_corridor(tiles, map_w, lx, ly, rx, ry);
}

void bsp_carve_rooms(BSPNode* node, std::vector<TileType>& tiles, int map_w) {
    if (node->has_room) {
        for (int y = node->room_y; y < node->room_y + node->room_h; ++y)
            for (int x = node->room_x; x < node->room_x + node->room_w; ++x)
                tiles[y * map_w + x] = TileType::Floor;
        return;
    }
    if (node->left) bsp_carve_rooms(node->left, tiles, map_w);
    if (node->right) bsp_carve_rooms(node->right, tiles, map_w);
}

void bsp_collect_rooms(BSPNode* node, std::vector<BSPNode*>& rooms) {
    if (node->has_room) { rooms.push_back(node); return; }
    if (node->left) bsp_collect_rooms(node->left, rooms);
    if (node->right) bsp_collect_rooms(node->right, rooms);
}

void bsp_free(BSPNode* node) {
    if (!node) return;
    bsp_free(node->left);
    bsp_free(node->right);
    delete node;
}

} // anonymous

LoadedLevel generate_procedural_level(int width, int height, int difficulty) {
    LoadedLevel level;
    level.map.width = width;
    level.map.height = height;
    level.map.tiles.assign(width * height, TileType::Wall);

    // BSP generation
    BSPNode root {0, 0, width, height, 0,0,0,0};
    int min_room = 4;
    bsp_split(&root, min_room + 2, 5);
    bsp_create_rooms(&root, min_room);
    bsp_carve_rooms(&root, level.map.tiles, width);
    bsp_connect(&root, level.map.tiles, width);

    // Collect rooms for spawning
    std::vector<BSPNode*> rooms;
    bsp_collect_rooms(&root, rooms);

    if (rooms.empty()) {
        // Fallback: open area
        for (int y = 2; y < height - 2; ++y)
            for (int x = 2; x < width - 2; ++x)
                level.map.tiles[y * width + x] = TileType::Floor;
        level.player_spawn = {3, 3};
        level.map.tiles[(height - 3) * width + (width - 3)] = TileType::Extraction;
        bsp_free(root.left); bsp_free(root.right);
        return level;
    }

    // Player spawn in first room
    level.player_spawn = {rooms[0]->room_x + rooms[0]->room_w / 2,
                          rooms[0]->room_y + rooms[0]->room_h / 2};

    // Extraction in last room
    auto* last = rooms.back();
    int ex = last->room_x + last->room_w / 2;
    int ey = last->room_y + last->room_h / 2;
    level.map.tiles[ey * width + ex] = TileType::Extraction;

    // Sprinkle hazards
    for (auto* room : rooms) {
        if (std::rand() % 4 == 0) {
            int hx = room->room_x + std::rand() % room->room_w;
            int hy = room->room_y + std::rand() % room->room_h;
            if (level.map.tiles[hy * width + hx] == TileType::Floor)
                level.map.tiles[hy * width + hx] = TileType::HazardElectric;
        }
        // Cover objects
        if (std::rand() % 3 == 0) {
            int cx = room->room_x + std::rand() % room->room_w;
            int cy = room->room_y + std::rand() % room->room_h;
            if (level.map.tiles[cy * width + cx] == TileType::Floor)
                level.map.tiles[cy * width + cx] = TileType::CoverLow;
        }
        // Terminals
        if (std::rand() % 5 == 0) {
            int tx = room->room_x;
            int ty = room->room_y + room->room_h / 2;
            if (tx > 0 && level.map.tiles[ty * width + tx] == TileType::Floor)
                level.map.tiles[ty * width + tx] = TileType::Terminal;
        }
    }

    // Spawn enemies based on difficulty
    int enemy_count = 2 + difficulty;  // Less enemies, especially early on
    rpg::EnemyType enemy_pool[] = {
        rpg::EnemyType::SentinelDrone, rpg::EnemyType::GangBanger,
        rpg::EnemyType::CorpSoldier, rpg::EnemyType::CorpElite,
        rpg::EnemyType::CyberPsycho, rpg::EnemyType::BountyHunter,
        rpg::EnemyType::TurretBot, rpg::EnemyType::Netrunner,
    };
    int pool_max = std::min(3 + difficulty, 8);

    for (int i = 0; i < enemy_count && rooms.size() > 1; ++i) {
        auto* room = rooms[1 + std::rand() % (rooms.size() - 1)];
        int ex2 = room->room_x + 1 + std::rand() % std::max(1, room->room_w - 2);
        int ey2 = room->room_y + 1 + std::rand() % std::max(1, room->room_h - 2);
        auto etype = enemy_pool[std::rand() % pool_max];
        const auto& arch = rpg::enemy_archetype(etype);
        level.enemies.push_back({
            .type = etype,
            .position = {ex2, ey2},
            .current_hp = arch.hp,
            .attack_cooldown = 0,
            .alive = true,
            .alert = false,
        });
    }

    // Spawn pickups
    const char* stim_names[] = {"Stim-Pack", "NanoPatch", "BioGel", "Trauma-Kit"};
    const char* wpn_names[] = {};
    for (size_t i = 1; i < rooms.size() && i < rooms.size() - 1; ++i) {
        if (std::rand() % 2 == 0) {
            auto* room = rooms[i];
            int px = room->room_x + room->room_w / 2;
            int py = room->room_y + room->room_h / 2;

            if (std::rand() % 3 == 0) {
                // Weapon pickup
                rpg::WeaponId wids[] = {
                    rpg::WeaponId::LightSMG, rpg::WeaponId::AssaultRifle,
                    rpg::WeaponId::HeavyPistol, rpg::WeaponId::Monokatana,
                    rpg::WeaponId::CombatShotgun, rpg::WeaponId::SniperRifle,
                };
                auto wid = wids[std::rand() % 6];
                level.pickups.push_back({
                    .type = PickupType::Weapon,
                    .name = std::string(rpg::weapon_data(wid).name),
                    .description = "Arme recuperee.",
                    .position = {px, py},
                    .collected = false,
                    .weapon_id = wid,
                });
            } else if (std::rand() % 3 == 0) {
                // Cyberware pickup
                rpg::CyberwareId cids[] = {
                    rpg::CyberwareId::KerenzikovBooster,
                    rpg::CyberwareId::CybereEyes,
                    rpg::CyberwareId::SubdermalArmor,
                    rpg::CyberwareId::NanoRegen,
                    rpg::CyberwareId::CyberArm,
                };
                auto cid = cids[std::rand() % 5];
                const auto& cdata = rpg::cyberware_data(cid);
                level.pickups.push_back({
                    .type = PickupType::Cyberware,
                    .name = std::string(cdata.name),
                    .description = std::string(cdata.description),
                    .position = {px, py},
                    .collected = false,
                    .cyberware_id = cid,
                });
            } else if (std::rand() % 2 == 0) {
                // Credits
                int amount = 50 + std::rand() % (100 * difficulty + 1);
                level.pickups.push_back({
                    .type = PickupType::Credits,
                    .name = std::to_string(amount) + " eb",
                    .description = "Eurodollars.",
                    .position = {px, py},
                    .collected = false,
                    .amount = amount,
                });
            } else {
                // Health stim
                level.pickups.push_back({
                    .type = PickupType::HealthStim,
                    .name = stim_names[std::rand() % 4],
                    .description = "Restaure 20 HP.",
                    .position = {px, py},
                    .collected = false,
                    .amount = 15 + std::rand() % 16,
                });
            }
        }
    }

    // Ammo pickups
    for (size_t i = 1; i < rooms.size(); ++i) {
        if (std::rand() % 3 == 0) {
            auto* room = rooms[i];
            int px = room->room_x + 1;
            int py = room->room_y + 1;
            level.pickups.push_back({
                .type = PickupType::Ammo,
                .name = "Ammo Box",
                .description = "+15 munitions.",
                .position = {px, py},
                .collected = false,
                .amount = 15,
            });
        }
    }

    bsp_free(root.left);
    bsp_free(root.right);
    return level;
}

}  // namespace cp2027::game
