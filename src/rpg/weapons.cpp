#include "cp2027/rpg/weapons.hpp"
#include <cstdlib>

namespace cp2027::rpg {

int roll_weapon_damage(WeaponId id) {
    const auto& w = weapon_data(id);
    int total = w.damage_bonus;
    for (int i = 0; i < w.damage_dice; ++i) {
        total += 1 + (std::rand() % 6);
    }
    return total > 0 ? total : 1;
}

}  // namespace cp2027::rpg
