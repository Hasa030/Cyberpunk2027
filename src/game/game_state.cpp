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
    // Always start from pristine (pre-cyberware) values to prevent stacking
    base_stats = pristine_stats;
    armor_sp   = base_armor_sp;
    total_attack_bonus    = 0;
    total_accuracy_bonus  = 0;
    total_awareness_bonus = 0;

    for (const auto& cw : cyberware) {
        if (!cw.active) continue;
        const auto& data = rpg::cyberware_data(cw.id);
        armor_sp += data.armor_sp;   // accumulate all cyberware armor
        total_attack_bonus    += data.attack_bonus;
        total_accuracy_bonus  += data.accuracy_bonus;
        total_awareness_bonus += data.awareness_bonus;
        base_stats.add(rpg::Stat::BODY, data.body_bonus);
        base_stats.add(rpg::Stat::REF,  data.ref_bonus);
        base_stats.add(rpg::Stat::MA,   data.ma_bonus);
    }
}

// ============================================================================
// CONSTRUCTOR
// ============================================================================

GameState::GameState() {
    meta_.load();
}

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

static void apply_perk_to_player(Player& player, const Perk& p) {
    switch (p.effect) {
        case PerkEffect::MaxHP:
            player.derived.max_hp += static_cast<int16_t>(p.value);
            player.derived.current_hp = std::min(
                static_cast<int16_t>(player.derived.current_hp + p.value / 2),
                player.derived.max_hp);
            break;
        case PerkEffect::Armor:
            player.base_armor_sp += p.value;
            player.armor_sp += p.value;
            break;
        case PerkEffect::AttackBonus:    player.total_attack_bonus += p.value;    break;
        case PerkEffect::AccuracyBonus:  player.total_accuracy_bonus += p.value;  break;
        case PerkEffect::RegenPerTick:   player.regen_per_tick += p.value;        break;
        case PerkEffect::AmmoCapacity:
            player.ammo_primary  += p.value;
            player.ammo_secondary += p.value;
            break;
        case PerkEffect::XpMultiplier:   player.xp_multiplier *= p.value;        break;
    }
}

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
    active_perks_.clear();
    player_.regen_per_tick = 0;
    player_.xp_multiplier = 1;
    player_.total_attack_bonus = 0;
    player_.total_accuracy_bonus = 0;
    player_.kills = 0;
    player_.cyberware.clear();
    player_.armor_sp     = 6;
    player_.base_armor_sp = 6;
    player_.pristine_stats = player_.base_stats;  // snapshot before any cyberware
    player_.recalculate_cyberware_bonuses();

    // ── Meta-progression bonuses ──────────────────────────────────────────
    int bhp = meta_.total_bonus_hp();
    if (bhp > 0) {
        player_.derived.max_hp += static_cast<int16_t>(bhp);
        player_.derived.current_hp = player_.derived.max_hp;
    }
    int barm = meta_.total_bonus_armor();
    if (barm > 0) {
        player_.base_armor_sp += barm;
        player_.armor_sp      += barm;
    }
    // Free starting perk (NEURAL CACHE)
    if (meta_.has_free_perk()) {
        int idx = std::rand() % PERK_POOL_SIZE;
        active_perks_.push_back(PERK_POOL[idx]);
        apply_perk_to_player(player_, PERK_POOL[idx]);
    }
    // Free cyberware (CHROME VEINS / ALPHA LOADOUT)
    if (meta_.has_free_cyberware()) {
        player_.cyberware.push_back({rpg::CyberwareId::NanoRegen, true});
        player_.recalculate_cyberware_bonuses();
    }
    // Alpha loadout: upgrade primary to Assault Rifle
    if (meta_.has_alpha_loadout()) {
        player_.primary_weapon = rpg::WeaponId::AssaultRifle;
        const auto& pw2 = rpg::weapon_data(player_.primary_weapon);
        player_.ammo_primary = pw2.mag_size * 4;
    }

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
    current_level_theme_ = theme_for_level(level);
    zone_intro_timer_ = 180;  // ~3 seconds at 60fps

    const bool boss = is_boss_level(level);
    switch (current_level_theme_) {
        case LevelTheme::Street:
            last_event_ = level == 1 ? "Breach the sector." : "Back on the streets. Watch for gangs.";
            break;
        case LevelTheme::Slums:
            last_event_ = "Lower districts. Desperate people, deadly corners.";
            break;
        case LevelTheme::CorpLobby:
            last_event_ = "Corporate perimeter. Expect organized resistance.";
            break;
        case LevelTheme::CorpOffice:
            last_event_ = "Upper floors. Elite security. No mercy.";
            break;
        case LevelTheme::ServerFarm:
            last_event_ = "Server farm ahead. Automated defenses.";
            break;
        case LevelTheme::Sewer:
            last_event_ = "Underground tunnels. Visibility limited.";
            break;
        case LevelTheme::Military:
            last_event_ = "Military compound. Heavy armor, heavier firepower.";
            break;
        case LevelTheme::BioLab:
            last_event_ = "Bio-research facility. Experiments gone wrong.";
            break;
        case LevelTheme::DeepGrid:
            last_event_ = "Deep in the grid. No extraction. Push forward.";
            break;
        case LevelTheme::Core:
            last_event_ = "Corporate command core. Final op. End this.";
            break;
    }
    if (boss) last_event_ += " BOSS INCOMING.";

    // Map grows across zones; within a zone each level adds 2 tiles
    // zone 0 starts at 24×24, zone 9 level 10 peaks at ~80×80
    int zone     = (level - 1) / 10;
    int zone_lv  = (level - 1) % 10;
    int map_w    = 24 + zone * 5 + zone_lv * 2;
    int map_h    = map_w;
    if (map_w > 80) map_w = 80;
    if (map_h > 80) map_h = 80;
    auto loaded = generate_procedural_level(map_w, map_h, level, current_level_theme_, boss);
    map_ = loaded.map;
    player_.position = loaded.player_spawn;
    enemies_ = loaded.enemies;
    pickups_ = loaded.pickups;
    fog_.init(map_.width, map_.height);
    fog_.update(player_.position, 7, map_);

    // Level 100: start the OMEGA DIRECTIVE purge countdown (10 seconds)
    purge_countdown_ = (level == 100) ? 600 : 0;
    if (level == 100)
        last_event_ = "OMEGA DIRECTIVE ACTIVE — PURGE NEURALE EN 10 SECONDES.";
}


