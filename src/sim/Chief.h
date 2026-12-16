#pragma once
// Security Chief logic (guide section 14 step 6): live loop check for the editor, and the AI test of a design.
#include <string>
#include "core/Types.h"
#include "core/Planner.h"
struct ChiefResult { bool aiWins; Plan plan; int costToBeat; }; // aiWins = the planner found a safe route
bool validateLoop(const Level& lv, int guardIndex, std::string& err); // level rule 5 for one guard: length >= 2, each step stays or uses a DOOR/LOCKED corridor
ChiefResult testDesign(const Level& lv); // the stealth planner tries to beat the design from the start room
