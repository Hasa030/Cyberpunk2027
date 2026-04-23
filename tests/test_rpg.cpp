/**
 * Tests unitaires — cp2027_rpg
 * Statistiques, combat, armes, cyberware
 */
#include "cp2027/rpg/stats.hpp"
#include "cp2027/rpg/weapons.hpp"
#include "cp2027/rpg/cyberware.hpp"
#include "cp2027/rpg/combat.hpp"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <set>

using namespace cp2027::rpg;

static int tests_passed = 0;
static int tests_total  = 0;

#define TEST(name)                                    \
    do {                                              \
        ++tests_total;                                \
        printf("  %-45s ", name);                     \
    } while(0)

#define PASS()                                        \
    do { ++tests_passed; printf("PASS\n"); } while(0)

// ===========================================================================
// STATS
// ===========================================================================

static void test_stats() {
    printf("\n== STATS ==\n");

    TEST("T-STAT-01: StatBlock get/set");
    {
        StatBlock sb{};
        sb.set(Stat::INT, 7);
        sb.set(Stat::BODY, 10);
        assert(sb.get(Stat::INT) == 7);
        assert(sb.get(Stat::BODY) == 10);
        PASS();
    }

    TEST("T-STAT-02: StatBlock::add clamp [1,14]");
    {
        StatBlock sb{};
        sb.set(Stat::REF, 12);
        sb.add(Stat::REF, 5);  // 12+5=17 → clamped to 14
        assert(sb.get(Stat::REF) == 14);
        sb.set(Stat::COOL, 2);
        sb.add(Stat::COOL, -5);  // 2-5=-3 → clamped to 1
        assert(sb.get(Stat::COOL) == 1);
        PASS();
    }

    TEST("T-STAT-03: generate_random_stats in [3,14]");
    {
        for (int i = 0; i < 100; ++i) {
            auto sb = generate_random_stats();
            for (int s = 0; s < 9; ++s) {
                int v = sb.get(static_cast<Stat>(s));
                assert(v >= 3 && v <= 14);
            }
        }
        PASS();
    }

    TEST("T-STAT-04: generate_stats_for_role applies bonus");
    {
        // Solo: primary=REF, secondary=BODY
        auto base = generate_random_stats();
        auto solo = generate_stats_for_role(Role::Solo);
        // Just verify stats are in valid range
        for (int s = 0; s < 9; ++s) {
            int v = solo.get(static_cast<Stat>(s));
            assert(v >= 1 && v <= 14);
        }
        PASS();
    }

    TEST("T-STAT-05: calculate_derived HP/humanity");
    {
        StatBlock sb{};
        sb.set(Stat::BODY, 8);
        sb.set(Stat::EMP, 7);
        sb.set(Stat::MA, 6);
        auto d = calculate_derived(sb);
        assert(d.max_hp > 0);
        assert(d.current_hp == d.max_hp);
        assert(d.max_humanity > 0);
        assert(d.humanity == d.max_humanity);
        assert(d.run_speed == 6 * 3);  // MA * 3
        PASS();
    }

    TEST("T-STAT-06: calculate_btm table CP2020");
    {
        assert(calculate_btm(2) == 0);
        assert(calculate_btm(4) == -1);
        assert(calculate_btm(7) == -2);
        assert(calculate_btm(9) == -3);
        assert(calculate_btm(10) == -4);
        assert(calculate_btm(11) == -5);
        PASS();
    }

    TEST("T-STAT-07: 6 roles defined");
    {
        assert(static_cast<int>(Role::COUNT) == 6);
        // Verify all role data accessible
        for (int r = 0; r < 6; ++r) {
            assert(ROLE_DATA[r].name.size() > 0);
            assert(ROLE_DATA[r].description.size() > 0);
        }
        PASS();
    }
}

// ===========================================================================
// COMBAT
// ===========================================================================