// ============================================================================
// PERK SYSTEM
// ============================================================================

static void offer_perks_impl(game::Perk out[3]) {
    // Pick 3 distinct perks from the pool
    int indices[3] = {-1, -1, -1};
    int tries = 0;
    for (int i = 0; i < 3 && tries < 100; ++tries) {
        int r = std::rand() % game::PERK_POOL_SIZE;
        bool dup = false;
        for (int j = 0; j < i; ++j) if (indices[j] == r) { dup = true; break; }
        if (!dup) { indices[i++] = r; }
    }
    for (int i = 0; i < 3; ++i)
        out[i] = game::PERK_POOL[indices[i] >= 0 ? indices[i] : i];
}

void GameState::select_perk(int index) {
    if (index < 0 || index > 2) return;
    const Perk& p = offered_perks_[index];
    active_perks_.push_back(p);
    apply_perk_to_player(player_, p);

    // PERK OVERDRIVE meta-unlock: auto-apply a random bonus perk
    if (meta_.has_perk_overdrive()) {
        int tries = 0, bonus_idx = std::rand() % PERK_POOL_SIZE;
        while (PERK_POOL[bonus_idx].name == p.name && ++tries < 10)
            bonus_idx = std::rand() % PERK_POOL_SIZE;
        const Perk& bp = PERK_POOL[bonus_idx];
        active_perks_.push_back(bp);
        apply_perk_to_player(player_, bp);
        last_event_ = std::string("OVERDRIVE: ") + p.name + " + " + bp.name;
    } else {
        last_event_ = std::string("Perk actif : ") + p.name;
    }
    next_level();
}

void GameState::next_level() {
    load_level(current_level_ + 1);
    phase_ = GamePhase::Running;
}

void GameState::restart() {
    pending_role_ = player_.role;
    start_game();
}

void GameState::go_to_run_summary() {
    bool victory = (phase_ == GamePhase::Victory);
    last_run_rep_ = meta_.compute_rep(current_level_, player_.kills, victory);
    meta_.record_run(current_level_, player_.kills, victory);
    phase_ = GamePhase::RunSummary;
}

