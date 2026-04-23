#include "cp2027/game/meta_save.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#ifdef _WIN32
#include <direct.h>
#define make_dir(p) _mkdir(p)
#else
#include <sys/stat.h>
#define make_dir(p) mkdir((p), 0755)
#endif

namespace cp2027::game {

static std::string save_path() {
    const char* home = std::getenv("HOME");
    if (!home) home = "/tmp";
    std::string dir = std::string(home) + "/.config/cyberpunk2027";
    make_dir(dir.c_str());
    return dir + "/meta.dat";
}

bool MetaSave::has_unlock(int id) const {
    return std::find(unlocked.begin(), unlocked.end(), id) != unlocked.end();
}
int MetaSave::total_bonus_hp() const {
    int t = 0;
    for (int i = 0; i < META_UNLOCK_COUNT; ++i)
        if (has_unlock(META_UNLOCKS[i].id)) t += META_UNLOCKS[i].bonus_hp;
    return t;
}
int MetaSave::total_bonus_armor() const {
    int t = 0;
    for (int i = 0; i < META_UNLOCK_COUNT; ++i)
        if (has_unlock(META_UNLOCKS[i].id)) t += META_UNLOCKS[i].bonus_armor;
    return t;
}
bool MetaSave::has_free_perk() const {
    for (int i = 0; i < META_UNLOCK_COUNT; ++i)
        if (META_UNLOCKS[i].free_perk && has_unlock(META_UNLOCKS[i].id)) return true;
    return false;
}
bool MetaSave::has_free_cyberware() const {
    for (int i = 0; i < META_UNLOCK_COUNT; ++i)
        if (META_UNLOCKS[i].free_cyberware && has_unlock(META_UNLOCKS[i].id)) return true;
    return false;
}
bool MetaSave::has_perk_overdrive() const {
    for (int i = 0; i < META_UNLOCK_COUNT; ++i)
        if (META_UNLOCKS[i].perk_overdrive && has_unlock(META_UNLOCKS[i].id)) return true;
    return false;
}
bool MetaSave::has_assault_start()  const { return has_unlock(3); }
bool MetaSave::has_alpha_loadout()  const { return has_unlock(8); }

void MetaSave::load() {
    std::ifstream f(save_path());
    if (!f) return;
    std::string line;
    while (std::getline(f, line)) {
        std::istringstream ss(line);
        std::string key; ss >> key;
        if      (key == "runs")    ss >> total_runs;
        else if (key == "best")    ss >> best_level;
        else if (key == "kills")   ss >> total_kills;
        else if (key == "rep")     ss >> rep;
        else if (key == "unlocks") { int id; while (ss >> id) unlocked.push_back(id); }
    }
}

void MetaSave::save() const {
    std::ofstream f(save_path());
    if (!f) return;
    f << "runs "   << total_runs  << "\n";
    f << "best "   << best_level  << "\n";
    f << "kills "  << total_kills << "\n";
    f << "rep "    << rep         << "\n";
    f << "unlocks";
    for (int id : unlocked) f << " " << id;
    f << "\n";
}

int MetaSave::compute_rep(int level_reached, int kills, bool victory) const {
    int r = std::max(5, (level_reached - 1) * 15 + kills * 3);
    if (victory) r += 2000;
    return r;
}

void MetaSave::record_run(int level_reached, int kills, bool victory) {
    ++total_runs;
    if (level_reached > best_level) best_level = level_reached;
    total_kills += kills;
    rep += compute_rep(level_reached, kills, victory);
    save();
}

bool MetaSave::purchase(int unlock_id) {
    if (unlock_id < 0 || unlock_id >= META_UNLOCK_COUNT) return false;
    if (has_unlock(unlock_id)) return false;
    const auto& u = META_UNLOCKS[unlock_id];
    if (rep < u.rep_cost) return false;
    rep -= u.rep_cost;
    unlocked.push_back(unlock_id);
    save();
    return true;
}

}  // namespace cp2027::game
