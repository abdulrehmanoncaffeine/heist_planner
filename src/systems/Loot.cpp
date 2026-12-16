#include<chrono>
#include "systems/Loot.h"
#include "ds/MaxHeap.h"

struct LootIdx {
    int i, value, weight;
    bool operator<(const LootIdx& o) const {
        return (long long)value * o.weight < (long long)o.value * weight;
    }
};

static void clearRes(LootResult& r) { r.value = 0; r.weight = 0; r.steps = 0; r.ms = 0; for (int k = 0; k < MAX_LOOT; k++) r.take[k] = false; }

LootResult lootGreedy(const Level& lv) {
    auto t0 = std::chrono::steady_clock::now(); LootResult r; clearRes(r);
    MaxHeap<LootIdx> h; for (int k = 0; k < lv.nLoot; k++) h.push(LootIdx{k, lv.loot[k].value, lv.loot[k].weight});
    while (!h.empty()) {
        LootIdx x = h.pop(); r.steps++;
        if (r.weight + x.weight <= lv.bagCapacity) { r.weight += x.weight; r.value += x.value; r.take[x.i] = true; }
    }
    r.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return r;
}

static void best(const Level& lv, int i, int w, int v, bool* cur, LootResult& r) {
    r.steps++;
    if (i == lv.nLoot) {
        if (v > r.value) { r.value = v; r.weight = w; for (int k = 0; k < lv.nLoot; k++) r.take[k] = cur[k]; }
        return;
    }
    if (w + lv.loot[i].weight <= lv.bagCapacity) { cur[i] = true; best(lv, i + 1, w + lv.loot[i].weight, v + lv.loot[i].value, cur, r); }
    cur[i] = false; best(lv, i + 1, w, v, cur, r);
}

LootResult lootExact(const Level& lv) {
    auto t0 = std::chrono::steady_clock::now(); LootResult r; clearRes(r); r.value = -1;
    bool cur[MAX_LOOT]; for (int k = 0; k < MAX_LOOT; k++) cur[k] = false;
    best(lv, 0, 0, 0, cur, r); if (r.value < 0) r.value = 0;
    r.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return r;
}