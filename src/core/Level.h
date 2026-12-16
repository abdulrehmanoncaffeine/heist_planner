#pragma once
// OWNER: M1. Level loading, validation and persistence (CONTRACT, guide section 10.3).
#include <string>
#include "core/Types.h"
// Resets a Level to empty so it can be loaded again (ADDITION to the contract, used by the loader and Bench).
void clearLevel(Level& lv);
// Loads and validates a level file. Returns false plus a message such as "line 12: guard 0 loop 3->7 not connected".
bool loadLevel(const char* path, Level& lv, std::string& err);
// BFS from every room (vents excluded): fills lv.hop.
void computeHops(Level& lv);
// Fills lv.keyBitAt from the KEYS section.
void computeKeyBits(Level& lv);

struct LevelEntry
{
    std::string file, title;
};

// Reads data/levels/index.txt; returns how many entries were stored (at most max).
int readLevelIndex(const char* path, LevelEntry* out, int max);
// Writes the index file; false if the file cannot be opened.
bool writeLevelIndex(const char* path, const LevelEntry* in, int n);
// Writes a level in the section 10.6 format (Tier 2: Security Chief mode).
bool saveLevel(const char* path, const Level& lv);
