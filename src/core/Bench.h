#pragma once
// OWNER: M1. Planner benchmark helpers (CONTRACT, guide section 10.3).
#include "core/Types.h"
// Builds an n-room ring level with one patrolling guard, for planner timing.
void makeRingLevel(Level& lv, int n);
// Average milliseconds per planStealth call over 'reps' calls (builds its own danger map).
double timePlanner(const Level& lv, int reps);
