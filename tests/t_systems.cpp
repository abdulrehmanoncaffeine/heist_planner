#include <iostream>
#include <algorithm>
#include <cstdio>
#include <string>

int fails = 0;
#define CHECK(c) do { if (!(c)) { std::cout << "FAIL line " << __LINE__ << ": " << #c << std::endl; fails++; } } while (0)

#include "ds/HashMap.h"
#include "ds/AVLTree.h"
#include "ds/Sorting.h"
#include "systems/Auth.h"
#include "systems/Scores.h"
#include "systems/Loot.h"
#include "systems/Replay.h"
#include "systems/SortBench.h"

struct LessInt { bool operator()(int a, int b) const { return a < b; } };

static void testHashMap() {
    HashMap<int> m;
    for (int i = 0; i < 1000; i++) m.put("key" + std::to_string(i), i);
    CHECK(m.size() == 1000);
    bool allFound = true;
    for (int i = 0; i < 1000; i++) { int v = -1; if (!m.get("key" + std::to_string(i), v) || v != i) allFound = false; }
    CHECK(allFound);
    for (int i = 0; i < 500; i++) CHECK(m.remove("key" + std::to_string(i)));
    CHECK(m.size() == 500);
    CHECK(!m.remove("key0") && !m.contains("key10") && m.contains("key999"));
    std::string* ks = new std::string[600]; int c = m.keys(ks, 600); CHECK(c == 500);
    std::sort(ks, ks + c); bool unique = true; for (int i = 1; i < c; i++) if (ks[i] == ks[i - 1]) unique = false;
    CHECK(unique); delete[] ks;
    m.put("key999", 5); int v = 0; CHECK(m.get("key999", v) && v == 5 && m.size() == 500);
    m.clear(); CHECK(m.size() == 0);
}

static void testAuth() {
    const char* f = "t_users_tmp.txt"; std::remove(f);
    AuthService a; std::string err; User u;
    CHECK(a.load(f));
    CHECK(a.login("admin", "admin123", u, err) && u.role == ROLE_ADMIN);
    CHECK(a.registerUser("kez", "secret1", ROLE_MASTERMIND, "pet", err));
    CHECK(!a.registerUser("kez", "other11", ROLE_CHIEF, "pet", err));
    CHECK(!a.registerUser("ab", "secret1", ROLE_CHIEF, "pet", err));
    CHECK(!a.registerUser("newguy", "123", ROLE_CHIEF, "pet", err));
    CHECK(!a.registerUser("newguy", "secret1", ROLE_CHIEF, "no", err));
    CHECK(!a.registerUser("sneaky", "secret1", ROLE_ADMIN, "pet", err));
    CHECK(!a.login("kez", "wrong", u, err) && err == "wrong username or password");
    CHECK(!a.login("ghost", "secret1", u, err) && err == "wrong username or password");
    CHECK(a.login("kez", "secret1", u, err) && u.role == ROLE_MASTERMIND);
    CHECK(!a.recover("kez", "wrongword", "brandnew", err));
    CHECK(a.recover("kez", "pet", "brandnew", err));
    CHECK(!a.login("kez", "secret1", u, err) && a.login("kez", "brandnew", u, err));
    CHECK(a.ban("kez", true)); CHECK(!a.login("kez", "brandnew", u, err) && err == "this account is banned");
    CHECK(a.ban("kez", false) && a.setRole("kez", ROLE_CHIEF));
    CHECK(!a.ban("admin", true) && !a.removeUser("admin") && !a.setRole("admin", ROLE_CHIEF));
    AuthService b; CHECK(b.load(f));
    CHECK(b.login("kez", "brandnew", u, err) && u.role == ROLE_CHIEF);
    User list[10]; CHECK(b.listUsers(list, 10) == 2);
    CHECK(b.removeUser("kez") && b.listUsers(list, 10) == 1);
    std::remove(f);
}

