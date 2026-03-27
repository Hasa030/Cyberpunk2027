#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "cp2027/game/isometric.hpp"
#include "cp2027/rpg/stats.hpp"
#include "cp2027/rpg/weapons.hpp"
#include "cp2027/rpg/cyberware.hpp"
#include "cp2027/rpg/combat.hpp"

namespace cp2027::game {

// ============================================================================
// TILE TYPES — enrichi avec des types cyberpunk
// ============================================================================

enum class TileType {
    Floor = 0,
    Wall = 1,
    Extraction = 2,
    Terminal = 3,       // Hackable terminal
    CoverLow = 4,      // Low cover (half defense)
    CoverHigh = 5,     // Full cover
    HazardElectric = 6, // Electric hazard
    Door = 7,
    Vent = 8,           // Ventilation shaft (shortcut)
};

// ============================================================================
// GAME PHASES
// ============================================================================

enum class GamePhase {
    Menu = 0,
    RoleSelect,         // Character creation
    Running,
    Combat,             // Turn-based combat triggered
    Victory,
    Defeat,
};

// ============================================================================
// PLAYER — with full CP2020 stats
// ============================================================================

struct Player {
    std::string codename;
    rpg::Role role {rpg::Role::Solo};
    TileCoord position;

    // CP2020 stats
    rpg::StatBlock base_stats;
    rpg::DerivedStats derived;

    // Equipment
    rpg::WeaponId primary_weapon {rpg::WeaponId::Monoblade};
    rpg::WeaponId secondary_weapon {rpg::WeaponId::HeavyPistol};
    bool using_primary {true};
    int ammo_primary {};
    int ammo_secondary {};

    // Cyberware
    std::vector<rpg::InstalledCyberware> cyberware;
    int armor_sp {};            // Total armor from cyberware + equipment
    int total_attack_bonus {};
    int total_accuracy_bonus {};
    int total_awareness_bonus {};

    // Combat state
    int attack_cooldown {};
    int credits {};
    int xp {};
    int level {1};
    int kills {};

    // Computed helpers
    rpg::WeaponId active_weapon() const { return using_primary ? primary_weapon : secondary_weapon; }
    int active_ammo() const { return using_primary ? ammo_primary : ammo_secondary; }
    void consume_ammo(int n) {
        if (using_primary) ammo_primary -= n;
        else ammo_secondary -= n;
    }
    void recalculate_cyberware_bonuses();
};

// ============================================================================
// ENEMY — with archetype-based stats
// ============================================================================

struct Enemy {
    rpg::EnemyType type {rpg::EnemyType::SentinelDrone};
    TileCoord position;
    int current_hp {};
    int attack_cooldown {};
    bool alive {true};
    bool alert {false};     // Has detected player

    const rpg::EnemyArchetype& archetype() const { return rpg::enemy_archetype(type); }
};

// ============================================================================
// PICKUP
// ============================================================================

enum class PickupType {
    Weapon,
    Cyberware,
    Credits,
    Ammo,
    HealthStim,
};

struct Pickup {
    PickupType type {PickupType::HealthStim};
    std::string name;
    std::string description;
    TileCoord position;
    bool collected {false};
    // Union-like data
    rpg::WeaponId weapon_id {};
    rpg::CyberwareId cyberware_id {};
    int amount {};  // credits, ammo count, heal amount
};

// ============================================================================
// PARTICLE EFFECTS
// ============================================================================

struct Particle {
    float x, y;
    float vx, vy;
    int lifetime;
    int age {0};
    uint8_t r, g, b;
};

// ============================================================================
// PROJECTILES (visible in-flight shots)
// ============================================================================

struct Projectile {
    float x, y;         // world position (iso screen coords)
    float tx, ty;       // target position
    float speed {6.0f};
    int damage {};
    uint8_t r, g, b;
    bool from_player {false};
    bool alive {true};
};

// ============================================================================
// MAP DATA
// ============================================================================

struct MapData {
    int width {};
    int height {};
    std::vector<TileType> tiles;
};

// ============================================================================
// FOG OF WAR
// ============================================================================

struct FogOfWar {
    int width {};
    int height {};
    std::vector<uint8_t> visibility; // 0=unseen, 1=explored(dim), 2=visible
    void init(int w, int h);
    void update(TileCoord player_pos, int sight_range,
                const MapData& map);
    uint8_t at(int x, int y) const;
};

// ============================================================================
// GAME STATE
// ============================================================================

class GameState {
  public:
    GameState();

    // --- Core loop ---
    void tick();
    void move_player(int dx, int dy);
    void start_game();
    void next_level();
    void restart();

    // --- Role selection ---
    void enter_role_select();
    void select_role(rpg::Role role);
    void cycle_role(int direction);
    rpg::Role selected_role() const { return pending_role_; }

    // --- Combat ---
    void player_attack();
    void switch_weapon();

    // --- Queries ---
    GamePhase phase() const { return phase_; }
    bool is_game_over() const;
    bool has_next_level() const;
    int current_level() const { return current_level_; }
    const std::string& event_log() const { return last_event_; }
    std::string objective_text() const;
    int tick_count() const { return tick_count_; }

    const MapData& map() const { return map_; }
    const Player& player() const { return player_; }
    const std::vector<Enemy>& enemies() const { return enemies_; }
    const std::vector<Pickup>& pickups() const { return pickups_; }
    const std::vector<Particle>& particles() const { return particles_; }
    const std::vector<Projectile>& projectiles() const { return projectiles_; }
    const FogOfWar& fog() const { return fog_; }
    float screen_shake() const { return screen_shake_; }
    TileType tile_at(TileCoord coord) const;

  private:
    MapData map_;
    Player player_;
    std::vector<Enemy> enemies_;
    std::vector<Pickup> pickups_;
    std::vector<Particle> particles_;
    std::vector<Projectile> projectiles_;
    FogOfWar fog_;
    float screen_shake_ {};

    int tick_count_ {};
    int current_level_ {1};
    std::string last_event_ {"System boot..."};
    GamePhase phase_ {GamePhase::Menu};
    rpg::Role pending_role_ {rpg::Role::Solo};

    void load_level(int level);
    bool is_in_bounds(TileCoord coord) const;
    std::size_t tile_index(TileCoord coord) const;
    void collect_pickup_at_player();
    void update_enemies();
    void update_particles();
    void update_projectiles();
    void spawn_particles(float x, float y, int count, uint8_t r, uint8_t g, uint8_t b);
    void spawn_projectile(TileCoord from, TileCoord to, bool from_player,
                           uint8_t r, uint8_t g, uint8_t b);
    void apply_tile_hazards();
    void check_regen();
};

}  // namespace cp2027::game
