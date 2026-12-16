#pragma once
// OWNER: M1. Planner and baselines (CONTRACT, guide section 10.3).
#include "core/Types.h"
#include "core/DangerMap.h"

// act STARTS at 'tick'; toRoom = destination for MOVE, current room for WAIT and CRACK
struct PlanStep
{
    int tick;
    ActionType act;
    int toRoom;
};

struct Plan
{
    bool ok;
    int nSteps;
    PlanStep steps[MAX_TICKS + 4];
    int totalCost, endTick;
};

// Time-expanded Dijkstra over states (room, tick, keyMask, cracked): cheapest safe schedule, or ok = false (NO SAFE ROUTE).
Plan planStealth(const Level& lv, const DangerMap& dm, int room0, int t0, int mask0, int cracked0);
// Fewest rooms start -> vault -> crack -> exit; ignores guards, cameras and keys.
Plan planBFS(const Level& lv, int room0, int t0, int cracked0);
// Lowest static cost (ticks + 3*noise + risk) start -> vault -> crack -> exit; ignores guards and cameras (keys too).
Plan planPlainDijkstra(const Level& lv, int room0, int t0, int cracked0);
// Replays a plan against the danger map: -1 if safe, else the first tick at which a rule breaks.
int firstCatchTick(const Level& lv, const DangerMap& dm, const Plan& p, int room0, int t0, int mask0);
// Prints the plan in the console format used by the tests ("PLAN OK cost=6 endTick=6" then one line per step).
void printPlan(const Level& lv, const Plan& p);