template <class F> static void sortCase(F sorter, int* src, int n) {
    int* a = new int[n]; int* ref = new int[n];
    for (int i = 0; i < n; i++) { a[i] = src[i]; ref[i] = src[i]; }
    sorter(a, n); std::sort(ref, ref + n);
    bool same = true; for (int i = 0; i < n; i++) if (a[i] != ref[i]) same = false;
    CHECK(same); delete[] a; delete[] ref;
}

static void testSorting() {
    int sizes[7] = {0, 1, 2, 100, 100, 100, 100};
    for (int s = 0; s < 7; s++) {
        int n = sizes[s]; int* d = new int[n + 1];
        for (int i = 0; i < n; i++) {
            if (s == 4) d[i] = 7;
            else if (s == 5) d[i] = i;
            else if (s == 6) d[i] = n - i;
            else d[i] = (i * 37 + 11) % 101;
        }
        sortCase([](int* a, int m) { bubbleSort(a, m, LessInt()); }, d, n);
        sortCase([](int* a, int m) { insertionSort(a, m, LessInt()); }, d, n);
        sortCase([](int* a, int m) { selectionSort(a, m, LessInt()); }, d, n);
        sortCase([](int* a, int m) { mergeSort(a, m, LessInt()); }, d, n);
        sortCase([](int* a, int m) { quickSort(a, m, LessInt()); }, d, n);
        delete[] d;
    }
    int sorted[50]; for (int i = 0; i < 50; i++) sorted[i] = i;
    CHECK(bubbleSort(sorted, 50, LessInt()) == 49);
    CHECK(insertionSort(sorted, 50, LessInt()) == 49);
}

static void testAVL() {
    AVLTree<int> t; for (int i = 1; i <= 1000; i++) t.insert(i);
    CHECK(t.size() == 1000 && t.height() <= 14);
    int* out = new int[1000]; int c = t.toArray(out, 1000, true); CHECK(c == 1000);
    bool desc = true; for (int i = 1; i < c; i++) if (out[i - 1] < out[i]) desc = false;
    CHECK(desc && out[0] == 1000 && out[999] == 1);
    c = t.toArray(out, 5, false); CHECK(c == 5 && out[0] == 1 && out[4] == 5);
    delete[] out; t.clear(); CHECK(t.size() == 0 && t.height() == 0);
}

static void testLeaderboard() {
    const char* f = "t_scores_tmp.txt"; std::remove(f);
    {
        Leaderboard lb; CHECK(lb.load(f));
        lb.submit(ScoreRec{"kez", "Tut", 710, 6, 0, 1765900000LL});
        lb.submit(ScoreRec{"ali", "Tut", 500, 8, 1, 1765900100LL});
        lb.submit(ScoreRec{"zed", "Tut", 710, 6, 0, 1765900200LL});
        lb.submit(ScoreRec{"amy", "Tut", 710, 6, 0, 1765900000LL});
        lb.submit(ScoreRec{"bob", "Other", 300, 9, 2, 1765900300LL});
        ScoreRec t[10]; int c = lb.top("Tut", t, 10);
        CHECK(c == 4 && t[0].player == "amy" && t[1].player == "kez" && t[2].player == "zed" && t[3].player == "ali");
        CHECK(lb.top("Tut", t, 2) == 2 && lb.top("Nope", t, 2) == 0);
        CHECK(lb.rankOf("Tut", "ali") == 4 && lb.rankOf("Tut", "ghost") == -1 && lb.rankOf("Nope", "kez") == -1);
        int best = 0; CHECK(lb.bestScore("Tut", best) && best == 710 && lb.runCount("Tut") == 4 && !lb.bestScore("Nope", best));
    }
    {
        Leaderboard lb; CHECK(lb.load(f));
        ScoreRec t[10]; int c = lb.top("Tut", t, 10);
        CHECK(c == 4 && t[0].player == "amy" && t[3].player == "ali" && lb.top("Other", t, 10) == 1);
        lb.reset("Tut"); CHECK(lb.top("Tut", t, 10) == 0 && lb.top("Other", t, 10) == 1);
    }
    {
        Leaderboard lb; CHECK(lb.load(f));
        ScoreRec t[10]; CHECK(lb.top("Tut", t, 10) == 0 && lb.top("Other", t, 10) == 1);
    }
    std::remove(f);
}

