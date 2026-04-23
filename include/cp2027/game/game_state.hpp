#pragma once
#include "cp2027/game/meta_save.hpp"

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
    Paused,             // ESC menu
    LevelUp,            // Perk selection between levels
    Victory,
    Defeat,
    RunSummary,         // Post-run stats + REP earned
    MetaScreen,         // Meta-progression unlock shop
};

// ============================================================================
// LEVEL THEMES — 10 distinct zones, 10 levels each (100 levels total)
// ============================================================================

enum class LevelTheme {
    Street     = 0,   // Levels  1-10  — gang territory
    Slums      = 1,   // Levels 11-20  — underground, desperate
    CorpLobby  = 2,   // Levels 21-30  — corporate perimeter
    CorpOffice = 3,   // Levels 31-40  — elite corp floors
    ServerFarm = 4,   // Levels 41-50  — automated defenses
    Sewer      = 5,   // Levels 51-60  — underground network
    Military   = 6,   // Levels 61-70  — heavy firepower
    BioLab     = 7,   // Levels 71-80  — cybernetic experiments
    DeepGrid   = 8,   // Levels 81-90  — virtual kill zones
    Core       = 9,   // Levels 91-100 — corporate command
};

// zone 0-9 = (level-1)/10, zone_level 0-9 = position within zone
inline LevelTheme theme_for_level(int level) {
    int zone = (level - 1) / 10;
    if (zone < 0) zone = 0;
    if (zone > 9) zone = 9;
    return static_cast<LevelTheme>(zone);
}

// 0-9 position within the current zone (used for intra-zone difficulty scaling)
inline int zone_level(int level) { return (level - 1) % 10; }

inline bool is_boss_level(int level)      { return level > 0 && level % 5 == 0; }
inline bool is_zone_boss_level(int level)  { return level > 0 && level % 10 == 0 && level != 100; }
inline bool is_final_boss_level(int level) { return level == 100; }

// ============================================================================
// PLAYER — with full CP2020 stats
// ============================================================================

struct Player {
    std::string codename;
    rpg::Role role {rpg::Role::Solo};
    TileCoord position;

    // CP2020 stats
    rpg::StatBlock base_stats;
    rpg::StatBlock pristine_stats;  // Base stats before cyberware — never mutated
    rpg::DerivedStats derived;
    int base_armor_sp {6};          // Armor from equipment only, before cyberware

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

    // Movement direction (0=S, 1=SE, 2=E, 3=NE, 4=N, 5=NW, 6=W, 7=SW)
    int facing {0};

    // Combat state
    int attack_cooldown {};
    int credits {};
    int xp {};
    int level {1};
    int kills {};
    int regen_per_tick {};   // HP regen per game tick (from perks)
    int xp_multiplier {1};  // XP multiplier (from perks)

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
    bool is_boss {false};   // Boss enemy — scaled HP, visual distinction
    int facing {0};         // Movement direction (0=S, 1=SE, 2=E, 3=NE, 4=N, 5=NW, 6=W, 7=SW)
    int anim_frame {0};     // Current run animation frame (0-5)
    int max_hp_at_spawn {0};        // Snapshot at spawn — used for phase threshold and HP bar
    int boss_phase {1};             // Boss combat phase (1=normal, 2=enraged, level>=50 only)
    bool phase2_triggered {false};  // Prevents phase 2 from triggering more than once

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
// PERKS — roguelike run upgrades chosen between levels
// ============================================================================

enum class PerkEffect : uint8_t {
    MaxHP,          // +N max HP
    Armor,          // +N armor SP
    AttackBonus,    // +N attack bonus
    AccuracyBonus,  // +N accuracy
    RegenPerTick,   // regenerate N HP every tick
    AmmoCapacity,   // +N ammo on pickup
    XpMultiplier,   // xp gains * 2
};

struct Perk {
    const char* name;
    const char* description;
    PerkEffect  effect;
    int         value;
};

// Pool of all available perks
constexpr Perk PERK_POOL[] = {
    {"NANO-REGEN",     "+2 HP régénéré par tick",    PerkEffect::RegenPerTick,   2},
    {"SUBDERMAL+",     "+4 Armure SP",               PerkEffect::Armor,          4},
    {"MUSCLE GRAFT",   "+30 HP Max",                 PerkEffect::MaxHP,          30},
    {"TARGETING AI",   "+3 Précision",               PerkEffect::AccuracyBonus,  3},
    {"BERSERKER",      "+2 Dommages",                PerkEffect::AttackBonus,    2},
    {"STIM OVERLOAD",  "+50 HP Max",                 PerkEffect::MaxHP,          50},
    {"REFLEX BOOST",   "+5 Précision",               PerkEffect::AccuracyBonus,  5},
    {"ARMOR WEAVE",    "+8 Armure SP",               PerkEffect::Armor,          8},
    {"ADRENAL PUMP",   "+4 Dommages",                PerkEffect::AttackBonus,    4},
    {"NANO-REGEN II",  "+5 HP régénéré par tick",    PerkEffect::RegenPerTick,   5},
    {"AMMO PRINTER",   "+20 munitions par pickup",   PerkEffect::AmmoCapacity,   20},
    {"NEURAL HACK",    "XP x2 sur les kills",        PerkEffect::XpMultiplier,   2},
};
constexpr int PERK_POOL_SIZE = static_cast<int>(sizeof(PERK_POOL) / sizeof(PERK_POOL[0]));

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

    // --- Perk selection ---
    void select_perk(int index);     // 0,1,2 — pick offered perk

    // --- Pause menu ---
    void pause();
    void resume();
    void go_to_run_summary();          // Record run, show summary
    void enter_meta_screen();          // Open unlock shop
    void enter_run_summary();          // Back to run summary from meta screen
    bool buy_meta_unlock(int id);      // Purchase unlock with REP
    const MetaSave& meta() const { return meta_; }
    int  last_run_rep() const { return last_run_rep_; }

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
    LevelTheme current_theme() const { return current_level_theme_; }
    int zone_intro_timer() const  { return zone_intro_timer_; }
    int purge_countdown() const   { return purge_countdown_; }

    const MapData& map() const { return map_; }
    const Player& player() const { return player_; }
    const std::vector<Enemy>& enemies() const { return enemies_; }
    const std::vector<Pickup>& pickups() const { return pickups_; }
    const std::vector<Particle>& particles() const { return particles_; }
    const std::vector<Projectile>& projectiles() const { return projectiles_; }
    const FogOfWar& fog() const { return fog_; }
    const Perk* offered_perks() const { return offered_perks_; }  // 3 perks offered
    const std::vector<Perk>& active_perks() const { return active_perks_; }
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
    LevelTheme current_level_theme_ {LevelTheme::Street};
    int zone_intro_timer_ {0};
    int purge_countdown_ {0};   // level 100 final boss — counts down to instakill
    std::string last_event_ {"System boot..."};
    GamePhase phase_ {GamePhase::Menu};
    MetaSave  meta_;
    int       last_run_rep_ {0};
    Perk offered_perks_[3] {};
    std::vector<Perk> active_perks_;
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
