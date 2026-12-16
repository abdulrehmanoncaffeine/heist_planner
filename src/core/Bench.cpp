// OWNER: M1. Planner benchmark: ring levels and timing. <chrono> is outside the lab manuals; it is only used to measure milliseconds.
#include <chrono>
#include <cmath>
#include "core/Bench.h"
#include "core/Level.h"
#include "core/DangerMap.h"
#include "core/Planner.h"

// Builds an n-room ring: room 0 START, n/2 VAULT, n-1 EXIT, one guard looping 1,2,...,n-1,0, maxTicks 100. n must be 4..64. O(n^2)
void makeRingLevel(Level& lv, int n)
{
    clearLevel(lv);
    if (n < 4)
        n = 4;
    if (n > MAX_ROOMS)
        n = MAX_ROOMS;
    lv.title = "Ring";
    lv.maxTicks = 100;
    lv.crackTicks = 1;
    lv.bagCapacity = 0;
    lv.nRooms = n;
    for (int i = 0; i < n; i++)
    {
        double a = 6.283185307179586 * i / n;
        Room& r = lv.rooms[i];
        r.id = i;
        r.name = "R" + std::to_string(i);
        r.x = (int)(450 + 300 * std::cos(a));
        r.y = (int)(360 + 200 * std::sin(a));
        if (i == 0)
            r.type = R_START;
        else if (i == n / 2)
            r.type = R_VAULT;
        else if (i == n - 1)
            r.type = R_EXIT;
        else
            r.type = R_NORMAL;
    }
    lv.startRoom = 0;
    lv.vaultRoom = n / 2;
    lv.exitRoom = n - 1;
    for (int i = 0; i < n; i++)
    {
        int j = (i + 1) % n;
        lv.adj[i].push_back(Edge{j, E_DOOR, 1, 0, 0, 0});
        lv.adj[j].push_back(Edge{i, E_DOOR, 1, 0, 0, 0});
    }
    lv.nGuards = 1;
    for (int k = 1; k < n; k++)
        lv.guards[0].loop.push_back(k);
    lv.guards[0].loop.push_back(0);
    computeHops(lv);
    computeKeyBits(lv);
}

// Average milliseconds per planStealth call over reps calls. O(reps * planner)
double timePlanner(const Level& lv, int reps)
{
    if (reps < 1)
        reps = 1;
    StaticForecast f(lv);
    DangerMap dm;
    dm.build(lv, f, 0);
    std::chrono::steady_clock::time_point a = std::chrono::steady_clock::now();
    for (int i = 0; i < reps; i++)
        planStealth(lv, dm, lv.startRoom, 0, 0, 0);
    std::chrono::steady_clock::time_point b = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(b - a).count() / reps;
}
