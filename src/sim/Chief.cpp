// Security Chief helpers from guide section 14 step 6. Test-build stand-in until M2 adds them.
#include "sim/Simulation.h"
#include "core/DangerMap.h"
static bool joined(const Level& lv, int a, int b) { for (LNode<Edge>* n = lv.adj[a].head(); n != NULL; n = n->next) if (n->data.to == b && n->data.kind != E_VENT) return true; return false; }
bool validateLoop(const Level& lv, int gi, std::string& err) {
const CircularList<int>& loop = lv.guards[gi].loop; int n = loop.size();
if (n < 2) { err = "A loop needs at least 2 rooms"; return false; }
for (int i = 0; i < n; i++) { int a = loop.at(i), b = loop.at(i + 1); if (a != b && !joined(lv, a, b)) { err = "Rooms " + lv.rooms[a].name + " and " + lv.rooms[b].name + " are not joined by a door"; return false; } }
err = ""; return true; }
ChiefResult testDesign(const Level& lv) { ChiefResult r; StaticForecast f(lv); DangerMap dm; dm.build(lv, f, 0); r.plan = planStealth(lv, dm, lv.startRoom, 0, 0, 0); r.aiWins = r.plan.ok; r.costToBeat = r.plan.totalCost; return r; }
