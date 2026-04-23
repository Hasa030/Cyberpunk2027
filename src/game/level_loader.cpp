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

LoadedLevel generate_procedural_level(int width, int height, int difficulty,
                                      LevelTheme theme, bool is_boss) {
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

    // Place doors at corridor/room transitions (scan for floor tiles adjacent to walls)
    for (int y = 2; y < height - 2; ++y) {
        for (int x = 2; x < width - 2; ++x) {
            if (level.map.tiles[y * width + x] != TileType::Floor) continue;
            // Check if this is a narrow passage (walls on 2 opposite sides, floor on other 2)
            bool wall_ns = (level.map.tiles[(y-1) * width + x] == TileType::Wall &&
                           level.map.tiles[(y+1) * width + x] == TileType::Wall);
            bool floor_ew = (level.map.tiles[y * width + (x-1)] == TileType::Floor &&
                            level.map.tiles[y * width + (x+1)] == TileType::Floor);
            bool wall_ew = (level.map.tiles[y * width + (x-1)] == TileType::Wall &&
                           level.map.tiles[y * width + (x+1)] == TileType::Wall);
            bool floor_ns = (level.map.tiles[(y-1) * width + x] == TileType::Floor &&
                            level.map.tiles[(y+1) * width + x] == TileType::Floor);

            if ((wall_ns && floor_ew) || (wall_ew && floor_ns)) {
                if (std::rand() % 3 == 0)  // 33% chance of door at chokepoint
                    level.map.tiles[y * width + x] = TileType::Door;
            }
        }
    }

    // Sprinkle room features
    for (auto* room : rooms) {
        // Hazards
        if (std::rand() % 3 == 0) {
            int count = 1 + std::rand() % 3;
            for (int i = 0; i < count; ++i) {
                int hx = room->room_x + std::rand() % room->room_w;
                int hy = room->room_y + std::rand() % room->room_h;
                if (level.map.tiles[hy * width + hx] == TileType::Floor)
                    level.map.tiles[hy * width + hx] = TileType::HazardElectric;
            }
        }
        // Cover objects (multiple per room)
        if (std::rand() % 2 == 0) {
            int count = 1 + std::rand() % 3;
            for (int i = 0; i < count; ++i) {
                int cx = room->room_x + std::rand() % room->room_w;
                int cy = room->room_y + std::rand() % room->room_h;
                if (level.map.tiles[cy * width + cx] == TileType::Floor)
                    level.map.tiles[cy * width + cx] =
                        (std::rand() % 3 == 0) ? TileType::CoverHigh : TileType::CoverLow;
            }
        }
        // Terminals (against walls)
        if (std::rand() % 3 == 0) {
            int tx = room->room_x;
            int ty = room->room_y + room->room_h / 2;
            if (tx > 0 && level.map.tiles[ty * width + tx] == TileType::Floor)
                level.map.tiles[ty * width + tx] = TileType::Terminal;
        }
        // Vents (shortcuts between rooms)
        if (std::rand() % 5 == 0) {
            int vx = room->room_x + room->room_w - 1;
            int vy = room->room_y + std::rand() % room->room_h;
            if (vx < width - 1 && level.map.tiles[vy * width + vx] == TileType::Floor)
                level.map.tiles[vy * width + vx] = TileType::Vent;
        }
    }

    // Spawn enemies — proportional zone-based formula
    // zone_lv 0-9 progression within each zone
    int zone_idx = (difficulty - 1) / 10;
    int zone_lv  = (difficulty - 1) % 10;
    bool is_zone_boss  = (difficulty % 10 == 0) && (difficulty != 100);
    bool is_final_boss_lv = (difficulty == 100);

    // Base count grows 1 per zone; late zone_levels add 1 extra
    int enemy_count = 3 + zone_idx + (zone_lv >= 6 ? 1 : 0)
                    + (is_boss ? 1 : 0)
                    + (is_zone_boss ? 1 : 0)
                    + (is_final_boss_lv ? 3 : 0);
    if (enemy_count > 12) enemy_count = 12;

    rpg::EnemyType themed_pool[4];
    switch (theme) {
        case LevelTheme::Street:
            themed_pool[0] = rpg::EnemyType::GangBanger;
            themed_pool[1] = rpg::EnemyType::GangBanger;
            themed_pool[2] = rpg::EnemyType::SentinelDrone;
            themed_pool[3] = rpg::EnemyType::CyberPsycho;
            break;
        case LevelTheme::Slums:
            themed_pool[0] = rpg::EnemyType::GangBanger;
            themed_pool[1] = rpg::EnemyType::SentinelDrone;
            themed_pool[2] = rpg::EnemyType::CyberPsycho;
            themed_pool[3] = rpg::EnemyType::Netrunner;
            break;
        case LevelTheme::CorpLobby:
            themed_pool[0] = rpg::EnemyType::CorpSoldier;
            themed_pool[1] = rpg::EnemyType::CorpSoldier;
            themed_pool[2] = rpg::EnemyType::SentinelDrone;
            themed_pool[3] = rpg::EnemyType::Netrunner;
            break;
        case LevelTheme::CorpOffice:
            themed_pool[0] = rpg::EnemyType::CorpSoldier;
            themed_pool[1] = rpg::EnemyType::CorpElite;
            themed_pool[2] = rpg::EnemyType::Netrunner;
            themed_pool[3] = rpg::EnemyType::BountyHunter;
            break;
        case LevelTheme::ServerFarm:
            themed_pool[0] = rpg::EnemyType::TurretBot;
            themed_pool[1] = rpg::EnemyType::TurretBot;
            themed_pool[2] = rpg::EnemyType::Netrunner;
            themed_pool[3] = rpg::EnemyType::CorpSoldier;
            break;
        case LevelTheme::Sewer:
            themed_pool[0] = rpg::EnemyType::GangBanger;
            themed_pool[1] = rpg::EnemyType::CyberPsycho;
            themed_pool[2] = rpg::EnemyType::SentinelDrone;
            themed_pool[3] = rpg::EnemyType::TurretBot;
            break;
        case LevelTheme::Military:
            themed_pool[0] = rpg::EnemyType::CorpElite;
            themed_pool[1] = rpg::EnemyType::CorpElite;
            themed_pool[2] = rpg::EnemyType::BountyHunter;
            themed_pool[3] = rpg::EnemyType::TurretBot;
            break;
        case LevelTheme::BioLab:
            themed_pool[0] = rpg::EnemyType::CyberPsycho;
            themed_pool[1] = rpg::EnemyType::CyberPsycho;
            themed_pool[2] = rpg::EnemyType::Netrunner;
            themed_pool[3] = rpg::EnemyType::CorpElite;
            break;
        case LevelTheme::DeepGrid:
            themed_pool[0] = rpg::EnemyType::BountyHunter;
            themed_pool[1] = rpg::EnemyType::CorpElite;
            themed_pool[2] = rpg::EnemyType::CyberPsycho;
            themed_pool[3] = rpg::EnemyType::Netrunner;
            break;
        case LevelTheme::Core:
        default:
            themed_pool[0] = rpg::EnemyType::CorpElite;
            themed_pool[1] = rpg::EnemyType::CorpElite;
            themed_pool[2] = rpg::EnemyType::BountyHunter;
            themed_pool[3] = rpg::EnemyType::CyberPsycho;
            break;
    }

    // Skip the last room if it's a boss level (reserved for boss)
    int spawn_rooms_max = static_cast<int>(rooms.size()) - 1;
    if (is_boss && spawn_rooms_max > 1) --spawn_rooms_max;

    for (int i = 0; i < enemy_count && spawn_rooms_max > 0; ++i) {
        auto* room = rooms[1 + std::rand() % spawn_rooms_max];
        int ex2 = room->room_x + 1 + std::rand() % std::max(1, room->room_w - 2);
        int ey2 = room->room_y + 1 + std::rand() % std::max(1, room->room_h - 2);
        auto etype = themed_pool[std::rand() % 4];
        const auto& arch = rpg::enemy_archetype(etype);
        int scaled_hp = static_cast<int>(arch.hp * (1.0f + zone_idx * 0.40f + zone_lv * 0.05f));
        level.enemies.push_back({
            .type = etype,
            .position = {ex2, ey2},
            .current_hp = scaled_hp,
            .attack_cooldown = 0,
            .alive = true,
            .alert = false,
            .is_boss = false,
        });
    }

    // Boss room: last room — HP tier depends on boss type
    if (is_boss && rooms.size() >= 2) {
        auto* boss_room = rooms.back();
        int bx = boss_room->room_x + boss_room->room_w / 2;
        int by = boss_room->room_y + boss_room->room_h / 2;

        // Boss type varies per zone
        rpg::EnemyType boss_type;
        switch (theme) {
            case LevelTheme::CorpLobby:
            case LevelTheme::CorpOffice: boss_type = rpg::EnemyType::CorpElite;     break;
            case LevelTheme::Military:
            case LevelTheme::DeepGrid:
            case LevelTheme::Core:       boss_type = rpg::EnemyType::BountyHunter;  break;
            case LevelTheme::ServerFarm:
            case LevelTheme::Sewer:      boss_type = rpg::EnemyType::TurretBot;     break;
            default:                     boss_type = rpg::EnemyType::CyberPsycho;   break;
        }
        const auto& barch = rpg::enemy_archetype(boss_type);

        int boss_hp;
        if (is_final_boss_lv) {
            // Level 100 — unkillable wall of HP
            boss_hp = static_cast<int>(barch.hp * 30.0f);
        } else if (is_zone_boss) {
            // Zone boss (lvl 10,20,...90): scales steeply per zone
            boss_hp = static_cast<int>(barch.hp * (5.0f + zone_idx * 1.5f));
        } else {
            // Mini-boss (lvl 5,15,...95): moderate per-zone scaling
            boss_hp = static_cast<int>(barch.hp * (2.5f + zone_idx * 0.5f));
        }

        level.enemies.push_back({
            .type = boss_type,
            .position = {bx, by},
            .current_hp = boss_hp,
            .attack_cooldown = 0,
            .alive = true,
            .alert = true,
            .is_boss = true,
            .max_hp_at_spawn = boss_hp,
        });

        // Zone bosses get 2 alert guards flanking them
        if ((is_zone_boss || is_final_boss_lv) && boss_room->room_w >= 4) {
            auto guard_type = themed_pool[0];
            const auto& garch = rpg::enemy_archetype(guard_type);
            int guard_hp = static_cast<int>(garch.hp * (1.5f + zone_idx * 0.3f));
            for (int g = -1; g <= 1; g += 2) {
                int gx = bx + g * 2;
                int gy = by;
                if (gx >= 0 && gx < width && level.map.tiles[gy * width + gx] == TileType::Floor) {
                    level.enemies.push_back({
                        .type = guard_type,
                        .position = {gx, gy},
                        .current_hp = guard_hp,
                        .attack_cooldown = 0,
                        .alive = true,
                        .alert = true,
                        .is_boss = false,
                    });
                }
            }
        }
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
