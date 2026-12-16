// Screen_Plan.cpp: the Plan screen (ghost patrols, danger scrubber, auto-plan, compare, hand-drawn route with undo/redo, timeline strip)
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
static float len2(sf::Vector2f d) { return std::sqrt(d.x * d.x + d.y * d.y); }
static void drawSeg(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b, float thick, sf::Color c) { // thick line as a rotated rectangle
sf::Vector2f d = b - a; float L = len2(d); if (L < 0.5f) return;
sf::RectangleShape r(sf::Vector2f(L, thick)); r.setOrigin(0.f, thick / 2.f); r.setPosition(a); r.setRotation(std::atan2(d.y, d.x) * 57.29578f); r.setFillColor(c); w.draw(r);
}
static void drawLink(sf::RenderWindow& w, const Level& L, int ra, int rb, float off, float thick, sf::Color c) { // corridor-shaped segment between two room boxes, shifted sideways by off
if (ra == rb) return;
int lo = ra, hi = rb; if (lo > hi) { lo = rb; hi = ra; } // canonical direction so every route shifts to the same side
sf::Vector2f a = roomPos(L, ra), b = roomPos(L, rb), d = b - a; float n = len2(d); if (n < 1.f) return;
sf::Vector2f cd = roomPos(L, hi) - roomPos(L, lo); float cn = len2(cd); sf::Vector2f perp(-cd.y / cn, cd.x / cn);
float tx = 1e9f, ty = 1e9f; if (std::fabs(d.x) > 0.01f) tx = 54.f / std::fabs(d.x); if (std::fabs(d.y) > 0.01f) ty = 32.f / std::fabs(d.y); // leave the box (half 48x26 plus a gap)
float t = tx; if (ty < t) t = ty;
if (t * 2.f >= 1.f) return; // boxes touch: nothing to draw
drawSeg(w, a + d * t + perp * off, b - d * t + perp * off, thick, c);
}
static void drawClock(sf::RenderWindow& w, sf::Vector2f p, sf::Color c) { // WAIT mark: circle with two hands
sf::CircleShape o(8.f); o.setOrigin(8.f, 8.f); o.setPosition(p); o.setFillColor(Theme::Bg); o.setOutlineThickness(2.f); o.setOutlineColor(c); w.draw(o);
drawSeg(w, p, p + sf::Vector2f(0.f, -5.f), 2.f, c); drawSeg(w, p, p + sf::Vector2f(4.f, 0.f), 2.f, c); // 3 o'clock
}
static sf::Color shade(sf::Color c, float f, sf::Uint8 a) { return sf::Color((sf::Uint8)(c.r * f), (sf::Uint8)(c.g * f), (sf::Uint8)(c.b * f), a); }
class PlanScreen : public Screen {
App& app; RouteView rv[R_COUNT]; int sel = R_STEALTH; bool drawing = false, compared = false; // sel = route shown in the strip, used by Run
ArrayStack<PlanStep> undoSt, redoSt; std::string msg; bool msgErr = false; // undo mirrors the steps; redo holds undone steps
bool pick[MAX_LOOT]; int bagValue = 0, bagWeight = 0; LootResult res[2]; bool haveRes[2] = { false, false }; std::string lootMsg; Button bGreedy, bExact; // loot: checked items, running totals, last greedy/exact result
Slider scrub; Button bAuto, bCompare, bRun, bDraw, bWait, bCrack, bUndo, bRedo, bBack, bSel[R_COUNT];
public:
PlanScreen(App& a) : app(a), undoSt(MAX_TICKS + 4), redoSt(MAX_TICKS + 4) {
float x = (float)Theme::PANEL_X, bw = 108.f, bh = 34.f, g = 8.f; // three columns of buttons
bAuto.init(app.font, "Auto-plan", x, 136.f, bw, bh); bCompare.init(app.font, "Compare", x + bw + g, 136.f, bw, bh); bRun.init(app.font, "Run", x + 2 * (bw + g), 136.f, bw, bh);
bDraw.init(app.font, "Draw route", x, 178.f, bw, bh); bWait.init(app.font, "Wait", x + bw + g, 178.f, bw, bh); bCrack.init(app.font, "Crack", x + 2 * (bw + g), 178.f, bw, bh);
bUndo.init(app.font, "Undo", x, 220.f, bw, bh); bRedo.init(app.font, "Redo", x + bw + g, 220.f, bw, bh); bBack.init(app.font, "Back", x + 2 * (bw + g), 220.f, bw, bh);
const char* names[R_COUNT] = { "Stealth", "BFS", "Dijkstra", "Mine" };
for (int i = 0; i < R_COUNT; i++) bSel[i].init(app.font, names[i], 24.f + i * 90.f, 668.f, 84.f, 30.f);
scrub.init(x, 104.f, (float)Theme::PANEL_W - 20.f, 0, 1);
bGreedy.init(app.font, "Greedy", x + 110.f, 0.f, 100.f, 26.f); bExact.init(app.font, "Exact", x + 220.f, 0.f, 100.f, 26.f); // y is set when the panel is laid out
for (int i = 0; i < MAX_LOOT; i++) pick[i] = false;
}
float rowH() const { int n = app.level.nLoot; if (n <= 3) return 18.f; return 54.f / (float)n; } // rows shrink so a long list still fits
float tableY() const { return 498.f + rowH() * (float)app.level.nLoot + 6.f; } // buttons sit under the item rows
void totals() { bagValue = 0; bagWeight = 0; for (int i = 0; i < app.level.nLoot; i++) if (pick[i]) { bagValue += app.level.loot[i].value; bagWeight += app.level.loot[i].weight; } app.lootValue = bagValue; } // the bag value feeds the simulation
void applyLoot(const LootResult& r, int which) { for (int i = 0; i < MAX_LOOT; i++) pick[i] = false; for (int i = 0; i < app.level.nLoot; i++) pick[i] = r.take[i]; res[which] = r; haveRes[which] = true; lootMsg = ""; totals(); }
void runLoot(int which) { if (app.level.nLoot == 0) return; if (which == 0) applyLoot(lootGreedy(app.level), 0); else applyLoot(lootExact(app.level), 1); }
void clickLoot(float mx, float my) { // click on a row toggles it unless the bag would overflow
float h = rowH(); for (int i = 0; i < app.level.nLoot; i++) { float y = 498.f + h * (float)i; if (mx < (float)Theme::PANEL_X || mx > (float)(Theme::PANEL_X + Theme::PANEL_W - 20) || my < y || my >= y + h) continue;
if (!pick[i] && bagWeight + app.level.loot[i].weight > app.level.bagCapacity) { lootMsg = "That would go over the bag capacity."; return; }
pick[i] = !pick[i]; lootMsg = ""; totals(); return; }
}
void onEnter() override {
runLoot(1); if (app.level.nLoot == 0) { for (int i = 0; i < MAX_LOOT; i++) pick[i] = false; haveRes[0] = haveRes[1] = false; lootMsg = ""; totals(); } // default bag is the best one; set before the simulation reads lootValue
haveRes[0] = false; lootMsg = "";
app.sim.reset(app.level, app.lootValue); app.sim.refreshForecast(); app.dm.build(app.level, app.sim, 0); // danger map from tick 0
for (int i = 0; i < R_COUNT; i++) { rv[i].have = false; rv[i].plan.ok = false; rv[i].plan.nSteps = 0; rv[i].plan.endTick = 0; rv[i].plan.totalCost = 0; walk(rv[i]); }
undoSt.clear(); redoSt.clear(); drawing = false; compared = false; sel = R_STEALTH; msg = ""; msgErr = false;
scrub.init((float)Theme::PANEL_X, 104.f, (float)Theme::PANEL_W - 20.f, 0, app.level.maxTicks); scrub.setValue(0);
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
std::string verdict(const RouteView& r) const { // plain words for firstCatchTick
if (r.catchT < 0) return "safe, ends at tick " + std::to_string(r.endT);
if (r.catchT > app.level.maxTicks) return "runs out of time";
if (r.catchT == r.blockedT && !r.bad[r.catchT]) return "stopped by a locked door at tick " + std::to_string(r.catchT);
int room = -1; if (r.catchT < TICK_CAP) room = r.roomAt[r.catchT];
if (room < 0) return "caught at tick " + std::to_string(r.catchT);
return "caught at tick " + std::to_string(r.catchT) + " in the " + displayName(app.level.rooms[room].name);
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
int roomAtMouse(float x, float y) const { for (int r = 0; r < app.level.nRooms; r++) { sf::Vector2f p = roomPos(app.level, r); if (std::fabs(x - p.x) <= 48.f && std::fabs(y - p.y) <= 26.f) return r; } return -1; }
void clickRoom(int r) {
RouteView& m = rv[R_MINE]; int last = m.lastRoom; const Level& L = app.level;
if (r == last) { msg = "Use Wait to stay in the " + displayName(L.rooms[r].name) + "."; msgErr = false; return; }
const Edge* e = edgeTo(last, r);
if (e == NULL) { msg = "The " + displayName(L.rooms[r].name) + " is not next to the " + displayName(L.rooms[last].name) + "."; msgErr = true; return; }
push(A_MOVE, r, e->ticks); // vents take edge.ticks ticks
}
bool routeReady(int id) const { if (id == R_MINE) return rv[R_MINE].plan.nSteps > 0; return rv[id].have && rv[id].plan.ok && rv[id].plan.nSteps > 0; }
void refreshButtons() {
RouteView& m = rv[R_MINE]; bWait.enabled = drawing; bCrack.enabled = drawing && m.lastRoom == app.level.vaultRoom && !m.cracked;
bUndo.enabled = !undoSt.empty(); bRedo.enabled = !redoSt.empty(); bRun.enabled = true; if (routeReady(sel)) bRun.setText("Run"); else bRun.setText("By hand"); // no route: Run plays by hand
for (int i = 0; i < R_COUNT; i++) bSel[i].enabled = routeReady(i);
if (drawing) bDraw.setText("Done"); else bDraw.setText("Draw route");
}
void handle(const sf::Event& e) override {
refreshButtons();
if (scrub.handle(e)) return;
if (bAuto.clicked(e)) { autoPlan(); return; }
if (bCompare.clicked(e)) { compare(); return; }
if (bDraw.clicked(e)) { drawing = !drawing; if (drawing) { sel = R_MINE; rv[R_MINE].have = true; msg = "Click a room next to the " + displayName(app.level.rooms[rv[R_MINE].lastRoom].name) + "."; msgErr = false; } else { msg = ""; if (!routeReady(R_MINE)) sel = R_STEALTH; } return; }
if (bWait.clicked(e)) { push(A_WAIT, rv[R_MINE].lastRoom, 1); return; }
if (bCrack.clicked(e)) { push(A_CRACK, rv[R_MINE].lastRoom, app.level.crackTicks); return; }
if (bUndo.clicked(e)) { undo(); return; }
if (bRedo.clicked(e)) { redo(); return; }
if (bRun.clicked(e)) { if (routeReady(sel)) { app.plan = rv[sel].plan; app.plan.ok = true; app.havePlan = true; } else app.havePlan = false; app.go(SC_RUN); return; } // no route: manual play
if (bBack.clicked(e)) { app.back(); return; }
bGreedy.box.setPosition(bGreedy.box.getPosition().x, tableY()); bGreedy.label.setPosition(bGreedy.box.getPosition().x + 12.f, tableY() + 1.f); bExact.box.setPosition(bExact.box.getPosition().x, tableY()); bExact.label.setPosition(bExact.box.getPosition().x + 12.f, tableY() + 1.f);
if (app.level.nLoot > 0 && bGreedy.clicked(e)) { runLoot(0); return; }
if (app.level.nLoot > 0 && bExact.clicked(e)) { runLoot(1); return; }
if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left && e.mouseButton.x >= Theme::PANEL_X && e.mouseButton.y > 452 && e.mouseButton.y < Theme::MAP_BOTTOM) { clickLoot((float)e.mouseButton.x, (float)e.mouseButton.y); return; }
for (int i = 0; i < R_COUNT; i++) if (bSel[i].clicked(e)) { sel = i; return; }
if (e.type == sf::Event::KeyPressed && e.key.control) { // Ctrl+Z undo, Ctrl+Y redo
if (e.key.code == sf::Keyboard::Z) undo(); else if (e.key.code == sf::Keyboard::Y) redo();
return;
}
if (drawing && e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left && e.mouseButton.x < Theme::MAP_W && e.mouseButton.y > Theme::TOP_H && e.mouseButton.y < Theme::MAP_BOTTOM) {
int r = roomAtMouse((float)e.mouseButton.x, (float)e.mouseButton.y); if (r >= 0) clickRoom(r);
}
}
void update(float) override { refreshButtons(); }
sf::Color routeColour(int id) const { if (id == R_STEALTH) return Theme::RouteStealth; if (id == R_BFS) return Theme::RouteBFS; if (id == R_DIJ) return Theme::RouteDijkstra; return Theme::Focus; }
float routeOffset(int id) const { if (id == R_STEALTH) return 0.f; if (id == R_BFS) return -6.f; if (id == R_DIJ) return 6.f; return -12.f; }
void drawGhosts(sf::RenderWindow& w) { // every guard's loop, each guard its own shade of the guard colour
const Level& L = app.level;
for (int g = 0; g < L.nGuards; g++) {
const CircularList<int>& lp = L.guards[g].loop; int n = lp.size(); if (n < 2) continue;
float f = 1.f; if (g % 2 == 1) f = 0.7f; int a = 190 - 40 * (g / 2); if (a < 80) a = 80; // brightness alternates, alpha steps down
sf::Color c = shade(Theme::Guard, f, (sf::Uint8)a); float off = 14.f + 4.f * g; // own lane beside the corridor
for (int i = 0; i < n; i++) drawLink(w, L, lp.at(i), lp.at(i + 1), off, 2.f, c); // at(n) wraps to the first room: closes the loop
}
}
void drawRoute(sf::RenderWindow& w, int id) {
const RouteView& r = rv[id]; const Level& L = app.level; int room = L.startRoom; float thick = 3.f; if (id != sel) thick = 2.f;
for (int i = 0; i < r.plan.nSteps; i++) { const PlanStep& s = r.plan.steps[i]; if (s.act != A_MOVE) continue; drawLink(w, L, room, s.toRoom, routeOffset(id), thick, routeColour(id)); room = s.toRoom; }
}
void drawMarks(sf::RenderWindow& w, int id) { // arrival ticks and WAIT clocks for the selected route
const RouteView& r = rv[id]; const Level& L = app.level; sf::Color c = routeColour(id);
std::string ticks[MAX_ROOMS]; int waits[MAX_ROOMS] = {}; for (int i = 0; i < L.nRooms; i++) waits[i] = 0;
ticks[L.startRoom] = "0"; int prevRoom = L.startRoom;
for (int t = 1; t <= r.endT && t < TICK_CAP; t++) { int rm = r.roomAt[t]; if (rm < 0) continue; if (rm != prevRoom) { if (ticks[rm].size() > 0) ticks[rm] += ", "; ticks[rm] += std::to_string(t); } prevRoom = rm; }
for (int i = 0; i < r.plan.nSteps; i++) if (r.plan.steps[i].act == A_WAIT) { int rm = r.plan.steps[i].toRoom; if (rm >= 0 && rm < L.nRooms) waits[rm]++; }
for (int rm = 0; rm < L.nRooms; rm++) {
sf::Vector2f p = roomPos(L, rm); float by = p.y - 52.f; if (by < (float)Theme::TOP_H + 2.f) by = p.y + 34.f; // below the box when the top bar is in the way
if (ticks[rm].size() > 0) { // arrival tick badge above the top-right corner, clear of the player ring
sf::Text t(ticks[rm], app.bold, Theme::SIZE_SMALL); t.setFillColor(Theme::Bg); sf::FloatRect b = t.getLocalBounds();
float bw = b.width + 10.f; sf::RectangleShape bg(sf::Vector2f(bw, 18.f)); bg.setPosition(p.x + 48.f - bw, by); bg.setFillColor(c); w.draw(bg);
t.setPosition(std::floor(p.x + 48.f - bw + 5.f - b.left), std::floor(by + 1.f)); w.draw(t);
}
if (waits[rm] > 0) { // clock above the top-left corner, with the count when it waits more than once
sf::Vector2f cp(p.x - 40.f, by + 9.f); drawClock(w, cp, c);
if (waits[rm] > 1) drawText(w, app.bold, "x" + std::to_string(waits[rm]), cp.x + 12.f, cp.y - 10.f, Theme::SIZE_SMALL, c);
}
}
}
void drawPanel(sf::RenderWindow& w) {
const Level& L = app.level; float x = (float)Theme::PANEL_X;
sf::RectangleShape bg(sf::Vector2f((float)(Theme::WIN_W - Theme::MAP_W), (float)(Theme::MAP_BOTTOM - Theme::TOP_H))); bg.setPosition((float)Theme::MAP_W, (float)Theme::TOP_H); bg.setFillColor(Theme::Panel); w.draw(bg);
drawText(w, app.bold, "Danger at tick " + std::to_string(scrub.value), x, 70.f, Theme::SIZE_BODY, Theme::Text);
sf::Text head("Danger at tick " + std::to_string(scrub.value), app.bold, Theme::SIZE_BODY); drawText(w, app.font, "of " + std::to_string(L.maxTicks), x + head.getLocalBounds().width + 8.f, 72.f, 16, Theme::TextDim);
scrub.draw(w);
bAuto.draw(w); bCompare.draw(w); bRun.draw(w); bDraw.draw(w); bWait.draw(w); bCrack.draw(w); bUndo.draw(w); bRedo.draw(w); bBack.draw(w);
if (drawing) { sf::RectangleShape o(bDraw.box.getSize()); o.setPosition(bDraw.box.getPosition()); o.setFillColor(sf::Color::Transparent); o.setOutlineThickness(2.f); o.setOutlineColor(Theme::Focus); w.draw(o); }
float y = 274.f; const char* names[R_COUNT] = { "Stealth", "BFS", "Dijkstra", "Mine" };
for (int i = 0; i < R_COUNT; i++) { // one result line per route that exists
const RouteView& r = rv[i]; if (!r.have) continue;
std::string line; sf::Color tc = Theme::Text;
if (i == R_MINE && r.plan.nSteps == 0) { line = "Mine: no steps yet"; tc = Theme::TextDim; }
else if (i == R_STEALTH && !r.plan.ok) { line = "No safe route"; tc = Theme::Guard; }
else line = std::string(names[i]) + ": " + verdict(r);
sf::RectangleShape sw(sf::Vector2f(18.f, 4.f)); sw.setPosition(x, y + 10.f); sw.setFillColor(routeColour(i)); w.draw(sw);
drawText(w, app.font, line, x + 28.f, y, 16, tc); y += 28.f;
}
if (rv[R_MINE].have && rv[R_MINE].plan.nSteps > 0) { drawText(w, app.font, std::to_string(rv[R_MINE].plan.nSteps) + " steps, cost " + std::to_string(rv[R_MINE].plan.totalCost), x + 28.f, y - 6.f, Theme::SIZE_SMALL, Theme::TextDim); y += 18.f; }
if (msg.size() > 0) { sf::Color mc = Theme::TextDim; if (msgErr) mc = Theme::Guard; drawText(w, app.font, msg, x, y + 6.f, 16, mc); }
sf::RectangleShape div(sf::Vector2f((float)Theme::PANEL_W - 20.f, 1.f)); div.setPosition(x, 452.f); div.setFillColor(Theme::BoxOutline); w.draw(div); // below: loot panel
drawLoot(w);
}
static std::string ms3(double ms) { long long v = (long long)(ms * 1000.0 + 0.5); std::string f = std::to_string(v % 1000); while (f.size() < 3) f = "0" + f; return std::to_string(v / 1000) + "." + f; } // milliseconds with 3 decimals
void drawLoot(sf::RenderWindow& w) {
const Level& L = app.level; float x = (float)Theme::PANEL_X, fw = (float)Theme::PANEL_W - 20.f;
drawText(w, app.bold, "Loot", x, 458.f, Theme::SIZE_BODY, Theme::Text);
if (L.nLoot == 0) { drawText(w, app.font, "No loot in this level.", x, 486.f, 16, Theme::TextDim); return; }
std::string wt = "Weight " + std::to_string(bagWeight) + " / " + std::to_string(L.bagCapacity); sf::Text wtx(wt, app.font, 16);
if (lootMsg.size() > 0) { sf::Text mt(lootMsg, app.font, 14); drawText(w, app.font, lootMsg, x + fw - mt.getLocalBounds().width, 462.f, 14, Theme::Guard); } // refusal replaces the weight label
else drawText(w, app.font, wt, x + fw - wtx.getLocalBounds().width, 460.f, 16, Theme::TextDim);
sf::RectangleShape tr(sf::Vector2f(fw, 8.f)); tr.setPosition(x, 484.f); tr.setFillColor(Theme::BoxOutline); w.draw(tr); // meter track
float fr = 0.f; if (L.bagCapacity > 0) fr = (float)bagWeight / (float)L.bagCapacity; if (fr > 1.f) fr = 1.f;
sf::RectangleShape fl(sf::Vector2f(fw * fr, 8.f)); fl.setPosition(x, 484.f); fl.setFillColor(Theme::VaultOutline); w.draw(fl);
float h = rowH(); unsigned fs = 16; if (h < 18.f) fs = 13;
for (int i = 0; i < L.nLoot; i++) {
float y = 498.f + h * (float)i; float bs = 12.f; if (h < 14.f) bs = 9.f;
sf::RectangleShape cb(sf::Vector2f(bs, bs)); cb.setPosition(x + 1.f, y + h / 2.f - bs / 2.f); cb.setFillColor(Theme::Panel); cb.setOutlineThickness(1.f); cb.setOutlineColor(Theme::TextDim); w.draw(cb);
if (pick[i]) { sf::RectangleShape in(sf::Vector2f(bs - 4.f, bs - 4.f)); in.setPosition(x + 3.f, y + h / 2.f - bs / 2.f + 2.f); in.setFillColor(Theme::Text); w.draw(in); }
drawText(w, app.font, displayName(L.loot[i].name), x + 24.f, y, fs, Theme::Text);
drawText(w, app.font, "value " + std::to_string(L.loot[i].value) + "   weight " + std::to_string(L.loot[i].weight), x + 160.f, y, fs, Theme::TextDim);
}
float ty = tableY(); bGreedy.draw(w); bExact.draw(w);
{ // 3-column table: label, Greedy, Exact
const char* lab[4] = { "Value", "Weight", "Steps", "Time (ms)" }; float cy = ty + 29.f;
for (int r = 0; r < 4; r++) {
drawText(w, app.font, lab[r], x, cy, 13, Theme::TextDim);
for (int c = 0; c < 2; c++) { if (!haveRes[c]) continue; const LootResult& q = res[c]; std::string v;
if (r == 0) v = std::to_string(q.value); else if (r == 1) v = std::to_string(q.weight); else if (r == 2) v = std::to_string(q.steps); else v = ms3(q.ms);
drawText(w, app.font, v, x + 110.f + 110.f * (float)c + 12.f, cy, 13, Theme::Text); }
cy += 15.f;
}
}
}
void drawStrip(sf::RenderWindow& w) { // bottom: route selector and one cell per tick
for (int i = 0; i < R_COUNT; i++) { bSel[i].draw(w); if (i == sel && bSel[i].enabled) { sf::RectangleShape o(bSel[i].box.getSize()); o.setPosition(bSel[i].box.getPosition()); o.setFillColor(sf::Color::Transparent); o.setOutlineThickness(2.f); o.setOutlineColor(routeColour(i)); w.draw(o); } }
float x0 = 400.f, cw = 860.f / (float)(app.level.maxTicks + 1); if (cw > 24.f) cw = 24.f; float y0 = 664.f;
drawText(w, app.font, "Timeline", x0, y0 - 14.f + 0.f, 13, Theme::TextDim);
const RouteView& r = rv[sel]; bool show = routeReady(sel);
if (show) for (int t = 0; t <= r.endT && t <= app.level.maxTicks; t++) {
sf::RectangleShape cell(sf::Vector2f(cw - 2.f, 22.f)); cell.setPosition(x0 + t * cw, y0 + 4.f);
if (r.bad[t]) cell.setFillColor(Theme::Guard); else cell.setFillColor(Theme::RouteStealth); w.draw(cell);
}
else drawText(w, app.font, "Press Auto-plan or draw a route to see it tick by tick.", x0, y0 + 6.f, 16, Theme::TextDim);
for (int t = 0; t <= app.level.maxTicks; t += 5) drawText(w, app.font, std::to_string(t), x0 + t * cw + 1.f, y0 + 28.f, 12, Theme::TextDim); // tick numbers
if (!show) return; // no route: no marker
int t = scrub.value; sf::RectangleShape mk(sf::Vector2f(cw + 2.f, 28.f)); mk.setPosition(x0 + t * cw - 2.f, y0 + 1.f); mk.setFillColor(sf::Color::Transparent); mk.setOutlineThickness(2.f); mk.setOutlineColor(Theme::Text); w.draw(mk); // scrubber tick
}
void draw(sf::RenderWindow& w) override {
refreshButtons(); const Level& L = app.level; const DangerMap& dm = app.dm; int t = scrub.value;
GameState s = app.sim.st; s.tick = t; for (int i = 0; i < L.nGuards; i++) s.g[i].room = dm.gpos[i][t]; // guards where the forecast puts them at t
s.p.room = L.startRoom; s.p.transitLeft = 0; const RouteView& r = rv[sel];
if (routeReady(sel)) { int tt = t; if (tt > r.endT) tt = r.endT; // the player along the shown route
if (r.roomAt[tt] >= 0) s.p.room = r.roomAt[tt]; else if (r.roomAt[tt] == -1) { s.p.room = r.fromAt[tt]; s.p.transitTo = r.toAt[tt]; s.p.transitLeft = 1; } }
drawMap(w, app.font, L, s, s, 1.f);
for (int rm = 0; rm < L.nRooms; rm++) { // rooms watched by a camera at t (guard rooms are already tinted)
bool guard = false; for (int i = 0; i < L.nGuards; i++) if (s.g[i].room == rm) guard = true;
if (guard || !dm.seen[rm][t]) continue;
sf::RectangleShape tint(sf::Vector2f(96.f, 52.f)); tint.setOrigin(48.f, 26.f); tint.setPosition(roomPos(L, rm)); tint.setFillColor(Theme::Danger); w.draw(tint);
}
drawGhosts(w);
for (int i = 0; i < R_COUNT; i++) if (i != sel && routeReady(i) && (i != R_BFS || compared) && (i != R_DIJ || compared)) drawRoute(w, i); // selected route last, on top
if (routeReady(sel)) { drawRoute(w, sel); drawMarks(w, sel); }
drawPanel(w); drawStrip(w);
drawTopBar(w, app, displayName(L.title), "Plan");
}
};
Screen* makePlanScreen(App& app) { return new PlanScreen(app); }
