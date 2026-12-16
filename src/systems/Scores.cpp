#include "systems/Scores.h"
#include <fstream>

bool ScoreRec::operator<(const ScoreRec& o) const {
    if (score != o.score) return score < o.score;
    if (stamp != o.stamp) return stamp > o.stamp;
    return player > o.player;
}

Leaderboard::Leaderboard() {}
Leaderboard::~Leaderboard() { clearAll(); }

void Leaderboard::clearAll() {
    int n = trees_.size();
    if (n > 0) {
        std::string* ks = new std::string[n]; int m = trees_.keys(ks, n);
        for (int i = 0; i < m; i++) { AVLTree<ScoreRec>* t = NULL; if (trees_.get(ks[i], t)) delete t; }
        delete[] ks;
    }
    trees_.clear();
}

AVLTree<ScoreRec>* Leaderboard::treeFor(const std::string& level, bool create) {
    AVLTree<ScoreRec>* t = NULL;
    if (trees_.get(level, t)) return t;
    if (!create) return NULL;
    t = new AVLTree<ScoreRec>(); trees_.put(level, t); return t;
}

const AVLTree<ScoreRec>* Leaderboard::find(const std::string& level) const {
    AVLTree<ScoreRec>* t = NULL;
    if (!trees_.get(level, t)) return NULL;
    return t;
}

bool Leaderboard::load(const char* path) {
    path_ = path; clearAll();
    std::ifstream f(path);
    if (!f.is_open()) return true;
    std::string level, player; int score, ticks, alerts; long long stamp;
    while (f >> level >> player >> score >> ticks >> alerts >> stamp) {
        ScoreRec r{player, level, score, ticks, alerts, stamp};
        treeFor(level, true)->insert(r);
    }
    return true;
}

void Leaderboard::submit(const ScoreRec& r) {
    treeFor(r.level, true)->insert(r);
    if (path_.empty()) return;
    std::ofstream f(path_.c_str(), std::ios::app);
    if (f.is_open()) f << r.level << ' ' << r.player << ' ' << r.score << ' ' << r.ticks << ' ' << r.alerts << ' ' << r.stamp << "\n";
}

int Leaderboard::top(const std::string& level, ScoreRec* out, int n) const {
    const AVLTree<ScoreRec>* t = find(level);
    if (t == NULL || n <= 0 || t->size() == 0) return 0;
    int sz = t->size(); ScoreRec* all = new ScoreRec[sz];
    int got = t->toArray(all, sz, true);
    int c = 0; while (c < got && c < n) { out[c] = all[c]; c++; }
    delete[] all; return c;
}

int Leaderboard::rankOf(const std::string& level, const std::string& player) const {
    const AVLTree<ScoreRec>* t = find(level);
    if (t == NULL || t->size() == 0) return -1;
    int sz = t->size(); ScoreRec* all = new ScoreRec[sz];
    int got = t->toArray(all, sz, true); int rank = -1;
    for (int i = 0; i < got; i++) if (all[i].player == player) { rank = i + 1; break; }
    delete[] all; return rank;
}

void Leaderboard::rewriteFile() const {
    if (path_.empty()) return;
    std::ofstream f(path_.c_str()); if (!f.is_open()) return;
    int n = trees_.size(); if (n == 0) return;
    std::string* ks = new std::string[n]; int m = trees_.keys(ks, n);
    for (int i = 0; i < m; i++) {
        const AVLTree<ScoreRec>* t = find(ks[i]); if (t == NULL || t->size() == 0) continue;
        int sz = t->size(); ScoreRec* all = new ScoreRec[sz]; int got = t->toArray(all, sz, false);
        for (int k = 0; k < got; k++) f << all[k].level << ' ' << all[k].player << ' ' << all[k].score << ' ' << all[k].ticks << ' ' << all[k].alerts << ' ' << all[k].stamp << "\n";
        delete[] all;
    }
    delete[] ks;
}

void Leaderboard::reset(const std::string& level) {
    AVLTree<ScoreRec>* t = treeFor(level, false); if (t == NULL) return;
    t->clear(); rewriteFile();
}

int Leaderboard::runCount(const std::string& level) const {
    const AVLTree<ScoreRec>* t = find(level); if (t == NULL) return 0;
    return t->size();
}

bool Leaderboard::bestScore(const std::string& level, int& score) const {
    ScoreRec one; if (top(level, &one, 1) < 1) return false;
    score = one.score; return true;
}

int Leaderboard::levelNames(std::string* out, int max) const { return trees_.keys(out, max); }