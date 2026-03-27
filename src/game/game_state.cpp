#include "cp2027/game/game_state.hpp"
#include "cp2027/game/level_loader.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace cp2027::game {

// ============================================================================
// FOG OF WAR
// ============================================================================

void FogOfWar::init(int w, int h) {
    width = w;
    height = h;
    visibility.assign(w * h, 0);
}

void FogOfWar::update(TileCoord player_pos, int sight_range, const MapData& map) {
    // Downgrade all visible to explored
    for (auto& v : visibility)
        if (v == 2) v = 1;

    // Simple raycasting FOV from player position
    for (int angle = 0; angle < 360; angle += 2) {
        float rad = angle * 3.14159f / 180.0f;
        float dx = std::cos(rad);
        float dy = std::sin(rad);
        float fx = player_pos.x + 0.5f;
        float fy = player_pos.y + 0.5f;

        for (int step = 0; step <= sight_range; ++step) {
            int tx = static_cast<int>(fx);
            int ty = static_cast<int>(fy);
            if (tx < 0 || ty < 0 || tx >= width || ty >= height) break;

            visibility[ty * width + tx] = 2; // visible

            // Stop at walls
            if (map.tiles[ty * width + tx] == TileType::Wall) break;

            fx += dx;
            fy += dy;
        }
    }
}

uint8_t FogOfWar::at(int x, int y) const {
    if (x < 0 || y < 0 || x >= width || y >= height) return 0;
    return visibility[y * width + x];
}

// ============================================================================
// PLAYER HELPERS
// ============================================================================

void Player::recalculate_cyberware_bonuses() {
    int base_armor = armor_sp; // Keep base armor (kevlar etc)
    // Only count cyberware armor on top
    total_attack_bonus = 0;
    total_accuracy_bonus = 0;
    total_awareness_bonus = 0;

    for (const auto& cw : cyberware) {
        if (!cw.active) continue;
        const auto& data = rpg::cyberware_data(cw.id);
        armor_sp = base_armor + data.armor_sp;
        total_attack_bonus += data.attack_bonus;
        total_accuracy_bonus += data.accuracy_bonus;
        total_awareness_bonus += data.awareness_bonus;
        base_stats.add(rpg::Stat::BODY, data.body_bonus);
        base_stats.add(rpg::Stat::REF, data.ref_bonus);
        base_stats.add(rpg::Stat::MA, data.ma_bonus);
    }
}

// ============================================================================
// CONSTRUCTOR
// ============================================================================

GameState::GameState() = default;

// ============================================================================
// ROLE SELECTION
// ============================================================================

void GameState::enter_role_select() {
    phase_ = GamePhase::RoleSelect;
    pending_role_ = rpg::Role::Solo;
}

void GameState::select_role(rpg::Role role) {
    pending_role_ = role;
}

void GameState::cycle_role(int direction) {
    int r = static_cast<int>(pending_role_) + direction;
    if (r < 0) r = static_cast<int>(rpg::Role::COUNT) - 1;
    if (r >= static_cast<int>(rpg::Role::COUNT)) r = 0;
    pending_role_ = static_cast<rpg::Role>(r);
}

// ============================================================================
// GAME START / LEVEL LOADING
// ============================================================================

void GameState::start_game() {
    current_level_ = 1;

    player_.codename = "Ghostline";
    player_.role = pending_role_;
    const auto& rinfo = rpg::role_info(pending_role_);

    player_.base_stats = rpg::generate_stats_for_role(pending_role_);
    player_.derived = rpg::calculate_derived(player_.base_stats);
    player_.derived.max_hp += rinfo.hp_bonus;
    player_.derived.current_hp = player_.derived.max_hp;

    switch (pending_role_) {
        case rpg::Role::Solo:
            player_.primary_weapon = rpg::WeaponId::Monokatana;
            player_.secondary_weapon = rpg::WeaponId::HeavyPistol;
            break;
        case rpg::Role::Netrunner:
            player_.primary_weapon = rpg::WeaponId::LightPistol;
            player_.secondary_weapon = rpg::WeaponId::Knife;
            break;
        case rpg::Role::Techie:
            player_.primary_weapon = rpg::WeaponId::MediumSMG;
            player_.secondary_weapon = rpg::WeaponId::StunBaton;
            break;
        case rpg::Role::Fixer:
            player_.primary_weapon = rpg::WeaponId::HeavyPistol;
            player_.secondary_weapon = rpg::WeaponId::Knife;
            break;
        case rpg::Role::Nomad:
            player_.primary_weapon = rpg::WeaponId::AssaultRifle;
            player_.secondary_weapon = rpg::WeaponId::Monoblade;
            break;
        case rpg::Role::MedTech:
            player_.primary_weapon = rpg::WeaponId::LightPistol;
            player_.secondary_weapon = rpg::WeaponId::StunBaton;
            break;
        default:
            player_.primary_weapon = rpg::WeaponId::Monoblade;
            player_.secondary_weapon = rpg::WeaponId::HeavyPistol;
            break;
    }

    const auto& pw = rpg::weapon_data(player_.primary_weapon);
    const auto& sw = rpg::weapon_data(player_.secondary_weapon);
    player_.ammo_primary = pw.mag_size > 0 ? pw.mag_size * 3 : 0;
    player_.ammo_secondary = sw.mag_size > 0 ? sw.mag_size * 3 : 0;
    player_.using_primary = true;
    player_.credits = 500;
    player_.xp = 0;
    player_.level = 1;
    player_.kills = 0;
    player_.cyberware.clear();
    player_.armor_sp = 6;
    player_.recalculate_cyberware_bonuses();

    load_level(1);
    phase_ = GamePhase::Running;
}

