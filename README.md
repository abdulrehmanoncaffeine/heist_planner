# Heist Planner

CS214 Data Structures and Algorithms project.

Heist Planner is a stealth game and route-planning engine. You plan a bank job on a building graph where guards patrol fixed loops, and a time-aware Dijkstra search over (room, tick) states finds the route that never meets a guard or a camera. The plan then plays out tick by tick in an animated SFML window, with noise, gadgets, keycards, loot choices, replays and a leaderboard.

## Team

| Member | Role | Name | Reg # | GitHub |
| --- | --- | --- | --- | --- |
| M1 | Brain: graph, danger map, planner | Fahad Rahman Awan | | FahadRahman5 |
| M2 | World: simulation, guards, cameras, gadgets | Abdul Rehman | | abdulrehmanoncaffeine |
| M3 | Vault: accounts, files, AVL, sorting, loot | Ismail Bassam Chaudhry | | IsmailBassam |
| M4 | Face: SFML app, screens, replay, effects | Aniq Ahmad | | AniqAhmad1 |

## Build

Requirements: a C++17 compiler, CMake 3.16 or newer, and SFML 2.6.x (not SFML 3).

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSFML_DIR="C:/SFML-2.6.1/lib/cmake/SFML"
cmake --build build --config Release
```

On Windows, copy the SFML DLLs (`sfml-graphics-2.dll`, `sfml-window-2.dll`, `sfml-system-2.dll`, `sfml-audio-2.dll`, `openal32.dll`) next to `heist.exe`. On macOS, install SFML with `brew install sfml@2` and pass `-DSFML_DIR=$(brew --prefix sfml@2)/lib/cmake/SFML`.

## Run

- Windows: double-click `run.bat` in the project root.
- Other systems: run `build/heist` from the project root.

The game finds the project root by itself when it is started from a build folder, because every path (`data/levels/...`, `assets/...`) is relative to it.

Tests: `t_containers`, `t_level`, `t_planner`, `t_sim` and `t_systems` in the build folder each print ALL PASSED.

## Seeded account

`admin` / `admin123` (Game Master). It is created in `data/users.txt` on first run.

## Features

| # | Feature | Tier |
| --- | --- | --- |
| 1 | Registration, login and password recovery | 1 |
| 2 | Level loading and building map | 1 |
| 3 | Guard patrol system | 1 |
| 4 | Camera system | 1 |
| 5 | Stealth route planner with BFS and Dijkstra baselines | 1 |
| 6 | Heist simulation | 1 |
| 7 | Noise and guard investigation | 2 |
| 8 | Keycards, locked doors and vents | 2 |
| 9 | Gadgets: EMP, disguise, noise maker | 2 |
| 10 | Loot optimizer: greedy and exact | 2 |
| 11 | Replay and timeline scrubbing | 1 |
| 12 | Leaderboard and scoring | 1 |
| 13 | Benchmark and comparison screen | 2 |
| 14 | Security Chief mode | 2 |
| 15 | Admin panel | 2 |
| 16 | Visual interface (SFML) with undo | 1 |

## Screenshots

![Login](docs/screenshots/01_login.png)
![Plan screen](docs/screenshots/09_compare.png)
![Run screen](docs/screenshots/11_run.png)

All report screenshots are in `docs/screenshots/`.

## Folder map

```
assets/          fonts and their licences
data/levels/     index.txt, tutorial.txt, level1.txt
data/replays/    one action list per saved run
docs/            report material and screenshots
src/ds/          our containers and sorting suite
src/core/        level loader, danger map, planner, baselines, benchmarks (M1)
src/sim/         simulation, guards, Security Chief logic (M2)
src/systems/     accounts, leaderboard, loot, replay files, sort benchmark (M3)
src/ui/          SFML app, screens, renderer, effects (M4)
src/apps/        console demo (engine only)
tests/           one test program per layer
```

## Known limitations

- Sound and the level editor (Tier 3) are not implemented.
- The Security Chief screen edits existing guards and cameras but cannot add new ones.
- Rooms are drawn as rectangles, because level files store only a centre point per room.
- The planner covers at most 120 ticks and 64 rooms per level.
