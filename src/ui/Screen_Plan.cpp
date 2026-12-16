// Screen_Plan.cpp: the Plan screen (blueprint map with ghost patrols, auto-plan, compare, hand-drawn route with undo/redo, loot optimizer, tick timeline)
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/Theme.h"
#include "ds/ArrayStack.h"
#include "systems/Loot.h"
#include <cmath>
#include <string>
enum RouteId { R_STEALTH, R_BFS, R_DIJ, R_MINE, R_COUNT }; // the four routes the screen can show
struct RouteView { // one route plus what the screen derives from it
Plan plan; bool have = false; // have = computed (or, for Mine, at least started)
int roomAt[TICK_CAP]; int fromAt[TICK_CAP], toAt[TICK_CAP]; // player room per tick, -1 inside a vent (from/to say which one)
bool bad[TICK_CAP]; int endT = 0, catchT = -1, blockedT = -1; // bad = unsafe tick; blockedT = locked door without the key
int lastRoom = 0; bool cracked = false; // where the route ends and whether it opened the vault
};
static const float PX = 932.f, PY = 74.f, PWID = 332.f, PHGT = 626.f; // right panel frame
static const float IX = 948.f, IW = 300.f; // inner column of the panel
static float len2(sf::Vector2f d) { return std::sqrt(d.x * d.x + d.y * d.y); }
static void drawSeg(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b, float thick, sf::Color c) { // thick line as a rotated rectangle
sf::Vector2f d = b - a; float L = len2(d); if (L < 0.5f) return;
sf::RectangleShape r(sf::Vector2f(L, thick)); r.setOrigin(0.f, thick / 2.f); r.setPosition(a); r.setRotation(std::atan2(d.y, d.x) * 57.29578f); r.setFillColor(c); w.draw(r);
}
static void drawDashed(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b, float thick, sf::Color c) { // dashed line: 8px on, 5px off
sf::Vector2f d = b - a; float L = len2(d); if (L < 0.5f) return; sf::Vector2f u = d / L;
for (float s = 0.f; s < L; s += 13.f) { float e = s + 8.f; if (e > L) e = L; drawSeg(w, a + u * s, a + u * e, thick, c); }
}
static void drawDot(sf::RenderWindow& w, sf::Vector2f p, float r, sf::Color c) { sf::CircleShape o(r, 16); o.setOrigin(r, r); o.setPosition(p); o.setFillColor(c); w.draw(o); }
static sf::Vector2f sideOff(const Level& L, int ra, int rb, float off) { // sideways shift for a corridor, the same side whichever way it is walked
int lo = ra, hi = rb; if (lo > hi) { lo = rb; hi = ra; }
sf::Vector2f cd = roomPos(L, hi) - roomPos(L, lo); float cn = len2(cd); if (cn < 1.f) return sf::Vector2f(0.f, 0.f);
return sf::Vector2f(-cd.y / cn, cd.x / cn) * off;
}
static void drawClock(sf::RenderWindow& w, sf::Vector2f p, sf::Color c) { // WAIT mark: circle with two hands
sf::CircleShape o(7.f); o.setOrigin(7.f, 7.f); o.setPosition(p); o.setFillColor(Theme::Bg); o.setOutlineThickness(2.f); o.setOutlineColor(c); w.draw(o);
drawSeg(w, p, p + sf::Vector2f(0.f, -4.f), 2.f, c); drawSeg(w, p, p + sf::Vector2f(3.f, 0.f), 2.f, c); // 3 o'clock
}
static sf::Color shade(sf::Color c, float f, sf::Uint8 a) { return sf::Color((sf::Uint8)(c.r * f), (sf::Uint8)(c.g * f), (sf::Uint8)(c.b * f), a); }
class PlanScreen : public Screen {
App& app; RouteView rv[R_COUNT]; int sel = R_STEALTH; bool drawing = false, compared = false; // sel = route shown in the strip, used by Run
ArrayStack<PlanStep> undoSt, redoSt; std::string msg; bool msgErr = false; // undo mirrors the steps; redo holds undone steps
bool pick[MAX_LOOT]; int bagValue = 0, bagWeight = 0; LootResult res[2]; bool haveRes[2] = { false, false }; int lastAlgo = -1; std::string lootMsg; // loot: checked items, running totals, greedy/exact results, which one filled the bag
int scrubT = 0; Timeline tl; Button bAuto, bCompare, bRun, bDraw, bWait, bCrack, bUndo, bRedo, bBack;
public:
PlanScreen(App& a) : app(a), undoSt(MAX_TICKS + 4), redoSt(MAX_TICKS + 4) {
const sf::Font& d = app.display; const sf::Font& ds = app.displaySemi;
styleButton(bAuto, d, "Auto-plan", IX, 118.f, IW, 36.f, BS_PRIMARY, 20); styleButton(bCompare, d, "Compare", IX, 160.f, IW, 36.f, BS_SECONDARY, 20);
styleButton(bUndo, ds, "Undo", IX, 202.f, 146.f, 32.f, BS_SECONDARY, 18); styleButton(bRedo, ds, "Redo", IX + 154.f, 202.f, 146.f, 32.f, BS_SECONDARY, 18);
styleButton(bDraw, ds, "Draw route", IX, 240.f, 98.f, 30.f, BS_SECONDARY, 16); styleButton(bWait, ds, "Wait", IX + 101.f, 240.f, 98.f, 30.f, BS_SECONDARY, 16); styleButton(bCrack, ds, "Crack", IX + 202.f, 240.f, 98.f, 30.f, BS_SECONDARY, 16);
styleButton(bRun, d, "Run", IX, 656.f, IW, 36.f, BS_PRIMARY, 20);
sf::FloatRect br = backButtonRect(); styleButton(bBack, ds, "Back", br.left, br.top, br.width, br.height, BS_SECONDARY, 18);
tl.init(16.f, 652.f, 900.f, 48.f, 1);
for (int i = 0; i < MAX_LOOT; i++) pick[i] = false;
}
float lootTop() const { return 404.f; } // top of the loot box
float itemsTop() const { return lootTop() + 146.f; } // first checkbox row
int itemCols() const { int n = app.level.nLoot; float avail = lootTop() + 240.f - 8.f - itemsTop(); int per = (int)(avail / 16.f); if (per < 1) per = 1; int c = (n + per - 1) / per; if (c < 1) c = 1; return c; }
int itemRows() const { int n = app.level.nLoot, c = itemCols(); return (n + c - 1) / c; }
float rowH() const { float avail = lootTop() + 240.f - 8.f - itemsTop(); float h = avail / (float)itemRows(); if (h > 18.f) h = 18.f; return h; }
sf::FloatRect itemRect(int i) const { int c = itemCols(), rows = itemRows(); float cw = (IW - 16.f) / (float)c; return sf::FloatRect(IX + 8.f + (float)(i / rows) * cw, itemsTop() + rowH() * (float)(i % rows), cw, rowH()); }
sf::FloatRect algoRect(int which) const { return sf::FloatRect(IX + 4.f, lootTop() + 30.f + 40.f * (float)which, IW - 8.f, 36.f); } // greedy row, exact row
void totals() { bagValue = 0; bagWeight = 0; for (int i = 0; i < app.level.nLoot; i++) if (pick[i]) { bagValue += app.level.loot[i].value; bagWeight += app.level.loot[i].weight; } app.lootValue = bagValue; } // the bag value feeds the simulation
void applyLoot(const LootResult& r, int which) { for (int i = 0; i < MAX_LOOT; i++) pick[i] = false; for (int i = 0; i < app.level.nLoot; i++) pick[i] = r.take[i]; res[which] = r; haveRes[which] = true; lastAlgo = which; lootMsg = ""; totals(); }
void runLoot(int which) { if (app.level.nLoot == 0) return; if (which == 0) applyLoot(lootGreedy(app.level), 0); else applyLoot(lootExact(app.level), 1); }
void clickLoot(float mx, float my) { // click on a row toggles it unless the bag would overflow
for (int i = 0; i < app.level.nLoot; i++) { sf::FloatRect r = itemRect(i); if (!r.contains(mx, my)) continue;
if (!pick[i] && bagWeight + app.level.loot[i].weight > app.level.bagCapacity) { lootMsg = "That would go over the bag capacity."; return; }
pick[i] = !pick[i]; lastAlgo = -1; lootMsg = ""; totals(); return; }
}
void onEnter() override {
if (app.level.nLoot > 0) { res[0] = lootGreedy(app.level); haveRes[0] = true; runLoot(1); } // both results show at once; the default bag is the best one, set before the simulation reads lootValue
else { for (int i = 0; i < MAX_LOOT; i++) pick[i] = false; haveRes[0] = haveRes[1] = false; lastAlgo = -1; totals(); }
lootMsg = "";
app.sim.reset(app.level, app.lootValue); app.sim.refreshForecast(); app.dm.build(app.level, app.sim, 0); // danger map from tick 0
for (int i = 0; i < R_COUNT; i++) { rv[i].have = false; rv[i].plan.ok = false; rv[i].plan.nSteps = 0; rv[i].plan.endTick = 0; rv[i].plan.totalCost = 0; walk(rv[i]); }
undoSt.clear(); redoSt.clear(); drawing = false; compared = false; sel = R_STEALTH; msg = ""; msgErr = false;
tl.init(16.f, 652.f, 900.f, 48.f, app.level.maxTicks); scrubT = 0;
}
const Edge* edgeTo(int a, int b) const { for (LNode<Edge>* n = app.level.adj[a].head(); n != NULL; n = n->next) if (n->data.to == b) return &n->data; return NULL; }
void walk(RouteView& r) { // replays the steps like firstCatchTick, recording the room and safety of every tick
const Level& L = app.level; const DangerMap& dm = app.dm; int room = L.startRoom, t = 0, mask = 0;
for (int i = 0; i < TICK_CAP; i++) { r.roomAt[i] = -2; r.bad[i] = false; r.fromAt[i] = -1; r.toAt[i] = -1; } // -2 = past the end
r.roomAt[0] = room; r.blockedT = -1; r.cracked = false;
for (int i = 0; i < r.plan.nSteps; i++) {
const PlanStep& s = r.plan.steps[i];
if (s.act == A_MOVE) {
const Edge* e = edgeTo(room, s.toRoom);
if (e == NULL) { r.blockedT = t; break; } // no corridor
if (e->kind == E_LOCKED && (mask & (1 << (e->keyId - 1))) == 0) { r.blockedT = t; break; } // locked and no key
int nt = t + e->ticks; if (nt >= TICK_CAP - 1) break; // past the table
for (int k = t + 1; k < nt; k++) { r.roomAt[k] = -1; r.fromAt[k] = room; r.toAt[k] = s.toRoom; } // inside the vent
r.roomAt[nt] = s.toRoom; r.bad[nt] = dm.seen[s.toRoom][nt];
if (e->ticks == 1 && dm.crosses(room, s.toRoom, t)) r.bad[nt] = true; // swap rule
if (e->noise > 0 && dm.heard(L, s.toRoom, e->noise, nt)) r.bad[nt] = true; // a guard hears the corridor
room = s.toRoom; t = nt; mask |= L.keyBitAt[room];
} else {
int k = 1; if (s.act == A_CRACK) { k = L.crackTicks; r.cracked = true; } // WAIT takes one tick, CRACK takes crackTicks
if (t + k >= TICK_CAP - 1) break;
for (int j = 1; j <= k; j++) { r.roomAt[t + j] = room; r.bad[t + j] = dm.seen[room][t + j]; }
t += k;
}
}
r.endT = t; r.lastRoom = room;
r.catchT = -1; if (r.have && r.plan.nSteps > 0) r.catchT = firstCatchTick(L, dm, r.plan, L.startRoom, 0, 0);
}
std::string verdict(const RouteView& r, bool& good) const { // short upper-case words for firstCatchTick; good = the route is safe
good = false;
if (r.catchT < 0) { good = true; return "SAFE, ENDS AT TICK " + std::to_string(r.endT); }
if (r.catchT > app.level.maxTicks) return "OUT OF TIME";
if (r.catchT == r.blockedT && !r.bad[r.catchT]) return "LOCKED DOOR AT TICK " + std::to_string(r.catchT);
return "CAUGHT AT TICK " + std::to_string(r.catchT);
}
void autoPlan() {
const Level& L = app.level; rv[R_STEALTH].plan = planStealth(L, app.dm, L.startRoom, 0, 0, 0); rv[R_STEALTH].have = true; walk(rv[R_STEALTH]);
if (!drawing) sel = R_STEALTH;
}
void compare() {
const Level& L = app.level; if (!rv[R_STEALTH].have) autoPlan();
rv[R_BFS].plan = planBFS(L, L.startRoom, 0, 0); rv[R_BFS].have = true; walk(rv[R_BFS]);
rv[R_DIJ].plan = planPlainDijkstra(L, L.startRoom, 0, 0); rv[R_DIJ].have = true; walk(rv[R_DIJ]); compared = true;
}
void edited() { // after any change to the hand-drawn route
RouteView& m = rv[R_MINE]; m.plan.ok = true; m.have = true; walk(m); m.plan.endTick = m.endT;
int cost = 0; int room = app.level.startRoom; // cost in the planner's units: ticks + NOISE_W * noise + risk
for (int i = 0; i < m.plan.nSteps; i++) { const PlanStep& s = m.plan.steps[i];
if (s.act == A_MOVE) { const Edge* e = edgeTo(room, s.toRoom); if (e != NULL) cost += e->ticks + NOISE_W * e->noise + e->risk; room = s.toRoom; }
else if (s.act == A_CRACK) cost += app.level.crackTicks; else cost += 1; }
m.plan.totalCost = cost; walk(m);
}
void push(ActionType act, int to, int ticks) { // appends one step to the hand-drawn route
RouteView& m = rv[R_MINE];
if (m.plan.nSteps >= MAX_TICKS + 4 || m.endT + ticks > app.level.maxTicks) { msg = "There is no time left for that step."; msgErr = true; return; }
PlanStep s; s.tick = m.endT; s.act = act; s.toRoom = to;
m.plan.steps[m.plan.nSteps++] = s; undoSt.push(s); redoSt.clear(); msg = ""; msgErr = false; edited(); // a new edit clears redo
}
void undo() { if (undoSt.empty()) return; RouteView& m = rv[R_MINE]; redoSt.push(undoSt.pop()); m.plan.nSteps--; msg = ""; edited(); }
void redo() { if (redoSt.empty()) return; RouteView& m = rv[R_MINE]; PlanStep s = redoSt.pop(); undoSt.push(s); m.plan.steps[m.plan.nSteps++] = s; msg = ""; edited(); }
int roomAtMouse(float x, float y) const { sf::Vector2f hf = roomHalf(app.level); for (int r = 0; r < app.level.nRooms; r++) { sf::Vector2f p = roomPos(app.level, r); if (std::fabs(x - p.x) <= hf.x && std::fabs(y - p.y) <= hf.y) return r; } return -1; }
void clickRoom(int r) {
RouteView& m = rv[R_MINE]; int last = m.lastRoom; const Level& L = app.level;
if (r == last) { msg = "Use Wait to stay in the " + displayName(L.rooms[r].name) + "."; msgErr = false; return; }
const Edge* e = edgeTo(last, r);
if (e == NULL) { msg = "The " + displayName(L.rooms[r].name) + " is not next to the " + displayName(L.rooms[last].name) + "."; msgErr = true; return; }
push(A_MOVE, r, e->ticks); // vents take edge.ticks ticks
}
bool routeReady(int id) const { if (id == R_MINE) return rv[R_MINE].plan.nSteps > 0; return rv[id].have && rv[id].plan.ok && rv[id].plan.nSteps > 0; }
int shownRoutes(int* ids) const { int n = 0; for (int i = 0; i < R_COUNT; i++) if (rv[i].have) ids[n++] = i; return n; } // routes that get a line in the info box
sf::FloatRect infoLine(int k) const { return sf::FloatRect(IX, 278.f + 6.f + 24.f * (float)k, IW, 24.f); }
void refreshButtons() {
RouteView& m = rv[R_MINE]; bWait.enabled = drawing; bCrack.enabled = drawing && m.lastRoom == app.level.vaultRoom && !m.cracked;
bUndo.enabled = !undoSt.empty(); bRedo.enabled = !redoSt.empty(); bRun.enabled = true; if (routeReady(sel)) bRun.setText("Run"); else bRun.setText("By hand"); // no route: Run plays by hand
bDraw.selected = drawing; if (drawing) bDraw.setText("Done"); else bDraw.setText("Draw route");
}
void handle(const sf::Event& e) override {
refreshButtons();
if (tl.handle(e, scrubT)) return;
if (bAuto.clicked(e)) { autoPlan(); return; }
if (bCompare.clicked(e)) { compare(); return; }
if (bDraw.clicked(e)) { drawing = !drawing; if (drawing) { sel = R_MINE; rv[R_MINE].have = true; msg = "Click a room next to the " + displayName(app.level.rooms[rv[R_MINE].lastRoom].name) + "."; msgErr = false; } else { msg = ""; if (!routeReady(R_MINE)) sel = R_STEALTH; } return; }
if (bWait.clicked(e)) { push(A_WAIT, rv[R_MINE].lastRoom, 1); return; }
if (bCrack.clicked(e)) { push(A_CRACK, rv[R_MINE].lastRoom, app.level.crackTicks); return; }
if (bUndo.clicked(e)) { undo(); return; }
if (bRedo.clicked(e)) { redo(); return; }
if (bRun.clicked(e)) { if (routeReady(sel)) { app.plan = rv[sel].plan; app.plan.ok = true; app.havePlan = true; } else app.havePlan = false; app.go(SC_RUN); return; } // no route: manual play
if (bBack.clicked(e)) { app.back(); return; }
if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
float mx = (float)e.mouseButton.x, my = (float)e.mouseButton.y;
if (app.level.nLoot > 0 && algoRect(0).contains(mx, my)) { runLoot(0); return; }
if (app.level.nLoot > 0 && algoRect(1).contains(mx, my)) { runLoot(1); return; }
if (app.level.nLoot > 0 && mx >= PX && my > lootTop() + 140.f && my < 650.f) { clickLoot(mx, my); return; }
int ids[R_COUNT]; int n = shownRoutes(ids); for (int k = 0; k < n; k++) if (infoLine(k).contains(mx, my) && routeReady(ids[k])) { sel = ids[k]; return; } // a result line picks that route
}
if (e.type == sf::Event::KeyPressed && e.key.control) { // Ctrl+Z undo, Ctrl+Y redo
if (e.key.code == sf::Keyboard::Z) undo(); else if (e.key.code == sf::Keyboard::Y) redo();
return;
}
if (drawing && e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left && e.mouseButton.x < Theme::MAP_W && e.mouseButton.y > Theme::TOP_H && e.mouseButton.y < Theme::MAP_BOTTOM) {
int r = roomAtMouse((float)e.mouseButton.x, (float)e.mouseButton.y); if (r >= 0) clickRoom(r);
}
}
void update(float) override { refreshButtons(); }
sf::Color routeColour(int id) const { if (id == R_STEALTH) return Theme::RouteStealth; if (id == R_BFS) return Theme::RouteBFS; if (id == R_DIJ) return Theme::RouteDijkstra; return MapTheme::Gold; }
float routeOffset(int id) const { if (id == R_STEALTH) return 0.f; if (id == R_BFS) return -5.f; if (id == R_DIJ) return 5.f; return 0.f; }
void drawGhosts(sf::RenderWindow& w) { // every guard's loop as a faint dashed line beside the corridors
const Level& L = app.level;
for (int g = 0; g < L.nGuards; g++) {
const CircularList<int>& lp = L.guards[g].loop; int n = lp.size(); if (n < 2) continue;
float f = 1.f; if (g % 2 == 1) f = 0.7f; int a = 110 - 20 * (g / 2); if (a < 50) a = 50;
sf::Color c = shade(Theme::Guard, f, (sf::Uint8)a); float off = 11.f + 3.f * (float)g; // own lane beside the route
for (int i = 0; i < n; i++) { int ra = lp.at(i), rb = lp.at(i + 1); if (ra == rb) continue; sf::Vector2f sh = sideOff(L, ra, rb, off); drawDashed(w, roomPos(L, ra) + sh, roomPos(L, rb) + sh, 1.f, c); } // at(n) wraps to the first room: closes the loop
}
}
void drawRoute(sf::RenderWindow& w, int id) {
const RouteView& r = rv[id]; const Level& L = app.level; int room = L.startRoom; float thick = 3.f; if (id != sel) thick = 2.f;
sf::Color c = routeColour(id); bool dashed = (id == R_BFS || id == R_DIJ); sf::Vector2f lastA, lastB; bool any = false;
for (int i = 0; i < r.plan.nSteps; i++) {
const PlanStep& s = r.plan.steps[i]; if (s.act != A_MOVE) continue;
sf::Vector2f sh = sideOff(L, room, s.toRoom, routeOffset(id)); sf::Vector2f a = roomPos(L, room) + sh, b = roomPos(L, s.toRoom) + sh;
if (dashed) drawDashed(w, a, b, thick, c); else { drawSeg(w, a, b, thick, c); drawDot(w, a, thick / 2.f, c); drawDot(w, b, thick / 2.f, c); }
lastA = a; lastB = b; any = true; room = s.toRoom;
}
if (any && id == sel && !dashed) { // arrowhead at the end of the shown route
sf::Vector2f u = lastB - lastA; float n = len2(u); if (n > 1.f) { u = u / n; sf::Vector2f nm(-u.y, u.x); sf::ConvexShape ar(3); ar.setPoint(0, lastB + u * 9.f); ar.setPoint(1, lastB - u * 3.f + nm * 6.f); ar.setPoint(2, lastB - u * 3.f - nm * 6.f); ar.setFillColor(c); w.draw(ar); }
}
}
void drawCatch(sf::RenderWindow& w, int id, int slot) { // red X where the route is caught, with a tag
const RouteView& r = rv[id]; const Level& L = app.level; if (r.catchT < 0 || r.catchT > L.maxTicks || r.catchT >= TICK_CAP) return;
int room = r.roomAt[r.catchT]; if (room == -1) room = r.fromAt[r.catchT]; else if (room < 0) room = r.lastRoom;
sf::Vector2f p = roomPos(L, room) + sf::Vector2f(-14.f, 11.f); // beside the room centre so the X does not hide the route dot
drawSeg(w, p + sf::Vector2f(-5.f, -5.f), p + sf::Vector2f(5.f, 5.f), 2.5f, MapTheme::Danger); drawSeg(w, p + sf::Vector2f(5.f, -5.f), p + sf::Vector2f(-5.f, 5.f), 2.5f, MapTheme::Danger);
bool blocked = (r.catchT == r.blockedT && !r.bad[r.catchT]); std::string txt = "CAUGHT AT TICK "; if (blocked) txt = "BLOCKED AT TICK "; txt += std::to_string(r.catchT);
float tw = monoWidth(app.mono, txt, 10) + 10.f; float ty = p.y - 8.f + 17.f * (float)slot;
drawBox(w, sf::FloatRect(p.x + 9.f, ty, tw, 16.f), MapTheme::TagFill, MapTheme::Danger); drawMono(w, app.mono, txt, p.x + 14.f, ty + 2.f, 10, Theme::Text);
}
void drawMarks(sf::RenderWindow& w, int id) { // arrival ticks and WAIT clocks for the selected route
const RouteView& r = rv[id]; const Level& L = app.level; sf::Color c = routeColour(id);
std::string ticks[MAX_ROOMS]; int waits[MAX_ROOMS] = {}; for (int i = 0; i < L.nRooms; i++) waits[i] = 0;
ticks[L.startRoom] = "t0"; int prevRoom = L.startRoom;
for (int t = 1; t <= r.endT && t < TICK_CAP; t++) { int rm = r.roomAt[t]; if (rm < 0) continue; if (rm != prevRoom) { if (ticks[rm].size() > 0) ticks[rm] += " "; ticks[rm] += "t" + std::to_string(t); } prevRoom = rm; }
for (int i = 0; i < r.plan.nSteps; i++) if (r.plan.steps[i].act == A_WAIT) { int rm = r.plan.steps[i].toRoom; if (rm >= 0 && rm < L.nRooms) waits[rm]++; }
for (int rm = 0; rm < L.nRooms; rm++) {
sf::Vector2f p = roomPos(L, rm);
if (ticks[rm].size() > 0) { drawDot(w, p, 4.5f, c); drawMono(w, app.mono, ticks[rm], p.x + 8.f, p.y + 2.f, 11, c); } // dot at the room centre, t-labels beside it
if (waits[rm] > 0) { // clock left of the dot, with the count when it waits more than once
sf::Vector2f cp(p.x - 16.f, p.y + 12.f); drawClock(w, cp, c);
if (waits[rm] > 1) drawMono(w, app.mono, "x" + std::to_string(waits[rm]), cp.x + 10.f, cp.y - 6.f, 11, c);
}
}
}
void drawInfo(sf::RenderWindow& w) { // route results: one clickable line per route
int ids[R_COUNT]; int n = shownRoutes(ids); const char* names[R_COUNT] = { "STEALTH", "BFS", "DIJKSTRA", "MINE" };
int rowsN = n; if (rowsN < 1) rowsN = 1; float h = 12.f + 24.f * (float)rowsN; drawBox(w, sf::FloatRect(IX, 278.f, IW, h), MapTheme::InfoFill, Theme::PanelBorder);
if (n == 0) drawMono(w, app.mono, "PRESS AUTO-PLAN", IX + 12.f, 278.f + 12.f, 13, Theme::Label);
for (int k = 0; k < n; k++) {
int i = ids[k]; const RouteView& r = rv[i]; sf::FloatRect lr = infoLine(k); bool good = false; std::string res2; sf::Color tc = Theme::Text;
if (i == R_MINE && r.plan.nSteps == 0) { res2 = "NO STEPS YET"; tc = Theme::Label; }
else if (i == R_STEALTH && !r.plan.ok) { res2 = "NO SAFE ROUTE"; tc = MapTheme::Pink; }
else { res2 = verdict(r, good); if (good) tc = Theme::Cyan; else tc = MapTheme::Pink; }
if (i == sel && routeReady(i)) { sf::RectangleShape hl(sf::Vector2f(lr.width - 4.f, lr.height - 2.f)); hl.setPosition(lr.left + 2.f, lr.top + 1.f); hl.setFillColor(sf::Color(255, 255, 255, 14)); w.draw(hl); }
sf::RectangleShape sw(sf::Vector2f(4.f, 14.f)); sw.setPosition(lr.left + 8.f, lr.top + 5.f); sw.setFillColor(routeColour(i)); w.draw(sw);
float lw = drawMono(w, app.mono, std::string(names[i]) + ": ", lr.left + 20.f, lr.top + 5.f, 13, Theme::Text);
drawMono(w, app.mono, res2, lr.left + 20.f + lw, lr.top + 5.f, 13, tc);
}
float y = 278.f + h + 4.f;
if (rv[R_MINE].have && rv[R_MINE].plan.nSteps > 0) { drawMono(w, app.mono, "MINE: " + std::to_string(rv[R_MINE].plan.nSteps) + " STEPS, COST " + std::to_string(rv[R_MINE].plan.totalCost), IX + 2.f, y, 11, Theme::Label); y += 16.f; }
if (msg.size() > 0) { sf::Color mc = Theme::TextDim; if (msgErr) mc = MapTheme::Pink; drawText(w, app.font, msg, IX + 2.f, y, 14, mc); }
}
static std::string ms3(double ms) { long long v = (long long)(ms * 1000.0 + 0.5); std::string f = std::to_string(v % 1000); while (f.size() < 3) f = "0" + f; return std::to_string(v / 1000) + "." + f; } // milliseconds with 3 decimals
void drawLoot(sf::RenderWindow& w) {
const Level& L = app.level; float top = lootTop();
drawBox(w, sf::FloatRect(IX, top, IW, 240.f), MapTheme::InfoFill, Theme::PanelBorder);
drawMono(w, app.monoMed, "LOOT OPTIMIZER", IX + 12.f, top + 10.f, 13, Theme::Text);
if (L.nLoot == 0) { drawMono(w, app.mono, "NO LOOT IN THIS LEVEL", IX + 12.f, top + 40.f, 12, Theme::Label); return; }
const char* nm[2] = { "GREEDY:", "EXACT:" };
for (int a = 0; a < 2; a++) { // one row per algorithm; click to fill the bag with its answer
sf::FloatRect r = algoRect(a); sf::Color vc = Theme::Text; if (a == 1) vc = Theme::Cyan;
if (lastAlgo == a) { sf::RectangleShape o(sf::Vector2f(r.width - 2.f, r.height - 2.f)); o.setPosition(r.left + 1.f, r.top + 1.f); o.setFillColor(sf::Color(255, 255, 255, 10)); o.setOutlineThickness(1.f); o.setOutlineColor(Theme::ButtonBorder); w.draw(o); }
drawMono(w, app.mono, nm[a], IX + 12.f, r.top + 4.f, 14, vc);
if (haveRes[a]) {
std::string v = std::to_string(res[a].value); drawMono(w, app.mono, v, IX + IW - 12.f - monoWidth(app.mono, v, 14), r.top + 4.f, 14, vc);
drawMono(w, app.mono, "WEIGHT " + std::to_string(res[a].weight) + "  STEPS " + std::to_string(res[a].steps) + "  " + ms3(res[a].ms) + " MS", IX + 12.f, r.top + 22.f, 10, Theme::Label);
}
}
std::string wt = "BAG " + std::to_string(bagValue) + "   WEIGHT " + std::to_string(bagWeight) + " / " + std::to_string(L.bagCapacity); sf::Color wc = Theme::Label;
if (lootMsg.size() > 0) { wt = "OVER THE BAG CAPACITY"; wc = MapTheme::Pink; } // refusal replaces the weight label
drawMono(w, app.mono, wt, IX + 12.f, top + 114.f, 11, wc);
sf::RectangleShape tr(sf::Vector2f(IW - 24.f, 5.f)); tr.setPosition(IX + 12.f, top + 131.f); tr.setFillColor(Theme::BoxOutline); w.draw(tr); // meter track
float fr = 0.f; if (L.bagCapacity > 0) fr = (float)bagWeight / (float)L.bagCapacity; if (fr > 1.f) fr = 1.f;
sf::RectangleShape fl(sf::Vector2f((IW - 24.f) * fr, 5.f)); fl.setPosition(IX + 12.f, top + 131.f); fl.setFillColor(MapTheme::Gold); w.draw(fl);
bool one = itemCols() == 1; unsigned fs = 11; if (rowH() < 13.f) fs = 10;
for (int i = 0; i < L.nLoot; i++) {
sf::FloatRect r = itemRect(i); float bs = 9.f;
sf::RectangleShape cb(sf::Vector2f(bs, bs)); cb.setPosition(r.left + 4.f, r.top + r.height / 2.f - bs / 2.f); cb.setFillColor(sf::Color::Transparent); cb.setOutlineThickness(1.f); cb.setOutlineColor(Theme::Label); w.draw(cb);
if (pick[i]) { sf::RectangleShape in(sf::Vector2f(bs - 4.f, bs - 4.f)); in.setPosition(r.left + 6.f, r.top + r.height / 2.f - bs / 2.f + 2.f); in.setFillColor(Theme::Cyan); w.draw(in); }
std::string name = upperCase(displayName(L.loot[i].name)); sf::Color nc = Theme::Text; if (!pick[i]) nc = Theme::Label;
drawMono(w, app.mono, name, r.left + 20.f, r.top + r.height / 2.f - (float)fs * 0.7f, fs, nc);
if (one) { std::string vw = "V" + std::to_string(L.loot[i].value) + " W" + std::to_string(L.loot[i].weight); drawMono(w, app.mono, vw, IX + IW - 12.f - monoWidth(app.mono, vw, fs), r.top + r.height / 2.f - (float)fs * 0.7f, fs, Theme::Label); }
}
}
void drawPanel(sf::RenderWindow& w) {
drawControlPanel(w, app, sf::FloatRect(PX, PY, PWID, PHGT), "PLANNING CONTROLS");
bAuto.draw(w); bCompare.draw(w); bUndo.draw(w); bRedo.draw(w); bDraw.draw(w); bWait.draw(w); bCrack.draw(w); bRun.draw(w);
drawInfo(w); drawLoot(w);
}
void draw(sf::RenderWindow& w) override {
refreshButtons(); drawBackdrop(w, app, BD_GRID); const Level& L = app.level; const DangerMap& dm = app.dm; int t = scrubT;
GameState s = app.sim.st; s.tick = t; for (int i = 0; i < L.nGuards; i++) s.g[i].room = dm.gpos[i][t]; // guards where the forecast puts them at t
s.p.room = L.startRoom; s.p.transitLeft = 0; const RouteView& r = rv[sel];
if (routeReady(sel)) { int tt = t; if (tt > r.endT) tt = r.endT; // the player along the shown route
if (r.roomAt[tt] >= 0) s.p.room = r.roomAt[tt]; else if (r.roomAt[tt] == -1) { s.p.room = r.fromAt[tt]; s.p.transitTo = r.toAt[tt]; s.p.transitLeft = 1; } }
drawMap(w, app.font, L, s, s, 1.f, &app.mono);
drawGhosts(w);
int slot = 0;
for (int i = 0; i < R_COUNT; i++) if (i != sel && routeReady(i) && (i != R_BFS || compared) && (i != R_DIJ || compared)) { drawRoute(w, i); drawCatch(w, i, slot); slot++; } // selected route last, on top
if (routeReady(sel)) { drawRoute(w, sel); drawCatch(w, sel, slot); drawMarks(w, sel); }
const bool* bad = NULL; if (routeReady(sel)) bad = r.bad;
tl.draw(w, app, scrubT, bad);
drawPanel(w);
drawGameBar(w, app, displayName(L.title), "PLAN", "", -1); bBack.draw(w);
}
};
Screen* makePlanScreen(App& app) { return new PlanScreen(app); }