void GameState::load_level(int level) {
    enemies_.clear();
    pickups_.clear();
    particles_.clear();
    projectiles_.clear();
    tick_count_ = 0;
    screen_shake_ = 0;
    current_level_ = level;
    last_event_ = level == 1 ? "Breach the sector." : "Deeper into the grid. Stay sharp.";

    if (level <= 2) {
        const std::string map_name = (level == 1) ? "corp-district.txt" : "server-farm.txt";
        const std::string local_path = "assets/maps/" + map_name;
        try {
            auto loaded = load_level_from_file(local_path);
            map_ = loaded.map;
            player_.position = loaded.player_spawn;
            enemies_ = loaded.enemies;
            pickups_ = loaded.pickups;
            fog_.init(map_.width, map_.height);
            fog_.update(player_.position, 7, map_);
            return;
        } catch (...) {}
    }

    int map_w = 24 + level * 4;
    int map_h = 24 + level * 4;
    if (map_w > 50) map_w = 50;
    if (map_h > 50) map_h = 50;
    auto loaded = generate_procedural_level(map_w, map_h, level);
    map_ = loaded.map;
    player_.position = loaded.player_spawn;
    enemies_ = loaded.enemies;
    pickups_ = loaded.pickups;
    fog_.init(map_.width, map_.height);
    fog_.update(player_.position, 7, map_);
}

void GameState::next_level() {
    load_level(current_level_ + 1);
    phase_ = GamePhase::Running;
}

void GameState::restart() {
    load_level(current_level_);
    phase_ = GamePhase::Running;
}

bool GameState::has_next_level() const { return true; }

bool GameState::is_game_over() const {
    return phase_ == GamePhase::Victory || phase_ == GamePhase::Defeat;
}

std::string GameState::objective_text() const {
    if (phase_ == GamePhase::Victory)
        return "Extraction reached. Data secured.";
    int alive = 0;
    for (const auto& e : enemies_) if (e.alive) ++alive;
    if (alive == 0)
        return "All hostiles neutralized. Reach extraction.";
    return "Clear hostiles. Reach extraction point.";
}

// ============================================================================
// MOVEMENT
// ============================================================================

void GameState::move_player(int dx, int dy) {
    if (phase_ != GamePhase::Running) return;

    TileCoord next {player_.position.x + dx, player_.position.y + dy};
    if (!is_in_bounds(next)) return;
    if (tile_at(next) == TileType::Wall) return;

    player_.position = next;
    collect_pickup_at_player();

    // Update fog of war on move
    int sight = 7 + player_.total_awareness_bonus;
    fog_.update(player_.position, sight, map_);
}

// ============================================================================
// COMBAT
// ============================================================================

