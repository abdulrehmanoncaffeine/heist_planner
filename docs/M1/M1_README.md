# Heist Planner: M1 (Brain)

Fahad, 2025206. Level loader and validator, danger map, time-expanded Dijkstra planner, baselines, firstCatchTick, planner benchmark (features 2, 3, 5 and 8).

## Files
- `CMakeLists.txt`, `.gitignore`
- `src/ds/`: `CircularList.h`, `MinHeap.h`, `MaxHeap.h` (M1); `LinkedList.h`, `LinkedQueue.h`, `ArrayQueue.h` (M2)
- `src/core/`: `Types.h`, `Forecast.h`, `Level.h/.cpp`, `DangerMap.h/.cpp`, `Planner.h/.cpp`, `Baselines.cpp`, `Bench.h/.cpp`
- `src/apps/console_demo.cpp`: engine-only demo (no SFML)
- `data/levels/`: `tutorial.txt`, `level1.txt`, `index.txt`
- `tests/`: `t_containers.cpp`, `t_level.cpp`, `t_planner.cpp`, and `tests/data/` (mini levels, bad level files, `bad_manifest.txt`)
- `docs/M1/`: report sections, line-by-line explanation, viva sheet, screenshots list, assumptions and DSA coverage

## Build and run (from the project root)
```
cmake -S . -B build
cmake --build build
build/console_demo                 (or: build/console_demo data/levels/level1.txt)
build/t_containers
build/t_level
build/t_planner
```
With Visual Studio the programs are in `build/Debug/` or `build/Release/`. Without CMake:
```
g++ -std=c++17 -Isrc src/apps/console_demo.cpp src/core/*.cpp -o demo
g++ -std=c++17 -Isrc tests/t_planner.cpp src/core/*.cpp -o t_planner
```

## Expected output
- Tutorial: `PLAN OK cost=6 endTick=6` with steps WAIT, MOVE Hall, MOVE Server, MOVE Vault, CRACK, MOVE Roof.
- Compare on the tutorial: BFS and Dijkstra caught at tick 1, stealth plan safe.
- Level 1: `PLAN OK cost=28 endTick=26`.
- Every test program ends with `ALL PASSED`; every bad level file is rejected with `line N: message` (lines listed in `tests/data/bad_manifest.txt`).

## Integration notes
- A `Level` holds linked lists and is never copied: create it once and pass it by reference.
- Replanning during a run: `sim.refreshForecast(); DangerMap dm; dm.build(*sim.lv, sim, sim.st.tick);` then `planStealth(*sim.lv, dm, sim.st.p.room, sim.st.tick, sim.st.p.keyMask, sim.st.p.cracked)`.
- `firstCatchTick` checks any plan, including hand-drawn routes: -1 if safe, otherwise the first tick a rule breaks (`maxTicks + 1` when the plan runs out of time).
- Guide test 3 (plan run inside M2's Simulation) is added to `t_planner` once `src/sim` is available.