static void setLoot(Level& lv, int idx, const char* name, int value, int weight) { lv.loot[idx].name = name; lv.loot[idx].value = value; lv.loot[idx].weight = weight; }

static void testLoot() {
    static Level lv; lv.nLoot = 3; lv.bagCapacity = 8;
    setLoot(lv, 0, "Gold_Bars", 290, 6); setLoot(lv, 1, "Cash_Bundles", 150, 3); setLoot(lv, 2, "Diamonds", 250, 2);
    LootResult g = lootGreedy(lv), e = lootExact(lv);
    CHECK(g.value == 400 && g.weight == 5);
    CHECK(e.value == 540 && e.weight == 8 && e.take[0] && !e.take[1] && e.take[2]);
    lv.nLoot = 4; lv.bagCapacity = 10;
    setLoot(lv, 0, "Gold_Bars", 330, 7); setLoot(lv, 1, "Diamonds", 260, 2); setLoot(lv, 2, "Bonds", 180, 3); setLoot(lv, 3, "Cash_Bundles", 120, 4);
    g = lootGreedy(lv); e = lootExact(lv);
    CHECK(g.value == 560 && e.value == 590);
    lv.nLoot = 0;
    g = lootGreedy(lv); e = lootExact(lv);
    CHECK(g.value == 0 && e.value == 0 && g.weight == 0 && e.weight == 0);
}

static void testReplay() {
    const char* f = "t_replay_tmp.txt";
    PlayerAction acts[5] = {{A_WAIT, 0}, {A_MOVE, 1}, {A_MOVE, 4}, {A_MOVE, 3}, {A_CRACK, 0}};
    CHECK(saveReplay(f, "Tutorial_Quiet_Night", 540, acts, 5));
    std::string lvl; int loot = 0, n = 0; PlayerAction back[10];
    CHECK(loadReplay(f, lvl, loot, back, n, 10) && lvl == "Tutorial_Quiet_Night" && loot == 540 && n == 5);
    bool same = true; for (int i = 0; i < 5; i++) if (back[i].type != acts[i].type || back[i].arg != acts[i].arg) same = false;
    CHECK(same);
    CHECK(!loadReplay(f, lvl, loot, back, n, 3) && n == 0);
    CHECK(!loadReplay("no_such_replay_file.txt", lvl, loot, back, n, 10));
    CHECK(!saveReplay(f, "bad name", 1, acts, 5));
    { FILE* h = fopen(f, "w"); fputs("REPLAY X\nLOOT 1\nACTIONS 3\n0 WAIT 0\n1 MOVE 2\n", h); fclose(h); }
    CHECK(!loadReplay(f, lvl, loot, back, n, 10));
    { FILE* h = fopen(f, "w"); fputs("REPLAY X\nLOOT 1\nACTIONS 1\n0 FLY 0\n", h); fclose(h); }
    CHECK(!loadReplay(f, lvl, loot, back, n, 10));
    { FILE* h = fopen(f, "w"); fputs("REPLAY X\nLOOT 1\nACTIONS 1\n0 WAIT 0\n1 WAIT 0\n", h); fclose(h); }
    CHECK(!loadReplay(f, lvl, loot, back, n, 10));
    std::remove(f);
}

static void testSortBench() {
    SortStat s[5]; CHECK(runSortBench(500, s) == 5);
    CHECK(s[0].comparisons > s[3].comparisons && s[1].comparisons > s[4].comparisons);
    CHECK(runSortBench(0, s) == 0);
    for (int n = 100; n <= 5000; n *= 5) {
        runSortBench(n, s);
        std::cout << "n=" << n;
        for (int i = 0; i < 5; i++) std::cout << "  " << s[i].name << " " << s[i].comparisons << " cmp " << s[i].ms << " ms";
        std::cout << std::endl;
    }
}

int main() {
    testHashMap(); testAuth(); testSorting(); testAVL(); testLeaderboard(); testLoot(); testReplay(); testSortBench();
    if (fails == 0) std::cout << "ALL PASSED" << std::endl;
    return fails;
}