void GameState::player_attack() {
    if (phase_ != GamePhase::Running) return;

    auto weapon_id = player_.active_weapon();
    const auto& wpn = rpg::weapon_data(weapon_id);

    if (player_.attack_cooldown > 0) {
        last_event_ = std::string(wpn.name) + " recharging... ("
            + std::to_string(player_.attack_cooldown) + ")";
        return;
    }

    bool is_ranged = wpn.mag_size > 0;
    if (is_ranged && player_.active_ammo() <= 0) {
        last_event_ = "No ammo! Switch weapon [TAB] or find ammo.";
        return;
    }

    int best_dist = 999;
    Enemy* target = nullptr;
    for (auto& enemy : enemies_) {
        if (!enemy.alive) continue;
        int dist = manhattan(player_.position, enemy.position);
        if (dist <= wpn.range && dist < best_dist) {
            best_dist = dist;
            target = &enemy;
        }
    }

    if (!target) {
        last_event_ = "No target in range (" + std::to_string(wpn.range) + " tiles).";
        return;
    }

    rpg::AttackResult result;
    int player_ref = player_.base_stats.get(rpg::Stat::REF);
    int wound_pen = rpg::wound_penalty(player_.derived.wound_state);

    if (is_ranged) {
        player_.consume_ammo(1);
        // Spawn visible projectile
        spawn_projectile(player_.position, target->position, true, 255, 200, 50);
        result = rpg::resolve_ranged_attack(
            player_ref, 5 + player_.level, player_.total_accuracy_bonus,
            best_dist, wpn.range, weapon_id,
            target->archetype().armor_sp, rpg::calculate_btm(target->archetype().body),
            wound_pen);
    } else {
        result = rpg::resolve_melee_attack(
            player_ref, 5 + player_.level, player_.total_attack_bonus,
            target->archetype().ref, 3, weapon_id,
            target->archetype().armor_sp, rpg::calculate_btm(target->archetype().body),
            wound_pen);
    }

    player_.attack_cooldown = wpn.cooldown_ticks;

    if (!result.hit) {
        last_event_ = result.description;
        return;
    }

    target->current_hp -= result.final_damage;

    // Hit particles at target
    auto sc = grid_to_isometric(target->position, {56, 28});
    spawn_particles(static_cast<float>(sc.x), static_cast<float>(sc.y + 14), 8,
        result.critical ? 255 : 220, result.critical ? 200 : 55, 55);

    if (target->current_hp <= 0) {
        target->alive = false;
        player_.kills++;
        player_.xp += target->archetype().xp_reward;
        player_.credits += target->archetype().credit_reward;

        // Death explosion particles
        spawn_particles(static_cast<float>(sc.x), static_cast<float>(sc.y + 14), 15,
            255, 100, 30);

        last_event_ = "KILL! " + result.description
            + " [+" + std::to_string(target->archetype().xp_reward) + " XP]";

        int xp_needed = player_.level * 100;
        if (player_.xp >= xp_needed) {
            player_.level++;
            player_.derived.max_hp += 5;
            player_.derived.current_hp = std::min(
                static_cast<int16_t>(player_.derived.current_hp + 10),
                player_.derived.max_hp);
            last_event_ += " LEVEL UP! (" + std::to_string(player_.level) + ")";
        }
    } else {
        last_event_ = result.description + " [" + std::to_string(target->current_hp) + " HP left]";
    }
}

void GameState::switch_weapon() {
    player_.using_primary = !player_.using_primary;
    auto wid = player_.active_weapon();
    last_event_ = "Switched to: " + std::string(rpg::weapon_data(wid).name);
    if (rpg::weapon_data(wid).mag_size > 0)
        last_event_ += " [" + std::to_string(player_.active_ammo()) + " ammo]";
}

// ============================================================================
// PROJECTILES
// ============================================================================

void GameState::spawn_projectile(TileCoord from, TileCoord to, bool from_player,
                                  uint8_t r, uint8_t g, uint8_t b) {
    auto sc_from = grid_to_isometric(from, {56, 28});
    auto sc_to = grid_to_isometric(to, {56, 28});
    projectiles_.push_back({
        static_cast<float>(sc_from.x), static_cast<float>(sc_from.y + 14),
        static_cast<float>(sc_to.x), static_cast<float>(sc_to.y + 14),
        5.0f, 0, r, g, b, from_player, true
    });
}

void GameState::update_projectiles() {
    for (auto& proj : projectiles_) {
        if (!proj.alive) continue;
        float dx = proj.tx - proj.x;
        float dy = proj.ty - proj.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < proj.speed) {
            proj.alive = false;
            // Impact particles
            spawn_particles(proj.tx, proj.ty, 4, proj.r, proj.g, proj.b);
            continue;
        }
        proj.x += (dx / dist) * proj.speed;
        proj.y += (dy / dist) * proj.speed;
    }
    projectiles_.erase(
        std::remove_if(projectiles_.begin(), projectiles_.end(),
            [](const Projectile& p) { return !p.alive; }),
        projectiles_.end());
}

