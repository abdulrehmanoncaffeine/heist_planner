// M1: danger map, planner, baselines tests (guide section 19.3 tests 2, 4, 6, 7, 8 (planner half), 9 (planner half)). Run from the project root.
// Test 3 (the plan run inside M2's Simulation) is added here once src/sim exists.
#include <iostream>
int fails = 0;
#define CHECK(c) do { if (!(c)) { std::cout << "FAIL line " << __LINE__ << ": " << #c << std::endl; fails++; } } while (0)
#include "core/Level.h"
#include "core/DangerMap.h"
#include "core/Planner.h"
#include "core/Bench.h"

static Level lv; // static: a Level is big and must never be copied
static DangerMap dm;

// Loads a level and builds the static danger map; false if the load fails. O(load + build)
static bool setup(const char* path)
{
    std::string err;
    if (!loadLevel(path, lv, err))
    {
        std::cout << path << ": " << err << std::endl;
        fails++;
        return false;
    }
    StaticForecast f(lv);
    dm.build(lv, f, 0);
    return true;
}

// Appends one step to a hand-made plan. O(1)
static void addStep(Plan& p, int tick, ActionType act, int toRoom)
{
    p.steps[p.nSteps++] = PlanStep{tick, act, toRoom};
}

// An empty plan marked ok, ready for addStep. O(1)
static Plan handPlan()
{
    Plan p;
    p.ok = true;
    p.nSteps = 0;
    p.totalCost = 0;
    p.endTick = 0;
    return p;
}

