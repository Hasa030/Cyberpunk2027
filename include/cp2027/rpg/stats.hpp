/**
 * @file stats.hpp
 * Systeme de statistiques Cyberpunk 2020 — standalone (sans DevilutionX)
 * Adapte de cyberpunk.zip pour le moteur SDL2 v0.3
 */
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace cp2027::rpg {

// ============================================================================
// 9 ATTRIBUTS DE BASE — CYBERPUNK 2020
// ============================================================================

enum class Stat : uint8_t {
    INT = 0,   // Intelligence
    REF = 1,   // Reflexes
    TECH = 2,  // Technique
    COOL = 3,  // Sang-froid
    ATTR = 4,  // Attractivite
    LUCK = 5,  // Chance
    MA = 6,    // Mouvement
    BODY = 7,  // Constitution
    EMP = 8,   // Empathie
    COUNT = 9
};

constexpr std::string_view stat_name(Stat s) {
    constexpr std::string_view names[] = {
        "INT", "REF", "TECH", "COOL", "ATTR", "LUCK", "MA", "BODY", "EMP"};
    return names[static_cast<int>(s)];
}

constexpr std::string_view stat_full_name(Stat s) {
    constexpr std::string_view names[] = {
        "Intelligence", "Reflexes", "Technique", "Sang-froid",
        "Attractivite", "Chance", "Mouvement", "Constitution", "Empathie"};
    return names[static_cast<int>(s)];
}

// ============================================================================
// ROLES (CLASSES) — CYBERPUNK 2020
// ============================================================================

enum class Role : uint8_t {
    Solo = 0,
    Netrunner,
    Techie,
    Fixer,
    Nomad,
    MedTech,
    COUNT = 6
};

struct RoleInfo {
    std::string_view name;
    std::string_view description;
    std::string_view ability;
    Stat primary_stat;
    Stat secondary_stat;
    int hp_bonus;
    int attack_bonus;
    int defense_bonus;
    int tech_bonus;
};

constexpr RoleInfo ROLE_DATA[] = {
    {"Solo",     "Mercenaire. Specialiste combat.",
     "Combat Sense", Stat::REF, Stat::BODY, 60, 4, 2, 0},
    {"Netrunner","Hacker du cyberespace.",
     "Interface",    Stat::INT, Stat::REF,  40, 1, 0, 5},
    {"Techie",   "Ingenieur et reparateur.",
     "Jury Rig",     Stat::TECH, Stat::INT, 45, 2, 1, 4},
    {"Fixer",    "Intermediaire, courtier d'infos.",
     "Streetdeal",   Stat::COOL, Stat::EMP,45, 2, 2, 1},
    {"Nomad",    "Guerrier des routes.",
     "Family",       Stat::REF, Stat::MA,  55, 3, 3, 0},
    {"MedTech",  "Medecin de rue. Sauve des vies.",
     "Medical Tech", Stat::TECH, Stat::EMP,50, 1, 1, 3},
};

inline const RoleInfo& role_info(Role r) {
    return ROLE_DATA[static_cast<int>(r)];
}

// ============================================================================
// WOUND STATE
// ============================================================================

enum class WoundState : uint8_t {
    Light,      // 0 penalty
    Serious,    // -1
    Critical,   // -2
    Mortal,     // -4
    Dead
};

constexpr int wound_penalty(WoundState ws) {
    switch (ws) {
        case WoundState::Light: return 0;
        case WoundState::Serious: return -1;
        case WoundState::Critical: return -2;
        case WoundState::Mortal: return -4;
        case WoundState::Dead: return -99;
    }
    return 0;
}

// ============================================================================
// STAT BLOCK
// ============================================================================

struct StatBlock {
    std::array<int8_t, 9> stats {};

    int8_t get(Stat s) const { return stats[static_cast<int>(s)]; }
    void set(Stat s, int8_t v) { stats[static_cast<int>(s)] = v; }
    void add(Stat s, int8_t v) {
        int val = stats[static_cast<int>(s)] + v;
        if (val > 14) val = 14;
        if (val < 1) val = 1;
        stats[static_cast<int>(s)] = static_cast<int8_t>(val);
    }
};

// ============================================================================
// DERIVED STATS
// ============================================================================

struct DerivedStats {
    int16_t max_hp {};
    int16_t current_hp {};
    int16_t humanity {};
    int16_t max_humanity {};
    int16_t run_speed {};     // MA * 3
    int16_t btm {};           // Body Type Modifier
    WoundState wound_state {WoundState::Light};
};

constexpr int8_t calculate_btm(int8_t body) {
    if (body <= 2) return 0;
    if (body <= 4) return -1;
    if (body <= 7) return -2;
    if (body <= 9) return -3;
    if (body == 10) return -4;
    return -5;
}

// ============================================================================
// FUNCTIONS
// ============================================================================

/// Generate random stats (2d6+2, capped at 10)
StatBlock generate_random_stats();

/// Generate stats with role bonuses
StatBlock generate_stats_for_role(Role role);

/// Calculate derived stats from base stats
DerivedStats calculate_derived(const StatBlock& stats);

/// Get wound state from damage taken
WoundState wound_state_from_damage(int16_t total_damage, int16_t max_hp);

}  // namespace cp2027::rpg