// ============================================================================
// TICK
// ============================================================================

void GameState::tick() {
    if (phase_ != GamePhase::Running) return;

    ++tick_count_;

    if (player_.attack_cooldown > 0) --player_.attack_cooldown;

    check_regen();
    collect_pickup_at_player();
    update_enemies();
    apply_tile_hazards();
    update_particles();
    update_projectiles();

    // Decay screen shake
    if (screen_shake_ > 0.1f)
        screen_shake_ *= 0.9f;
    else
        screen_shake_ = 0;

    // Victory
    if (tile_at(player_.position) == TileType::Extraction) {
        phase_ = GamePhase::Victory;
        last_event_ = "Extraction reached. Mission complete.";
    }

    // Defeat
    if (player_.derived.current_hp <= 0) {
        phase_ = GamePhase::Defeat;
        last_event_ = player_.codename + " flatlined. Mission failed.";
    }

    int damage_taken = player_.derived.max_hp - player_.derived.current_hp;
    player_.derived.wound_state = rpg::wound_state_from_damage(damage_taken, player_.derived.max_hp);
}

// ============================================================================
// ENEMY AI
// ============================================================================

void GameState::update_enemies() {
    for (auto& enemy : enemies_) {
        if (!enemy.alive) continue;

        if (enemy.attack_cooldown > 0)
            --enemy.attack_cooldown;

        // AI at 30Hz
        if (tick_count_ % 2 != 0) continue;

        int dist = manhattan(player_.position, enemy.position);
        const auto& arch = enemy.archetype();

        int detection_range = arch.detection_range + player_.total_awareness_bonus;
        if (dist <= detection_range) enemy.alert = true;
        if (!enemy.alert) continue;

        if (enemy.attack_cooldown > 0) continue;

        int wpn_range = rpg::weapon_data(arch.weapon).range;
        if (dist <= wpn_range && dist > 0) {
            rpg::AttackResult result;
            bool ranged = rpg::weapon_data(arch.weapon).mag_size > 0;

            if (ranged) {
                // Spawn visible enemy projectile
                spawn_projectile(enemy.position, player_.position, false, 255, 60, 30);
                result = rpg::resolve_ranged_attack(
                    arch.ref, arch.combat_skill, 0,
                    dist, wpn_range, arch.weapon,
                    player_.armor_sp, player_.derived.btm);
            } else {
                result = rpg::resolve_melee_attack(
                    arch.ref, arch.combat_skill, 0,
                    player_.base_stats.get(rpg::Stat::REF), 3 + player_.level,
                    arch.weapon,
                    player_.armor_sp, player_.derived.btm);
            }

            enemy.attack_cooldown = rpg::weapon_data(arch.weapon).cooldown_ticks * 8;

            if (result.hit) {
                int capped = std::min(result.final_damage, 8);
                player_.derived.current_hp -= capped;
                if (player_.derived.current_hp < 0) player_.derived.current_hp = 0;

                // Screen shake on hit!
                screen_shake_ = 6.0f + capped;

                auto sc = grid_to_isometric(player_.position, {56, 28});
                spawn_particles(static_cast<float>(sc.x), static_cast<float>(sc.y + 14),
                    5, 220, 55, 55);

                last_event_ = std::string(arch.name) + ": " + result.description;
            }
            continue;
        }

        // Chase (every 4 ticks)
        if (dist <= arch.aggro_range && (tick_count_ % 4 == 0)) {
            int dx = player_.position.x - enemy.position.x;
            int dy = player_.position.y - enemy.position.y;
            TileCoord next = enemy.position;

            if (std::abs(dx) >= std::abs(dy))
                next.x += (dx > 0) ? 1 : -1;
            else
                next.y += (dy > 0) ? 1 : -1;

            if (is_in_bounds(next) && tile_at(next) != TileType::Wall
                && next != player_.position) {
                bool blocked = false;
                for (const auto& other : enemies_)
                    if (&other != &enemy && other.alive && other.position == next)
                        { blocked = true; break; }
                if (!blocked) enemy.position = next;
            }
        }
    }
}

// ============================================================================
// PICKUPS
// ============================================================================

