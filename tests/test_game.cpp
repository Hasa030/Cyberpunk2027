/**
 * Tests unitaires — cp2027_game
 * Projection isométrique, level loader, game state
 */
#include "cp2027/game/isometric.hpp"
#include "cp2027/game/game_state.hpp"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <set>
#include <string>

using namespace cp2027::game;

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
// ISOMETRIC
// ===========================================================================

static void test_isometric() {
    printf("\n== ISOMETRIC ==\n");
    TileMetrics m{64, 32};  // default metrics

    TEST("T-ISO-01: grid_to_iso(0,0) = (0,0)");
    {
        auto s = grid_to_isometric({0, 0}, m);
        assert(s.x == 0 && s.y == 0);
        PASS();
    }

    TEST("T-ISO-02: grid_to_iso(1,0) = (w/2, h/2)");
    {
        auto s = grid_to_isometric({1, 0}, m);
        assert(s.x == 32 && s.y == 16);
        PASS();
    }

    TEST("T-ISO-03: grid_to_iso(0,1) = (-w/2, h/2)");
    {
        auto s = grid_to_isometric({0, 1}, m);
        assert(s.x == -32 && s.y == 16);
        PASS();
    }

    TEST("T-ISO-04: grid_to_iso(1,1) = (0, h)");
    {
        auto s = grid_to_isometric({1, 1}, m);
        assert(s.x == 0 && s.y == 32);
        PASS();
    }

    TEST("T-ISO-05: manhattan((0,0),(3,4)) = 7");
    {
        assert(manhattan({0,0}, {3,4}) == 7);
        PASS();
    }

    TEST("T-ISO-06: manhattan symmetric");
    {
        assert(manhattan({2,5}, {7,1}) == manhattan({7,1}, {2,5}));
        PASS();
    }

    TEST("T-ISO-07: TileCoord equality");
    {
        TileCoord a{3, 7}, b{3, 7}, c{3, 8};
        assert(a == b);
        assert(a != c);
        PASS();
    }
}

// ===========================================================================
// LEVEL / GAME STATE
// ===========================================================================

static void test_gamestate() {
    printf("\n== GAME STATE ==\n");

    TEST("T-GS-01: theme_for_level correct");
    {
        // Street = levels 1-10
        assert(theme_for_level(1)  == LevelTheme::Street);
        assert(theme_for_level(10) == LevelTheme::Street);
        // Slums = levels 11-20
        assert(theme_for_level(11) == LevelTheme::Slums);
        assert(theme_for_level(20) == LevelTheme::Slums);
        // CorpLobby = 21-30
        assert(theme_for_level(21) == LevelTheme::CorpLobby);
        assert(theme_for_level(30) == LevelTheme::CorpLobby);
        // ServerFarm = 41-50
        assert(theme_for_level(41) == LevelTheme::ServerFarm);
        assert(theme_for_level(50) == LevelTheme::ServerFarm);
        // Core = 91-100
        assert(theme_for_level(91)  == LevelTheme::Core);
        assert(theme_for_level(100) == LevelTheme::Core);
        // zone_level helper
        assert(zone_level(1)  == 0);
        assert(zone_level(10) == 9);
        assert(zone_level(11) == 0);
        assert(zone_level(100) == 9);
        PASS();
    }

    TEST("T-GS-02: is_boss_level = level % 5");
    {
        assert(!is_boss_level(0));
        assert(!is_boss_level(1));
        assert(!is_boss_level(3));
        assert(!is_boss_level(4));
        assert(is_boss_level(5));
        assert(is_boss_level(10));
        assert(is_boss_level(15));
        assert(!is_boss_level(7));
        PASS();
    }

    TEST("T-GS-03: PERK_POOL has 12 entries");
    {
        assert(PERK_POOL_SIZE == 12);
        for (int i = 0; i < PERK_POOL_SIZE; ++i) {
            assert(PERK_POOL[i].name != nullptr && PERK_POOL[i].name[0] != 0);
            assert(PERK_POOL[i].value > 0);
        }
        PASS();
    }

    TEST("T-GS-04: 9 tile types defined");
    {
        // TileType::Floor=0 through Vent=8
        assert(static_cast<int>(TileType::Floor) == 0);
        assert(static_cast<int>(TileType::Vent) == 8);
        PASS();
    }

    TEST("T-GS-05: 8 game phases defined");
    {
        assert(static_cast<int>(GamePhase::Menu) == 0);
        assert(static_cast<int>(GamePhase::Defeat) == 7);
        PASS();
    }

    TEST("T-GS-06: 10 level themes defined");
    {
        assert(static_cast<int>(LevelTheme::Street)     == 0);
        assert(static_cast<int>(LevelTheme::Slums)      == 1);
        assert(static_cast<int>(LevelTheme::CorpLobby)  == 2);
        assert(static_cast<int>(LevelTheme::CorpOffice) == 3);
        assert(static_cast<int>(LevelTheme::ServerFarm) == 4);
        assert(static_cast<int>(LevelTheme::Sewer)      == 5);
        assert(static_cast<int>(LevelTheme::Military)   == 6);
        assert(static_cast<int>(LevelTheme::BioLab)     == 7);
        assert(static_cast<int>(LevelTheme::DeepGrid)   == 8);
        assert(static_cast<int>(LevelTheme::Core)       == 9);
        PASS();
    }

    TEST("T-GS-07: PerkEffect enum covers all types");
    {
        // Verify the 8 perk effect types
        assert(static_cast<int>(PerkEffect::MaxHP) == 0);
        assert(static_cast<int>(PerkEffect::Armor) == 1);
        assert(static_cast<int>(PerkEffect::AttackBonus) == 2);
        assert(static_cast<int>(PerkEffect::AccuracyBonus) == 3);
        assert(static_cast<int>(PerkEffect::RegenPerTick) == 4);
        assert(static_cast<int>(PerkEffect::AmmoCapacity) == 5);
        assert(static_cast<int>(PerkEffect::XpMultiplier) == 6);
        PASS();
    }

    TEST("T-GS-08: all 12 perks have distinct names");
    {
        std::set<std::string> names;
        for (int i = 0; i < PERK_POOL_SIZE; ++i)
            names.insert(std::string(PERK_POOL[i].name));
        assert(static_cast<int>(names.size()) == PERK_POOL_SIZE);
        PASS();
    }
}

// ===========================================================================

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    printf("=== TESTS UNITAIRES — cp2027_game ===\n");
    test_isometric();
    test_gamestate();

    printf("\n=== Résultat: %d/%d PASS ===\n", tests_passed, tests_total);
    return (tests_passed == tests_total) ? 0 : 1;
}
