/**
 * @file cyberware.hpp
 * Systeme de cyberware — implants et cyberpsychose
 * Adapte de cyberpunk.zip
 */
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace cp2027::rpg {

enum class CyberwareSlot : uint8_t {
    Neuralware,
    Optics,
    Audio,
    RightArm,
    LeftArm,
    RightLeg,
    LeftLeg,
    Torso,
    Subdermal,
    COUNT
};

enum class CyberwareId : uint8_t {
    // Neuralware
    KerenzikovBooster,  // +2 REF (initiative)
    Sandevistan,        // Bullet time — extra action
    ChipwareSocket,     // Skill chips
    // Optics
    CybereEyes,         // Low-light, IR, targeting
    TargetingScope,     // +1 accuracy ranged
    // Audio
    AmplifiedHearing,   // +2 awareness
    // Arms
    CyberArm,           // +3 BODY (melee)
    PopupWeapon,        // Hidden weapon
    // Legs
    CyberLegs,          // +3 MA
    // Torso
    SkinWeave,          // SP 12 armor
    BodyPlating,        // SP 18 armor
    // Subdermal
    SubdermalArmor,     // SP 8
    NanoRegen,          // Regen 1 HP/turn
    COUNT
};

struct CyberwareData {
    std::string_view name;
    std::string_view description;
    CyberwareSlot slot;
    int humanity_cost;      // Perte d'humanite
    int body_bonus;
    int ref_bonus;
    int ma_bonus;
    int armor_sp;           // Stopping Power
    int attack_bonus;
    int accuracy_bonus;
    int awareness_bonus;
    bool grants_regen;
    int regen_per_tick;     // HP regen per game tick (if grants_regen)
};

constexpr CyberwareData CYBERWARE_TABLE[] = {
    {"Kerenzikov Booster",  "Booste les reflexes en combat.",
     CyberwareSlot::Neuralware, 10, 0, 2, 0, 0, 0, 0, 0, false, 0},
    {"Sandevistan",         "Ralentit le temps subjectif. Action bonus.",
     CyberwareSlot::Neuralware, 15, 0, 3, 1, 0, 0, 0, 0, false, 0},
    {"Chipware Socket",     "Permet d'utiliser des puces de competence.",
     CyberwareSlot::Neuralware, 5, 0, 0, 0, 0, 0, 0, 0, false, 0},
    {"Cybereyes",           "Vision nocturne, IR, ciblage.",
     CyberwareSlot::Optics, 8, 0, 0, 0, 0, 0, 1, 2, false, 0},
    {"Targeting Scope",     "Viseur integre. +1 precision.",
     CyberwareSlot::Optics, 5, 0, 0, 0, 0, 0, 1, 0, false, 0},
    {"Amplified Hearing",   "Ouie amelioree. +2 perception.",
     CyberwareSlot::Audio, 4, 0, 0, 0, 0, 0, 0, 2, false, 0},
    {"Cyber Arm",           "Bras cybernetique. +3 force melee.",
     CyberwareSlot::RightArm, 12, 3, 0, 0, 0, 2, 0, 0, false, 0},
    {"Popup Weapon",        "Arme cachee dans l'avant-bras.",
     CyberwareSlot::LeftArm, 8, 0, 0, 0, 0, 1, 0, 0, false, 0},
    {"Cyber Legs",          "Jambes cybernetiques. +3 mouvement.",
     CyberwareSlot::RightLeg, 10, 0, 0, 3, 0, 0, 0, 0, false, 0},
    {"Skin Weave",          "Armure sous-cutanee SP 12.",
     CyberwareSlot::Torso, 14, 0, 0, 0, 12, 0, 0, 0, false, 0},
    {"Body Plating",        "Plaques blindees SP 18.",
     CyberwareSlot::Torso, 20, 1, 0, 0, 18, 0, 0, 0, false, 0},
    {"Subdermal Armor",     "Armure sous-dermique SP 8.",
     CyberwareSlot::Subdermal, 8, 0, 0, 0, 8, 0, 0, 0, false, 0},
    {"Nano Regen",          "Nanobots reparateurs. Regen 1 HP/tour.",
     CyberwareSlot::Subdermal, 12, 0, 0, 0, 0, 0, 0, 0, true, 1},
};

inline const CyberwareData& cyberware_data(CyberwareId id) {
    return CYBERWARE_TABLE[static_cast<int>(id)];
}

enum class CyberpsychosisState : uint8_t {
    Stable,         // Humanity > 60%
    Stressed,       // Humanity 40-60%
    Unstable,       // Humanity 20-40%
    Borderline,     // Humanity 5-20%
    Cyberpsycho     // Humanity <= 5%
};

CyberpsychosisState get_cyberpsychosis_state(int16_t humanity, int16_t max_humanity);

struct InstalledCyberware {
    CyberwareId id;
    bool active {true};
};

}  // namespace cp2027::rpg
