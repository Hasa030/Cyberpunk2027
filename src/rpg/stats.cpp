#include "cp2027/rpg/stats.hpp"
#include <cstdlib>
#include <algorithm>

namespace cp2027::rpg {

namespace {
int rand_range(int lo, int hi) {
    return lo + (std::rand() % (hi - lo + 1));
}
}

StatBlock generate_random_stats() {
    StatBlock sb;
    for (int i = 0; i < 9; ++i) {
        // 2d6+2 capped at 10 (Cyberpunk 2020 rules)
        int roll = rand_range(1, 6) + rand_range(1, 6) + 2;
        sb.stats[i] = static_cast<int8_t>(std::min(roll, 10));
        if (sb.stats[i] < 2) sb.stats[i] = 2;
    }
    return sb;
}

StatBlock generate_stats_for_role(Role role) {
    StatBlock sb = generate_random_stats();
    const auto& info = role_info(role);
    sb.add(info.primary_stat, 2);
    sb.add(info.secondary_stat, 1);
    return sb;
}

DerivedStats calculate_derived(const StatBlock& stats) {
    DerivedStats d;
    int8_t body = stats.get(Stat::BODY);
    int8_t ma = stats.get(Stat::MA);
    int8_t emp = stats.get(Stat::EMP);

    d.max_hp = 10 + body * 2;
    d.current_hp = d.max_hp;
    d.humanity = emp * 10;
    d.max_humanity = emp * 10;
    d.run_speed = ma * 3;
    d.btm = calculate_btm(body);
    d.wound_state = WoundState::Light;
    return d;
}

WoundState wound_state_from_damage(int16_t total_damage, int16_t max_hp) {
    float ratio = 1.0f - (static_cast<float>(total_damage) / max_hp);
    if (ratio > 0.75f) return WoundState::Light;
    if (ratio > 0.50f) return WoundState::Serious;
    if (ratio > 0.25f) return WoundState::Critical;
    if (ratio > 0.0f) return WoundState::Mortal;
    return WoundState::Dead;
}

}  // namespace cp2027::rpg
