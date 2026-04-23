#pragma once
#include <vector>
#include <string>

namespace cp2027::game {

// ─── Unlock nodes (acheté une fois avec des REP) ─────────────────────────────
struct MetaUnlock {
    int         id;
    const char* name;
    const char* description;
    int         rep_cost;
    int         bonus_hp;
    int         bonus_armor;
    bool        free_perk;
    bool        free_cyberware;
    bool        assault_start;
    bool        perk_overdrive;
    bool        alpha_loadout;
};

constexpr MetaUnlock META_UNLOCKS[] = {
    {0,"BIO-CACHE I",     "+15 HP de depart",            150, 15, 0,false,false,false,false,false},
    {1,"SUBDERMAL LINER", "+2 SP Armure de depart",       250,  0, 2,false,false,false,false,false},
    {2,"NEURAL CACHE",    "1 perk gratuit par run",        350,  0, 0, true,false,false,false,false},
    {3,"ASSAULT PROTOCOL","Assault Rifle disponible",      500,  0, 0,false,false, true,false,false},
    {4,"BIO-CACHE II",    "+25 HP supplementaires",        700, 25, 0,false,false,false,false,false},
    {5,"CHROME VEINS",    "1 cyberware gratuit par run",   900,  0, 0,false, true,false,false,false},
    {6,"BALLISTIC WEAVE", "+4 SP Armure supplementaires", 1100,  0, 4,false,false,false,false,false},
    {7,"PERK OVERDRIVE",  "Perk bonus auto par niveau",   1400,  0, 0,false,false,false, true,false},
    {8,"ALPHA LOADOUT",   "Arme T2 + cyberware de depart",2000,  0, 0,false, true,false,false, true},
};
constexpr int META_UNLOCK_COUNT = 9;

// ─── Donnees persistantes inter-runs ────────────────────────────────────────
struct MetaSave {
    int total_runs  = 0;
    int best_level  = 0;
    int total_kills = 0;
    int rep         = 0;
    std::vector<int> unlocked;

    bool has_unlock(int id)      const;
    int  total_bonus_hp()        const;
    int  total_bonus_armor()     const;
    bool has_free_perk()         const;
    bool has_free_cyberware()    const;
    bool has_perk_overdrive()    const;
    bool has_assault_start()     const;
    bool has_alpha_loadout()     const;

    void load();
    void save() const;
    bool purchase(int unlock_id);
    void record_run(int level_reached, int kills, bool victory);
    int  compute_rep(int level_reached, int kills, bool victory) const;
};

}  // namespace cp2027::game
