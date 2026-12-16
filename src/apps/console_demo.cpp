// OWNER: M1 (engine-only demo, no SFML). Loads a level, prints its danger map, the stealth plan and the two baselines.
// Usage (from the project root): build/console_demo [level file]   default: data/levels/tutorial.txt
#include <iostream>
#include "core/Level.h"
#include "core/DangerMap.h"
#include "core/Planner.h"
#include "core/Bench.h"

// Prints one baseline plan and the first tick where it is caught. O(plan)
static void showBaseline(const char* name, const Level& lv, const DangerMap& dm, const Plan& p)
{
    std::cout << name << ": ";
    if (!p.ok)
    {
        std::cout << "no route" << std::endl;
        return;
    }
    int c = firstCatchTick(lv, dm, p, lv.startRoom, 0, 0);
    if (c < 0)
        std::cout << "safe" << std::endl;
    else
        std::cout << "caught at tick " << c << std::endl;
}

// Loads the level named on the command line (default tutorial) and prints map, plan, comparison and timings.
int main(int argc, char** argv)
{
    const char* path = "data/levels/tutorial.txt";
    if (argc > 1)
        path = argv[1];
    static Level lv;
    std::string err;
    if (!loadLevel(path, lv, err))
    {
        std::cout << "Cannot load " << path << ": " << err << std::endl;
        return 1;
    }
    std::cout << "Level " << lv.title << ": " << lv.nRooms << " rooms, " << lv.nGuards << " guards, " << lv.nCameras << " cameras" << std::endl;
    StaticForecast forecast(lv);
    static DangerMap dm;
    dm.build(lv, forecast, 0);
    std::cout << "\nDanger map (X = unsafe):" << std::endl;
    printDanger(lv, dm, 12);
    std::cout << "\nStealth plan:" << std::endl;
    Plan p = planStealth(lv, dm, lv.startRoom, 0, 0, 0);
    printPlan(lv, p);
    std::cout << "\nCompare:" << std::endl;
    showBaseline("BFS      ", lv, dm, planBFS(lv, lv.startRoom, 0, 0));
    showBaseline("Dijkstra ", lv, dm, planPlainDijkstra(lv, lv.startRoom, 0, 0));
    if (p.ok)
        showBaseline("Stealth  ", lv, dm, p);
    std::cout << "\nPlanner timing on ring levels:" << std::endl;
    int sizes[3] = {10, 30, 60};
    for (int i = 0; i < 3; i++)
    {
        makeRingLevel(lv, sizes[i]);
        std::cout << "  " << sizes[i] << " rooms: " << timePlanner(lv, 5) << " ms" << std::endl;
    }
    return 0;
}