// Runs the danger map, planner, baseline, key, noise, vent and ring checks and prints ALL PASSED or the failing lines.
int main()
{
    // ---- test 2: danger map of the tutorial (guide section 19.2)
    if (setup("data/levels/tutorial.txt"))
    {
        const char* grid[6] = {"............", "XX..X.XX..X.", "..XX....XX..", "............", ".....X.....X", "............"}; // Lobby Hall Office Vault Server Roof
        for (int r = 0; r < 6; r++)
            for (int t = 0; t < 12; t++)
            {
                bool want = (grid[r][t] == 'X');
                CHECK(dm.seen[r][t] == want);
            }
        StaticForecast f(lv);
        CHECK(f.guardRoomAt(0, 0) == 1);
        CHECK(f.guardRoomAt(0, 2) == 2);
        CHECK(f.guardRoomAt(0, 5) == 4);
        CHECK(f.guardRoomAt(0, 6) == 1);
        CHECK(dm.crosses(1, 2, 3));
        CHECK(!dm.crosses(0, 1, 1));
        for (int t = 0; t < TICK_CAP; t++)
            CHECK(!dm.seen[0][t]);
        CHECK(dm.heard(lv, 0, 1, 0));
        CHECK(!dm.heard(lv, 5, 1, 0)); // a guard in the Hall is 1 hop from the Lobby, 3 from the Roof
        // ---- the planner on the tutorial: exact plan of guide section 5
        Plan p = planStealth(lv, dm, lv.startRoom, 0, 0, 0);
        CHECK(p.ok);
        CHECK(p.totalCost == 6);
        CHECK(p.endTick == 6);
        CHECK(p.nSteps == 6);
        ActionType wantAct[6] = {A_WAIT, A_MOVE, A_MOVE, A_MOVE, A_CRACK, A_MOVE};
        int wantRoom[6] = {0, 1, 4, 3, 3, 5};
        for (int i = 0; i < p.nSteps && i < 6; i++)
        {
            CHECK(p.steps[i].tick == i);
            CHECK(p.steps[i].act == wantAct[i]);
            CHECK(p.steps[i].toRoom == wantRoom[i]);
        }
        CHECK(firstCatchTick(lv, dm, p, 0, 0, 0) == -1);
        std::cout << "--- tutorial plan (expected: PLAN OK cost=6 endTick=6, WAIT, Hall, Server, Vault, CRACK, Roof)" << std::endl;
        printPlan(lv, p);
        // ---- test 4: baselines are both caught at tick 1
        Plan b = planBFS(lv, 0, 0, 0);
        Plan d = planPlainDijkstra(lv, 0, 0, 0);
        CHECK(b.ok && d.ok);
        CHECK(firstCatchTick(lv, dm, b, 0, 0, 0) == 1);
        CHECK(firstCatchTick(lv, dm, d, 0, 0, 0) == 1);
        CHECK(b.steps[0].act == A_MOVE && b.steps[0].toRoom == 1);
        CHECK(b.endTick == 5); // Lobby, Hall, x, Vault, crack, Roof
        // ---- replanning from a running game (step 8): standing in the Hall at tick 2, and standing in the Vault cracked at tick 5
        static DangerMap dm2;
        StaticForecast f2(lv);
        dm2.build(lv, f2, 2);
        Plan r1 = planStealth(lv, dm2, 1, 2, 0, 0);
        CHECK(r1.ok && r1.totalCost == 4 && r1.endTick == 6 && r1.steps[0].tick == 2);
        dm2.build(lv, f2, 5);
        Plan r2 = planStealth(lv, dm2, 3, 5, 0, 1);
        CHECK(r2.ok && r2.nSteps == 1 && r2.steps[0].toRoom == 5 && r2.endTick == 6);
        // bad starts are refused, not crashed on
        CHECK(!planStealth(lv, dm, 99, 0, 0, 0).ok);
        CHECK(!planStealth(lv, dm, 1, 0, 0, 0).ok); // room 1 is unsafe at tick 0
        CHECK(!planStealth(lv, dm, 0, 999, 0, 0).ok);
        CHECK(!planStealth(lv, dm, 0, 0, 99, 0).ok);
        CHECK(!planStealth(lv, dm, 0, 0, 0, 5).ok);
        Plan bad = p;
        bad.steps[1].toRoom = 5;
        CHECK(firstCatchTick(lv, dm, bad, 0, 0, 0) == 1); // Hall -> Roof: no such corridor, reported at its tick
        // the swap rule route from guide section 5 is caught by firstCatchTick: WAIT, Hall, WAIT, Office
        Plan sw = handPlan();
        addStep(sw, 0, A_WAIT, 0);
        addStep(sw, 1, A_MOVE, 1);
        addStep(sw, 2, A_WAIT, 1);
        addStep(sw, 3, A_MOVE, 2);
        CHECK(firstCatchTick(lv, dm, sw, 0, 0, 0) == 4);
        // illegal steps: CRACK outside the vault is reported at its tick; a plan that runs out of time is reported at maxTicks + 1
        Plan cr = handPlan();
        addStep(cr, 0, A_CRACK, 0);
        CHECK(firstCatchTick(lv, dm, cr, 0, 0, 0) == 0);
        Plan lg = handPlan();
        for (int i = 0; i < lv.maxTicks + 3; i++)
            addStep(lg, i, A_WAIT, 0); // the Lobby is always safe
        CHECK(firstCatchTick(lv, dm, lg, 0, 0, 0) == lv.maxTicks + 1);
        CHECK(firstCatchTick(lv, dm, p, 99, 0, 0) == 0); // invalid start room
    }
    // ---- a 10-tick crack that ends near tick 120: the plan must still check as safe
    {
        static Level lc;
        std::string err;
        CHECK(loadLevel("data/levels/tutorial.txt", lc, err));
        lc.maxTicks = MAX_TICKS;
        lc.crackTicks = 10;
        StaticForecast fc(lc);
        static DangerMap dc;
        dc.build(lc, fc, 0);
        Plan q = planStealth(lc, dc, lc.startRoom, 104, 0, 0);
        CHECK(q.ok);
        CHECK(q.endTick <= MAX_TICKS);
        CHECK(firstCatchTick(lc, dc, q, lc.startRoom, 104, 0) == -1);
    }
    // ---- test 6: a guard that never leaves the Hall: no safe route
    if (setup("tests/data/stuck_guard.txt"))
    {
        Plan p = planStealth(lv, dm, 0, 0, 0, 0);
        CHECK(!p.ok);
        CHECK(p.nSteps == 0);
        printPlan(lv, p);
    }
    // ---- level 1: keys, vent, camera, noise together
    if (setup("data/levels/level1.txt"))
    {
        Plan p = planStealth(lv, dm, 0, 0, 0, 0);
        CHECK(p.ok);
        CHECK(p.totalCost <= 28);
        CHECK(p.endTick == 26);
        CHECK(firstCatchTick(lv, dm, p, 0, 0, 0) == -1);
        int keyStep = -1, doorStep = -1;
        for (int i = 0; i < p.nSteps; i++)
        {
            if (p.steps[i].act == A_MOVE && p.steps[i].toRoom == 5 && keyStep < 0)
                keyStep = i;
            if (p.steps[i].act == A_MOVE && p.steps[i].toRoom == 7)
                doorStep = i;
        }
        CHECK(keyStep >= 0 && doorStep > keyStep); // the Manager's Office (key) is visited before the vault door
        bool vent = false;
        for (int i = 0; i + 1 < p.nSteps; i++)
            if (p.steps[i].act == A_MOVE && p.steps[i].toRoom == 5 && p.steps[i + 1].tick == p.steps[i].tick + 2)
                vent = true;
        CHECK(vent); // the vent move leaves a 2-tick gap before the next step
        std::cout << "--- level 1 plan cost " << p.totalCost << ", ends at tick " << p.endTick << std::endl;
    }
    // ---- test 7: keys
    if (setup("tests/data/keys.txt"))
    {
        Plan p = planStealth(lv, dm, 0, 0, 0, 0);
        CHECK(p.ok);
        CHECK(p.nSteps == 6);
        CHECK(p.steps[1].toRoom == 3 && p.steps[2].toRoom == 1 && p.steps[3].toRoom == 2); // A, B (key), A, Vault
        CHECK(firstCatchTick(lv, dm, p, 0, 0, 0) == -1);
        Plan nokey = planBFS(lv, 0, 0, 0);
        CHECK(firstCatchTick(lv, dm, nokey, 0, 0, 0) == 1); // BFS skips the key: the locked door is reported at the tick the move starts (1)
    }
    if (setup("tests/data/keys_unreachable.txt"))
        CHECK(!planStealth(lv, dm, 0, 0, 0, 0).ok); // the key lies beyond the locked door
    // ---- test 8 (planner half): noise
    if (setup("tests/data/noise_silent.txt"))
    {
        Plan p = planStealth(lv, dm, 0, 0, 0, 0);
        CHECK(p.ok);
        CHECK(p.steps[0].act == A_MOVE && p.steps[0].tick == 0);
    }
    if (setup("tests/data/noise.txt"))
    {
        Plan p = planStealth(lv, dm, 0, 0, 0, 0);
        CHECK(p.ok);
        CHECK(p.steps[0].act == A_WAIT);
        int firstMove = -1;
        for (int i = 0; i < p.nSteps; i++)
            if (p.steps[i].act == A_MOVE)
            {
                firstMove = p.steps[i].tick;
                break;
            }
        CHECK(firstMove == 2);
        CHECK(firstCatchTick(lv, dm, p, 0, 0, 0) == -1);
        Plan rushed = planBFS(lv, 0, 0, 0);
        CHECK(firstCatchTick(lv, dm, rushed, 0, 0, 0) == 1); // creaky door heard at arrival
    }
    // ---- test 9 (planner half): vent
    if (setup("tests/data/vent.txt"))
    {
        Plan p = planStealth(lv, dm, 0, 0, 0, 0);
        CHECK(p.ok);
        CHECK(p.steps[0].act == A_MOVE && p.steps[0].toRoom == 2);
        CHECK(p.steps[1].tick == 2);
        CHECK(p.totalCost == 6);
        CHECK(firstCatchTick(lv, dm, p, 0, 0, 0) == -1);
    }
    // ---- ring levels (benchmark, requirement 5.8)
    int sizes[3] = {10, 30, 60};
    for (int i = 0; i < 3; i++)
    {
        makeRingLevel(lv, sizes[i]);
        StaticForecast f(lv);
        dm.build(lv, f, 0);
        CHECK(lv.nRooms == sizes[i]);
        CHECK(lv.hop[0][sizes[i] / 2] == sizes[i] / 2);
        Plan p = planStealth(lv, dm, 0, 0, 0, 0);
        CHECK(p.ok);
        CHECK(p.totalCost == sizes[i]); // the guard is never in the way of the shortest walk around the ring
        CHECK(firstCatchTick(lv, dm, p, 0, 0, 0) == -1);
        double ms = timePlanner(lv, 3);
        CHECK(ms >= 0.0);
        std::cout << "ring " << sizes[i] << " rooms: cost " << p.totalCost << ", " << ms << " ms per plan" << std::endl;
    }
    makeRingLevel(lv, 1000);
    CHECK(lv.nRooms == MAX_ROOMS);
    makeRingLevel(lv, 2);
    CHECK(lv.nRooms == 4); // sizes are clamped, not crashed on
    if (fails == 0)
        std::cout << "ALL PASSED" << std::endl;
    return fails;
}
