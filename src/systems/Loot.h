#pragma once
#include "core/Types.h"

struct LootResult { bool take[MAX_LOOT]; int value, weight; long long steps; double ms; };
LootResult lootGreedy(const Level& lv);
LootResult lootExact(const Level& lv);