void GameState::enter_meta_screen() {
    phase_ = GamePhase::MetaScreen;
}

bool GameState::buy_meta_unlock(int id) {
    return meta_.purchase(id);
}

void GameState::enter_run_summary() {
    phase_ = GamePhase::RunSummary;
}

void GameState::pause() {
    if (phase_ == GamePhase::Running || phase_ == GamePhase::Combat)
        phase_ = GamePhase::Paused;
}

void GameState::resume() {
    if (phase_ == GamePhase::Paused)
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

    // Update facing direction (8 directions: 0=S, 1=SE, 2=E, 3=NE, 4=N, 5=NW, 6=W, 7=SW)
    // In isometric: +x = SE, +y = SW, -x = NW, -y = NE
    if (dx > 0 && dy > 0)       player_.facing = 0; // S
    else if (dx > 0 && dy == 0)  player_.facing = 1; // SE
    else if (dx > 0 && dy < 0)   player_.facing = 2; // E (mapped)
    else if (dx == 0 && dy < 0)  player_.facing = 3; // NE
    else if (dx < 0 && dy < 0)   player_.facing = 4; // N
    else if (dx < 0 && dy == 0)  player_.facing = 5; // NW
    else if (dx < 0 && dy > 0)   player_.facing = 6; // W (mapped)
    else if (dx == 0 && dy > 0)  player_.facing = 7; // SW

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

        player_.xp += target->archetype().xp_reward * (player_.xp_multiplier - 1); // multiplier bonus
        int xp_needed = player_.level * 100;
        if (player_.xp >= xp_needed) {
            player_.level++;
            player_.derived.max_hp += 10;
            player_.derived.current_hp = player_.derived.max_hp; // full heal on level up
            player_.total_accuracy_bonus += 1;
            last_event_ += " LEVEL UP! +" + std::to_string(player_.level) + " — HP restaures";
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
    if (zone_intro_timer_ > 0) --zone_intro_timer_;

    // OMEGA DIRECTIVE — final boss purge countdown (level 100)
    if (purge_countdown_ > 0) {
        --purge_countdown_;
        if (purge_countdown_ == 300)
            last_event_ = "OMEGA DIRECTIVE — PURGE NEURALE DANS 5 SECONDES.";
        else if (purge_countdown_ == 120)
            last_event_ = "OMEGA DIRECTIVE — PURGE NEURALE DANS 2 SECONDES. FUYEZ.";
        else if (purge_countdown_ == 0) {
            player_.derived.current_hp = 0;
            last_event_ = "OMEGA DIRECTIVE EXECUTEE — PURGE COMPLETE. VOUS NE POUVIEZ PAS SURVIVRE.";
        }
    }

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

    // Level complete → perk selection
    if (tile_at(player_.position) == TileType::Extraction) {
        bool all_dead = true;
        for (const auto& e : enemies_) if (e.alive) { all_dead = false; break; }
        if (all_dead) {
            offer_perks_impl(offered_perks_);
            phase_ = GamePhase::LevelUp;
            last_event_ = "Sector neutralise. Choisissez un upgrade.";
        } else {
            // Still enemies alive: hint
            if (tick_count_ % 60 == 0)
                last_event_ = "Eliminez tous les ennemis pour extraire.";
        }
    }

    // Defeat
    if (player_.derived.current_hp <= 0) {
        phase_ = GamePhase::Defeat;
        if (current_level_ == 100 && purge_countdown_ == 0)
            last_event_ = "OMEGA DIRECTIVE. " + player_.codename + " — NEUTRALISE. SYSTEME SECURISE.";
        else
            last_event_ = player_.codename + " flatlined. Mission failed.";
    }

    int damage_taken = player_.derived.max_hp - player_.derived.current_hp;
    player_.derived.wound_state = rpg::wound_state_from_damage(damage_taken, player_.derived.max_hp);
}

// ============================================================================
// ENEMY AI
// ============================================================================

void GameState::update_enemies() {
    // Advance run animation frame every 9 ticks (~150ms at 60Hz)
    bool advance_anim = (tick_count_ % 9 == 0);
    std::vector<Enemy> phase2_spawns;  // Guards spawned on boss phase 2 transition

    for (auto& enemy : enemies_) {
        if (!enemy.alive) continue;

        if (enemy.attack_cooldown > 0)
            --enemy.attack_cooldown;

        // Enemy animation: run frames when alert, reset to idle otherwise
        if (advance_anim) {
            if (enemy.alert)
                enemy.anim_frame = (enemy.anim_frame + 1) % 6;
            else
                enemy.anim_frame = 0;
        }

        // Boss phase 2 trigger (levels 50+, at 50% HP)
        if (enemy.is_boss && !enemy.phase2_triggered
                && current_level_ >= 50
                && enemy.max_hp_at_spawn > 0
                && enemy.current_hp <= enemy.max_hp_at_spawn / 2) {
            enemy.boss_phase = 2;
            enemy.phase2_triggered = true;
            screen_shake_ = 14.0f;
            last_event_ = ">> " + std::string(enemy.archetype().name) + " — PHASE 2 ENRAGE <<";
            // Zone/final boss: spawn 1 reinforcement guard
            if (is_zone_boss_level(current_level_) || is_final_boss_level(current_level_)) {
                static const int off[][2] = {{1,0},{-1,0},{0,1},{0,-1},{2,0},{-2,0},{0,-2},{0,2}};
                const auto& garch = enemy.archetype();
                for (auto& o : off) {
                    TileCoord gp {enemy.position.x + o[0], enemy.position.y + o[1]};
                    if (!is_in_bounds(gp) || tile_at(gp) != TileType::Floor) continue;
                    if (gp == player_.position) continue;
                    bool occ = false;
                    for (const auto& e2 : enemies_)
                        if (e2.alive && e2.position == gp) { occ = true; break; }
                    if (!occ) {
                        Enemy guard;
                        guard.type = enemy.type;
                        guard.position = gp;
                        guard.current_hp = static_cast<int>(garch.hp * (2.0f + (current_level_-1)/10 * 0.4f));
                        guard.max_hp_at_spawn = guard.current_hp;
                        guard.alive = true;
                        guard.alert = true;
                        phase2_spawns.push_back(guard);
                        break;
                    }
                }
            }
        }

        // AI at 30Hz
        if (tick_count_ % 2 != 0) continue;

        int dist = manhattan(player_.position, enemy.position);
        const auto& arch = enemy.archetype();

        // Detection range is enemy-only — player awareness only affects fog-of-war sight,
        // not how easily the player is spotted (fixing the "awareness paradox" design bug)
        int detection_range = arch.detection_range;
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

            int cd_mult = (enemy.is_boss && enemy.boss_phase >= 2) ? 5 : 8;
            enemy.attack_cooldown = rpg::weapon_data(arch.weapon).cooldown_ticks * cd_mult;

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
                if (!blocked) {
                    enemy.position = next;
                    // Update facing based on movement direction
                    int mdx = next.x - (next.x - (dx > 0 ? 1 : dx < 0 ? -1 : 0));
                    int mdy = next.y - (next.y - (dy > 0 ? 1 : dy < 0 ? -1 : 0));
                    // Simpler: derive from dx/dy directly
                    if (dx > 0 && dy > 0)       enemy.facing = 0;
                    else if (dx > 0 && dy == 0)  enemy.facing = 1;
                    else if (dx > 0 && dy < 0)   enemy.facing = 2;
                    else if (dx == 0 && dy < 0)  enemy.facing = 3;
                    else if (dx < 0 && dy < 0)   enemy.facing = 4;
                    else if (dx < 0 && dy == 0)  enemy.facing = 5;
                    else if (dx < 0 && dy > 0)   enemy.facing = 6;
                    else if (dx == 0 && dy > 0)  enemy.facing = 7;
                }
            }
        }
    }

    // Apply phase 2 reinforcement spawns
    for (auto& g : phase2_spawns)
        enemies_.push_back(g);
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
    // Perk-based regen
    if (player_.regen_per_tick > 0 && player_.derived.current_hp < player_.derived.max_hp) {
        player_.derived.current_hp = std::min(
            static_cast<int16_t>(player_.derived.current_hp + player_.regen_per_tick),
            player_.derived.max_hp);
    }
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
