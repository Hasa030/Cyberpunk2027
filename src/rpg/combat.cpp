#include "cp2027/rpg/combat.hpp"
#include <cstdlib>
#include <sstream>

namespace cp2027::rpg {

int roll_d6(int n) {
    int total = 0;
    for (int i = 0; i < n; ++i)
        total += 1 + (std::rand() % 6);
    return total;
}

int roll_d10() {
    return 1 + (std::rand() % 10);
}

int roll_d10_exploding() {
    int total = 0;
    int r;
    do {
        r = roll_d10();
        total += r;
    } while (r == 10);
    return total;
}

HitLocation roll_hit_location() {
    int r = roll_d10();
    if (r == 1) return HitLocation::Head;
    if (r <= 4) return HitLocation::Torso;
    if (r == 5) return HitLocation::RightArm;
    if (r == 6) return HitLocation::LeftArm;
    if (r <= 8) return HitLocation::RightLeg;
    return HitLocation::LeftLeg;
}

float hit_location_mult(HitLocation loc) {
    switch (loc) {
        case HitLocation::Head: return 2.0f;
        case HitLocation::Torso: return 1.0f;
        default: return 0.5f;
    }
}

static const char* location_name(HitLocation loc) {
    switch (loc) {
        case HitLocation::Head: return "HEAD";
        case HitLocation::Torso: return "TORSO";
        case HitLocation::RightArm: return "R.ARM";
        case HitLocation::LeftArm: return "L.ARM";
        case HitLocation::RightLeg: return "R.LEG";
        case HitLocation::LeftLeg: return "L.LEG";
    }
    return "?";
}

AttackResult resolve_melee_attack(
    int attacker_ref, int attacker_melee_skill, int attack_bonus,
    int defender_ref, int defender_dodge,
    WeaponId weapon,
    int defender_armor_sp, int defender_btm,
    int wound_penalty_attacker)
{
    AttackResult result;

    // Attack roll: d10 + REF + skill + bonus + wound_penalty
    int attack_roll = roll_d10_exploding()
        + attacker_ref + attacker_melee_skill + attack_bonus + wound_penalty_attacker;

    // Defense roll: d10 + REF + dodge
    int defense_roll = roll_d10() + defender_ref + defender_dodge;

    // Check for critical/fumble on the raw d10
    int raw = attack_roll - attacker_ref - attacker_melee_skill - attack_bonus - wound_penalty_attacker;
    if (raw >= 10) result.critical = true;
    if (raw == 1) {
        result.fumble = true;
        result.hit = false;
        result.description = "FUMBLE! Attack missed completely.";
        return result;
    }

    result.hit = attack_roll > defense_roll;
    if (!result.hit) {
        result.description = "Attack dodged.";
        return result;
    }

    // Damage
    result.location = roll_hit_location();
    int base_damage = roll_weapon_damage(weapon);
    if (result.critical) base_damage = static_cast<int>(base_damage * 1.5f);

    float loc_mult = hit_location_mult(result.location);
    result.raw_damage = static_cast<int>(base_damage * loc_mult);
    result.armor_absorbed = defender_armor_sp > 0 ? defender_armor_sp / 2 : 0; // melee halves armor
    int after_armor = result.raw_damage - result.armor_absorbed;
    if (after_armor < 0) after_armor = 0;
    result.final_damage = after_armor + defender_btm; // BTM is negative
    if (result.final_damage < 1) result.final_damage = 1;

    std::ostringstream ss;
    if (result.critical) ss << "CRITICAL! ";
    ss << weapon_data(weapon).name << " -> " << location_name(result.location)
       << " " << result.final_damage << " dmg";
    result.description = ss.str();
    return result;
}

AttackResult resolve_ranged_attack(
    int attacker_ref, int attacker_gun_skill, int accuracy_bonus,
    int range_tiles, int weapon_range,
    WeaponId weapon,
    int defender_armor_sp, int defender_btm,
    int wound_penalty_attacker)
{
    AttackResult result;

    // Range modifier
    int range_mod = 0;
    if (range_tiles <= weapon_range / 4) range_mod = 2;       // point blank
    else if (range_tiles <= weapon_range / 2) range_mod = 0;  // close
    else if (range_tiles <= weapon_range) range_mod = -2;      // medium
    else { range_mod = -4; }                                    // long

    int attack_roll = roll_d10_exploding()
        + attacker_ref + attacker_gun_skill + accuracy_bonus + range_mod
        + weapon_data(weapon).accuracy + wound_penalty_attacker;

    int target_number = 15; // base difficulty

    int raw = attack_roll - attacker_ref - attacker_gun_skill - accuracy_bonus - range_mod
        - weapon_data(weapon).accuracy - wound_penalty_attacker;
    if (raw >= 10) result.critical = true;
    if (raw == 1) {
        result.fumble = true;
        result.hit = false;
        result.description = "FUMBLE! Shot goes wild.";
        return result;
    }

    result.hit = attack_roll >= target_number;
    if (!result.hit) {
        result.description = "Shot missed.";
        return result;
    }

    result.location = roll_hit_location();
    int base_damage = roll_weapon_damage(weapon);
    if (result.critical) base_damage = static_cast<int>(base_damage * 1.5f);

    float loc_mult = hit_location_mult(result.location);
    result.raw_damage = static_cast<int>(base_damage * loc_mult);
    result.armor_absorbed = defender_armor_sp;
    int after_armor = result.raw_damage - result.armor_absorbed;
    if (after_armor < 0) after_armor = 0;
    result.final_damage = after_armor + defender_btm;
    if (result.final_damage < 1) result.final_damage = 1;

    std::ostringstream ss;
    if (result.critical) ss << "CRITICAL! ";
    ss << weapon_data(weapon).name << " -> " << location_name(result.location)
       << " " << result.final_damage << " dmg";
    result.description = ss.str();
    return result;
}

int roll_initiative(int ref, int combat_sense) {
    return roll_d10() + ref + combat_sense;
}

}  // namespace cp2027::rpg
