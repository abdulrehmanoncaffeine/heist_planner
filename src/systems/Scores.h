#pragma once
#include <string>
#include "ds/HashMap.h"
#include "ds/AVLTree.h"

struct ScoreRec { std::string player, level; int score, ticks, alerts; long long stamp; bool operator<(const ScoreRec& o) const; };

class Leaderboard {
public:
    Leaderboard();
    ~Leaderboard();
    Leaderboard(const Leaderboard&) = delete;
    Leaderboard& operator=(const Leaderboard&) = delete;
    bool load(const char* path);
    void submit(const ScoreRec& r);
    int  top(const std::string& level, ScoreRec* out, int n) const;
    int  rankOf(const std::string& level, const std::string& player) const;
    void reset(const std::string& level);
    int  runCount(const std::string& level) const;
    bool bestScore(const std::string& level, int& score) const;
    int  levelNames(std::string* out, int max) const;
private:
    HashMap<AVLTree<ScoreRec>*> trees_; std::string path_;
    AVLTree<ScoreRec>* treeFor(const std::string& level, bool create);
    const AVLTree<ScoreRec>* find(const std::string& level) const;
    void clearAll();
    void rewriteFile() const;
};