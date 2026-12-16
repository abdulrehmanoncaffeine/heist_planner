#include "systems/Replay.h"
#include <fstream>

static const char* ACT_NAME[6] = {"WAIT", "MOVE", "CRACK", "EMP", "DISGUISE", "NOISE"};
static int actIndex(const std::string& s) { for (int i = 0; i < 6; i++) if (s == ACT_NAME[i]) return i; return -1; }

bool saveReplay(const char* path, const std::string& level, int lootValue, const PlayerAction* acts, int n) {
    if (n < 0 || level.empty() || (n > 0 && acts == NULL)) return false;
    for (size_t i = 0; i < level.size(); i++) if (level[i] == ' ' || level[i] == '\t' || level[i] == '\n') return false;
    for (int i = 0; i < n; i++) { int t = (int)acts[i].type; if (t < 0 || t > 5) return false; }
    std::ofstream f(path); if (!f.is_open()) return false;
    f << "REPLAY " << level << "\n" << "LOOT " << lootValue << "\n" << "ACTIONS " << n << "\n";
    for (int i = 0; i < n; i++) f << i << ' ' << ACT_NAME[(int)acts[i].type] << ' ' << acts[i].arg << "\n";
    f.close(); return !f.fail();
}

bool loadReplay(const char* path, std::string& level, int& lootValue, PlayerAction* acts, int& n, int maxN) {
    n = 0;
    if (acts == NULL || maxN < 0) return false;
    std::ifstream f(path); if (!f.is_open()) return false;
    std::string tag, name; int loot = 0, cnt = 0;
    if (!(f >> tag >> name) || tag != "REPLAY") return false;
    if (!(f >> tag >> loot) || tag != "LOOT") return false;
    if (!(f >> tag >> cnt) || tag != "ACTIONS") return false;
    if (cnt < 0 || cnt > maxN) return false;
    for (int i = 0; i < cnt; i++) {
        int t = 0, arg = 0; std::string ty;
        if (!(f >> t >> ty >> arg)) return false;
        int ai = actIndex(ty);
        if (t != i || ai < 0) return false;
        acts[i].type = (ActionType)ai; acts[i].arg = arg;
    }
    std::string extra; if (f >> extra) return false;
    level = name; lootValue = loot; n = cnt; return true;
}