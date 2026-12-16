# Test build

This branch combines M1 core, M2 simulation (feature/m2-world) and the M4 interface (m4-ui), plus two stand-in fixes:
- src/ds/Sorting.h: added `#include <cstddef>` (M3).
- src/sim/Chief.cpp: validateLoop and testDesign from guide section 14 step 6 (M2).

Build: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`
Run from the project root: `./build/heist` (macOS/Linux) or `run.bat` (Windows). Log in as admin / admin123.
