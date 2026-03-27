/**
 * @file combat.hpp
 * Systeme de combat — resolution des attaques, initiative, degats
 * Adapte de combat_system.h/cpp de cyberpunk.zip
 */
#pragma once

#include "cp2027/rpg/stats.hpp"
#include "cp2027/rpg/weapons.hpp"
#include "cp2027/rpg/cyberware.hpp"

#include <string>
#include <vector>

namespace cp2027::rpg {

// ============================================================================
// DICE
// ============================================================================

/// Roll nd6
int roll_d6(int n = 1);

/// Roll d10
int roll_d10();

/// Roll d10 exploding (on 10, roll again and add)
int roll_d10_exploding();

// ============================================================================
// COMBAT RESOLUTION
// ============================================================================

enum class HitLocation : uint8_t {
    Head,       // x2 damage
    Torso,      // x1 damage
    RightArm,   // x0.5
    LeftArm,    // x0.5
    RightLeg,   // x0.5
    LeftLeg     // x0.5
};

HitLocation roll_hit_location();
float hit_location_mult(HitLocation loc);

struct AttackResult {
    bool hit {false};
    bool critical {false};
    bool fumble {false};
    int raw_damage {};
    int armor_absorbed {};
    int final_damage {};
    HitLocation location {HitLocation::Torso};
    std::string description;
};

/// Resolve a melee attack
AttackResult resolve_melee_attack(
    int attacker_ref, int attacker_melee_skill, int attack_bonus,
    int defender_ref, int defender_dodge,
    WeaponId weapon,
    int defender_armor_sp, int defender_btm,
    int wound_penalty_attacker = 0);

/// Resolve a ranged attack
AttackResult resolve_ranged_attack(
    int attacker_ref, int attacker_gun_skill, int accuracy_bonus,
    int range_tiles, int weapon_range,
    WeaponId weapon,
    int defender_armor_sp, int defender_btm,
    int wound_penalty_attacker = 0);

/// Calculate initiative roll
int roll_initiative(int ref, int combat_sense = 0);

// ============================================================================
// ENEMY ARCHETYPES
// ============================================================================

enum class EnemyType : uint8_t {
    SentinelDrone,
    CorpSoldier,
    GangBanger,
    CyberPsycho,
    CorpElite,
    Netrunner,
    TurretBot,
    BountyHunter,
    COUNT
};

struct EnemyArchetype {
    std::string_view name;
    EnemyType type;
    int hp;
    int armor_sp;
    int ref;
    int body;
    int combat_skill;
    WeaponId weapon;
    int detection_range;    // tiles
    int aggro_range;        // tiles to start chasing
    int xp_reward;
    int credit_reward;
};

constexpr EnemyArchetype ENEMY_ARCHETYPES[] = {
    //                                             hp  sp ref bod skl weapon               det  aggro xp   cred
    {"Sentinel Drone",  EnemyType::SentinelDrone,  25, 2,  4, 3, 2, WeaponId::LightPistol,    5, 4, 20, 50},
    {"Corp-Soldier",    EnemyType::CorpSoldier,    40, 6,  5, 5, 4, WeaponId::AssaultRifle,    5, 4, 50, 150},
    {"Gang Banger",     EnemyType::GangBanger,     30, 2,  4, 4, 2, WeaponId::LightSMG,       4, 3, 15, 30},
    {"Cyber Psycho",    EnemyType::CyberPsycho,    70, 12, 7, 7, 6, WeaponId::Monokatana,     3, 2, 100, 300},
    {"Corp Elite",      EnemyType::CorpElite,      55, 10, 6, 6, 5, WeaponId::AssaultRifle,    5, 4, 80, 250},
    {"Rogue Netrunner", EnemyType::Netrunner,      20, 0,  4, 3, 2, WeaponId::LightPistol,    4, 3, 40, 100},
    {"Turret Bot",      EnemyType::TurretBot,      40, 14, 3, 6, 3, WeaponId::MediumSMG,      6, 6, 30, 0},
    {"Bounty Hunter",   EnemyType::BountyHunter,   50, 8,  6, 6, 5, WeaponId::SniperRifle,    7, 5, 90, 200},
};

inline const EnemyArchetype& enemy_archetype(EnemyType t) {
    return ENEMY_ARCHETYPES[static_cast<int>(t)];
}

}  // namespace cp2027::rpg
