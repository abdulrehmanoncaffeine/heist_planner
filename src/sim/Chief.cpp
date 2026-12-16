// Chief.cpp: Security Chief logic from guide section 14 step 6
#include "sim/Chief.h"
#include "core/DangerMap.h"
static bool guardCorridor(const Level& lv, int a, int b) { // a DOOR or LOCKED corridor from a to b (guards never use vents)
for (LNode<Edge>* n = lv.adj[a].head(); n != NULL; n = n->next) if (n->data.to == b && n->data.kind != E_VENT) return true;
return false;
}
bool validateLoop(const Level& lv, int gi, std::string& err) { // O(L * degree)
if (gi < 0 || gi >= lv.nGuards) { err = "No such guard"; return false; }
const CircularList<int>& loop = lv.guards[gi].loop; int n = loop.size();
if (n < 2) { err = "A loop needs at least 2 stops"; return false; }
for (int i = 0; i < n; i++) { // includes last -> first, because at() wraps
int a = loop.at(i), b = loop.at(i + 1);
if (a < 0 || a >= lv.nRooms || b < 0 || b >= lv.nRooms) { err = "Stop " + std::to_string(i + 1) + " is not a room"; return false; }
if (a != b && !guardCorridor(lv, a, b)) { err = "Rooms " + lv.rooms[a].name + " and " + lv.rooms[b].name + " are not joined by a door"; return false; } // the same room twice = a pause
}
err = ""; return true;
}
ChiefResult testDesign(const Level& lv) { // the guide's code: static forecast, danger map, stealth planner
ChiefResult r; StaticForecast f(lv); DangerMap dm; dm.build(lv, f, 0);
r.plan = planStealth(lv, dm, lv.startRoom, 0, 0, 0); r.aiWins = r.plan.ok; r.costToBeat = r.plan.totalCost;
return r;
}
