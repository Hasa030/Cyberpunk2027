/**
 * @file weapons.hpp
 * Systeme d'armes Cyberpunk 2020 — adapte de cyberpunk.zip
 */
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace cp2027::rpg {

enum class WeaponCategory : uint8_t {
    Melee,
    Handgun,
    SMG,
    Rifle,
    Shotgun,
    Heavy,
    Cyberweapon
};

enum class WeaponId : uint8_t {
    // Melee
    Fist,
    Knife,
    Monoblade,
    Monokatana,
    StunBaton,
    // Handguns
    LightPistol,
    HeavyPistol,
    VeryHeavyPistol,
    // SMG
    LightSMG,
    MediumSMG,
    // Rifle
    AssaultRifle,
    SniperRifle,
    // Shotgun
    CombatShotgun,
    // Heavy
    GrenadeLauncher,
    // Cyberweapon
    CyberClaws,
    PopupGun,
    COUNT
};

enum class AmmoType : uint8_t {
    None,       // melee
    Standard,
    ArmorPiercing,
    Explosive,
    Rubber,
    EMP,
    Incendiary
};

enum class FireMode : uint8_t {
    Single,
    Burst3,     // 3-round burst
    FullAuto,
};

struct WeaponData {
    std::string_view name;
    WeaponCategory category;
    int damage_dice;    // number of d6
    int damage_bonus;   // flat bonus
    int range;          // tiles
    int accuracy;       // base to-hit modifier
    int rate_of_fire;   // shots per turn
    int mag_size;       // 0 = melee
    int reliability;    // jam on d10 >= this (0=never jams)
    FireMode fire_mode;
    int cooldown_ticks; // ticks between attacks
};

constexpr WeaponData WEAPON_TABLE[] = {
    // Melee
    {"Fist",           WeaponCategory::Melee,  1, -2, 1, 0, 1, 0, 0, FireMode::Single, 4},
    {"Knife",          WeaponCategory::Melee,  1, 0,  1, 0, 1, 0, 0, FireMode::Single, 5},
    {"Monoblade",      WeaponCategory::Melee,  2, 2,  1, 1, 1, 0, 0, FireMode::Single, 8},
    {"Monokatana",     WeaponCategory::Melee,  3, 3,  1, 1, 1, 0, 0, FireMode::Single, 10},
    {"Stun Baton",     WeaponCategory::Melee,  1, 1,  1, 0, 1, 0, 0, FireMode::Single, 6},
    // Handguns
    {"Light Pistol",   WeaponCategory::Handgun, 1, 1, 4, 0, 2, 12, 9, FireMode::Single, 6},
    {"Heavy Pistol",   WeaponCategory::Handgun, 2, 1, 4, 0, 2, 8,  8, FireMode::Single, 8},
    {"V. Heavy Pistol",WeaponCategory::Handgun, 3, 0, 3, -1,1, 6,  7, FireMode::Single, 10},
    // SMGs
    {"Light SMG",      WeaponCategory::SMG,    1, 1, 3, 0, 3, 30, 8, FireMode::Burst3, 5},
    {"Medium SMG",     WeaponCategory::SMG,    2, 0, 3, 0, 3, 25, 7, FireMode::Burst3, 6},
    // Rifles
    {"Assault Rifle",  WeaponCategory::Rifle,  3, 1, 6, 1, 2, 30, 8, FireMode::Burst3, 8},
    {"Sniper Rifle",   WeaponCategory::Rifle,  4, 2, 10,2, 1, 5,  9, FireMode::Single, 15},
    // Shotgun
    {"Combat Shotgun", WeaponCategory::Shotgun, 4, 0, 3, 0, 1, 8,  8, FireMode::Single, 12},
    // Heavy
    {"Grenade Launcher",WeaponCategory::Heavy,  5, 3, 5,-1, 1, 6,  7, FireMode::Single, 20},
    // Cyberweapon
    {"Cyber Claws",    WeaponCategory::Cyberweapon, 2, 1, 1, 1, 2, 0, 0, FireMode::Single, 5},
    {"Popup Gun",      WeaponCategory::Cyberweapon, 2, 0, 3, 0, 2, 6, 8, FireMode::Single, 6},
};

inline const WeaponData& weapon_data(WeaponId id) {
    return WEAPON_TABLE[static_cast<int>(id)];
}

/// Roll weapon damage (dice + bonus)
int roll_weapon_damage(WeaponId id);

/// Check if weapon is ranged
inline bool is_ranged(WeaponId id) {
    return weapon_data(id).category != WeaponCategory::Melee
        && weapon_data(id).category != WeaponCategory::Cyberweapon;
}

}  // namespace cp2027::rpg