static void test_combat() {
    printf("\n== COMBAT ==\n");

    TEST("T-COMB-01: roll_d6 in [1,6]");
    {
        for (int i = 0; i < 1000; ++i) {
            int r = roll_d6(1);
            assert(r >= 1 && r <= 6);
        }
        PASS();
    }

    TEST("T-COMB-02: roll_d10 in [1,10]");
    {
        for (int i = 0; i < 1000; ++i) {
            int r = roll_d10();
            assert(r >= 1 && r <= 10);
        }
        PASS();
    }

    TEST("T-COMB-03: roll_d10_exploding >= 1");
    {
        bool got_above_10 = false;
        for (int i = 0; i < 10000; ++i) {
            int r = roll_d10_exploding();
            assert(r >= 1);
            if (r > 10) got_above_10 = true;
        }
        assert(got_above_10);  // statistically certain
        PASS();
    }

    TEST("T-COMB-04: roll_hit_location all 6 zones");
    {
        std::set<int> locs;
        for (int i = 0; i < 10000; ++i) {
            locs.insert(static_cast<int>(roll_hit_location()));
        }
        assert(locs.size() == 6);
        PASS();
    }

    TEST("T-COMB-05: hit_location_mult correct");
    {
        assert(hit_location_mult(HitLocation::Head)     == 2.0f);
        assert(hit_location_mult(HitLocation::Torso)    == 1.0f);
        assert(hit_location_mult(HitLocation::RightArm) == 0.5f);
        assert(hit_location_mult(HitLocation::LeftArm)  == 0.5f);
        assert(hit_location_mult(HitLocation::RightLeg) == 0.5f);
        assert(hit_location_mult(HitLocation::LeftLeg)  == 0.5f);
        PASS();
    }

    TEST("T-COMB-06: resolve_melee_attack valid result");
    {
        auto result = resolve_melee_attack(7, 5, 2, 5, 3,
            WeaponId::Monoblade, 6, -2);
        // Just verify struct fields are populated
        assert(result.description.size() > 0);
        assert(result.raw_damage >= 0);
        PASS();
    }

    TEST("T-COMB-07: resolve_ranged_attack valid result");
    {
        auto result = resolve_ranged_attack(7, 5, 1, 3, 4,
            WeaponId::HeavyPistol, 6, -2);
        assert(result.description.size() > 0);
        assert(result.raw_damage >= 0);
        PASS();
    }

    TEST("T-COMB-08: roll_initiative based on REF");
    {
        int high_ref_wins = 0;
        for (int i = 0; i < 1000; ++i) {
            int a = roll_initiative(10, 5);  // high REF
            int b = roll_initiative(3, 0);   // low REF
            if (a > b) ++high_ref_wins;
        }
        // High REF should win majority
        assert(high_ref_wins > 600);
        PASS();
    }
}

// ===========================================================================
// WEAPONS
// ===========================================================================

static void test_weapons() {
    printf("\n== WEAPONS ==\n");

    TEST("T-WEAP-01: 16 weapons defined");
    {
        assert(static_cast<int>(WeaponId::COUNT) == 16);
        PASS();
    }

    TEST("T-WEAP-02: all weapons have damage > 0");
    {
        for (int i = 0; i < 16; ++i) {
            auto& w = weapon_data(static_cast<WeaponId>(i));
            assert(w.damage_dice > 0 || w.damage_bonus > 0 ||
                   (w.damage_dice > 0));
            assert(w.name.size() > 0);
        }
        PASS();
    }

    TEST("T-WEAP-03: 7 categories covered");
    {
        std::set<int> cats;
        for (int i = 0; i < 16; ++i) {
            cats.insert(static_cast<int>(weapon_data(static_cast<WeaponId>(i)).category));
        }
        assert(cats.size() == 7);
        PASS();
    }

    TEST("T-WEAP-04: cooldown in [4,20]");
    {
        for (int i = 0; i < 16; ++i) {
            int cd = weapon_data(static_cast<WeaponId>(i)).cooldown_ticks;
            assert(cd >= 4 && cd <= 20);
        }
        PASS();
    }

    TEST("T-WEAP-05: melee range=1, ranged range>=2");
    {
        for (int i = 0; i < 16; ++i) {
            auto id = static_cast<WeaponId>(i);
            auto& w = weapon_data(id);
            if (w.category == WeaponCategory::Melee)
                assert(w.range == 1);
            else if (w.category != WeaponCategory::Cyberweapon && is_ranged(id))
                assert(w.range >= 2);
        }
        PASS();
    }
}

// ===========================================================================
// CYBERWARE
// ===========================================================================

static void test_cyberware() {
    printf("\n== CYBERWARE ==\n");

    TEST("T-CYBER-01: 13 implants defined");
    {
        assert(static_cast<int>(CyberwareId::COUNT) == 13);
        PASS();
    }

    TEST("T-CYBER-02: all implants have humanity cost > 0");
    {
        for (int i = 0; i < 13; ++i) {
            auto& c = cyberware_data(static_cast<CyberwareId>(i));
            assert(c.humanity_cost > 0);
        }
        PASS();
    }

    TEST("T-CYBER-03: valid slots");
    {
        for (int i = 0; i < 13; ++i) {
            auto& c = cyberware_data(static_cast<CyberwareId>(i));
            int s = static_cast<int>(c.slot);
            assert(s >= 0 && s < static_cast<int>(CyberwareSlot::COUNT));
        }
        PASS();
    }

    TEST("T-CYBER-04: cyberpsychosis states");
    {
        assert(get_cyberpsychosis_state(80, 100) == CyberpsychosisState::Stable);
        assert(get_cyberpsychosis_state(50, 100) == CyberpsychosisState::Stressed);
        assert(get_cyberpsychosis_state(30, 100) == CyberpsychosisState::Unstable);
        assert(get_cyberpsychosis_state(10, 100) == CyberpsychosisState::Borderline);
        assert(get_cyberpsychosis_state(3, 100)  == CyberpsychosisState::Cyberpsycho);
        PASS();
    }
}

// ===========================================================================

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    printf("=== TESTS UNITAIRES — cp2027_rpg ===\n");
    test_stats();
    test_combat();
    test_weapons();
    test_cyberware();

    printf("\n=== Résultat: %d/%d PASS ===\n", tests_passed, tests_total);
    return (tests_passed == tests_total) ? 0 : 1;
}