void GameState::collect_pickup_at_player() {
    for (auto& pickup : pickups_) {
        if (pickup.collected || pickup.position != player_.position) continue;
        pickup.collected = true;

        switch (pickup.type) {
            case PickupType::HealthStim:
                player_.derived.current_hp = std::min(
                    static_cast<int16_t>(player_.derived.current_hp + pickup.amount),
                    player_.derived.max_hp);
                last_event_ = "Used " + pickup.name + " [+" + std::to_string(pickup.amount) + " HP]";
                break;
            case PickupType::Credits:
                player_.credits += pickup.amount;
                last_event_ = "Picked up " + std::to_string(pickup.amount) + " eb";
                break;
            case PickupType::Ammo:
                player_.ammo_primary += pickup.amount;
                player_.ammo_secondary += pickup.amount;
                last_event_ = "Ammo acquired [+" + std::to_string(pickup.amount) + "]";
                break;
            case PickupType::Weapon: {
                player_.secondary_weapon = pickup.weapon_id;
                const auto& wd = rpg::weapon_data(pickup.weapon_id);
                player_.ammo_secondary = wd.mag_size > 0 ? wd.mag_size * 2 : 0;
                last_event_ = "Acquired: " + pickup.name + " [set as secondary]";
                break;
            }
            case PickupType::Cyberware: {
                const auto& cdata = rpg::cyberware_data(pickup.cyberware_id);
                player_.cyberware.push_back({pickup.cyberware_id, true});
                player_.derived.humanity -= cdata.humanity_cost;
                if (player_.derived.humanity < 0) player_.derived.humanity = 0;
                player_.recalculate_cyberware_bonuses();
                player_.derived.max_hp = rpg::calculate_derived(player_.base_stats).max_hp
                    + rpg::role_info(player_.role).hp_bonus;
                last_event_ = "CYBERWARE: " + pickup.name
                    + " [-" + std::to_string(cdata.humanity_cost) + " humanity]";
                break;
            }
        }

        auto sc = grid_to_isometric(pickup.position, {56, 28});
        spawn_particles(static_cast<float>(sc.x), static_cast<float>(sc.y + 14), 6, 255, 200, 0);
        return;
    }
}

// ============================================================================
// PARTICLES
// ============================================================================

void GameState::spawn_particles(float x, float y, int count,
                                 uint8_t r, uint8_t g, uint8_t b) {
    for (int i = 0; i < count; ++i) {
        float vx = (std::rand() % 100 - 50) / 25.0f;
        float vy = (std::rand() % 100 - 70) / 25.0f;
        particles_.push_back({x, y, vx, vy, 20 + std::rand() % 15, 0, r, g, b});
    }
}

void GameState::update_particles() {
    for (auto& p : particles_) {
        p.x += p.vx;
        p.y += p.vy;
        p.vy += 0.1f;
        p.age++;
    }
    particles_.erase(
        std::remove_if(particles_.begin(), particles_.end(),
            [](const Particle& p) { return p.age >= p.lifetime; }),
        particles_.end());
}

// ============================================================================
// TILE HAZARDS
// ============================================================================

void GameState::apply_tile_hazards() {
    if (tick_count_ % 30 != 0) return;
    auto t = tile_at(player_.position);
    if (t == TileType::HazardElectric) {
        int dmg = 2 + std::rand() % 4;
        player_.derived.current_hp -= dmg;
        if (player_.derived.current_hp < 0) player_.derived.current_hp = 0;
        last_event_ = "ELECTRIC HAZARD! -" + std::to_string(dmg) + " HP";
        screen_shake_ = 4.0f;
        auto sc = grid_to_isometric(player_.position, {56, 28});
        spawn_particles(static_cast<float>(sc.x), static_cast<float>(sc.y + 14), 4, 80, 180, 255);
    }
}

// ============================================================================
// REGEN
// ============================================================================

void GameState::check_regen() {
    if (tick_count_ % 60 != 0) return;
    for (const auto& cw : player_.cyberware) {
        if (!cw.active) continue;
        const auto& data = rpg::cyberware_data(cw.id);
        if (data.grants_regen && player_.derived.current_hp < player_.derived.max_hp) {
            player_.derived.current_hp = std::min(
                static_cast<int16_t>(player_.derived.current_hp + data.regen_per_tick),
                player_.derived.max_hp);
        }
    }
}

// ============================================================================
// HELPERS
// ============================================================================

TileType GameState::tile_at(TileCoord coord) const {
    return map_.tiles[tile_index(coord)];
}

bool GameState::is_in_bounds(TileCoord coord) const {
    return coord.x >= 0 && coord.y >= 0 && coord.x < map_.width && coord.y < map_.height;
}

std::size_t GameState::tile_index(TileCoord coord) const {
    return static_cast<std::size_t>(coord.y * map_.width + coord.x);
}

}  // namespace cp2027::game
