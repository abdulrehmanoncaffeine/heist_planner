// Screen_Run.cpp: the Run screen; a tick timer steps the simulation from the plan or from the player's clicks and keys
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Effects.h"
#include "ui/Widgets.h"
#include <string>
#include <cmath>
const float TICK_LEN = 0.6f; // seconds per tick at 1x speed
const float END_DELAY = 0.8f; // seconds the final move stays on screen before Result
const int LOG_CAP = 96; // events kept in the log
static const float PX = 932.f, PY = 74.f, PWID = 332.f, PHGT = 626.f; // right panel frame
static const float IX = 948.f, IW = 300.f; // inner column of the panel
static PlayerAction planAction(const Plan& p, int tick) { // the action the plan wants at this tick
for (int i = 0; i < p.nSteps; i++) if (p.steps[i].tick == tick) { PlayerAction a; a.type = p.steps[i].act; a.arg = p.steps[i].toRoom; return a; }
PlayerAction w; w.type = A_WAIT; w.arg = 0; return w; // busy ticks (vent, crack) and ticks after the plan: WAIT
}
class RunScreen : public Screen {
public:
RunScreen(App& a) : app(a) {
const sf::Font& d = app.display; const sf::Font& ds = app.displaySemi;
styleButton(playBtn, d, "Play", IX, 118.f, IW, 36.f, BS_PRIMARY, 20); styleButton(stepBtn, ds, "Step", IX, 162.f, 69.f, 30.f, BS_SECONDARY, 16);
const char* sp[3] = { "0.5x", "1x", "2x" };
for (int i = 0; i < 3; i++) styleButton(speedBtn[i], ds, sp[i], IX + 77.f * (float)(i + 1), 162.f, 69.f, 30.f, BS_SECONDARY, 16);
sf::FloatRect br = backButtonRect(); styleButton(backBtn, ds, "Back", br.left, br.top, br.width, br.height, BS_SECONDARY, 18);
tl.init(16.f, 652.f, 900.f, 48.f, 1);
}
void onEnter() override {
app.sim.reset(app.level, app.lootValue);
app.frames.clear(); app.frames.push_back(app.sim.st); app.nActs = 0; // frame 0 = start state
prev = app.sim.st; fx.reset(); acc = 0.f; alpha = 1.f; endWait = 0.f; finished = false; playing = false; speedIdx = 1; speed = 1.f;
manual = !app.havePlan; hasQueued = false; noisePending = false; queued.type = A_WAIT; queued.arg = 0;
nLog = 0; for (int i = 0; i < TICK_CAP; i++) alertAt[i] = false;
tl.init(16.f, 652.f, 900.f, 48.f, app.level.maxTicks);
playBtn.setText("Play");
}
void handle(const sf::Event& e) override {
if (backBtn.clicked(e)) { app.back(); return; }
bool over = app.sim.st.status != S_PLAYING; // run ended: only Back works
if (playBtn.clicked(e) && !over) togglePlay();
if (stepBtn.clicked(e) && !over) { tick(); acc = 0.f; alpha = 0.f; } // one tick now, then glide
for (int i = 0; i < 3; i++) if (speedBtn[i].clicked(e)) setSpeed(i);
if (over) return;
if (e.type == sf::Event::KeyPressed) {
if (e.key.code == sf::Keyboard::Space) togglePlay();
else if (manual) handleKey(e.key.code);
}
if (manual && e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) handleClick((float)e.mouseButton.x, (float)e.mouseButton.y);
}
void update(float dt) override {
fx.update(dt); // effect timers run in real seconds
if (app.sim.st.status != S_PLAYING) { // run over: finish the last glide, then show Result
alpha += dt * speed / TICK_LEN; if (alpha > 1.f) alpha = 1.f;
endWait += dt;
if (!finished && endWait >= END_DELAY) { finished = true; app.go(SC_RESULT); } // go ignores it while Result has no screen
return;
}
if (!playing) { if (acc < TICK_LEN) { acc += dt * speed; if (acc > TICK_LEN) acc = TICK_LEN; } alpha = acc / TICK_LEN; return; } // paused: finish the glide only
acc += dt * speed;
if (acc >= TICK_LEN) { acc -= TICK_LEN; tick(); }
alpha = acc / TICK_LEN; if (alpha > 1.f) alpha = 1.f;
}
void draw(sf::RenderWindow& w) override {
drawBackdrop(w, app, BD_GRID);
drawMap(w, app.font, app.level, prev, app.sim.st, alpha, &app.mono);
fx.draw(w, app.bold, app.level, prev, app.sim.st, alpha); // flash, ripples, question marks over the map
tl.draw(w, app, app.sim.st.tick, alertAt); // cells go cyan up to the current tick, red where an alert was raised
drawPanel(w);
drawGameBar(w, app, displayName(app.level.title), "RUN", "TICK: " + std::to_string(app.sim.st.tick) + " / " + std::to_string(app.level.maxTicks), app.sim.st.alert);
backBtn.draw(w);
}
private:
App& app;
Button playBtn, stepBtn, speedBtn[3], backBtn;
Effects fx; // alert flash and noise ripples
Timeline tl; // bottom bar, drawn only
GameState prev; // state before the last step, for gliding
float acc = 0.f, alpha = 1.f, speed = 1.f, endWait = 0.f; // acc = time into the current tick
bool playing = false, finished = false, manual = false;
int speedIdx = 1; // 0 = 0.5x, 1 = 1x, 2 = 2x
PlayerAction queued; bool hasQueued = false, noisePending = false; // manual mode: the chosen action, and NOISE waiting for a room
int logTick[LOG_CAP]; std::string logText[LOG_CAP]; int nLog = 0; // event log, newest last
bool alertAt[TICK_CAP]; // ticks at which the alert level rose
void togglePlay() { playing = !playing; if (playing) playBtn.setText("Pause"); else playBtn.setText("Play"); }
void setSpeed(int i) { speedIdx = i; if (i == 0) speed = 0.5f; else if (i == 1) speed = 1.f; else speed = 2.f; }
bool busy() const { return app.sim.st.p.transitLeft > 0 || app.sim.st.p.crackLeft > 0; } // in a vent or cracking: the sim ignores new actions
PlayerAction nextAction() { // what this tick applies
if (!manual) return planAction(app.plan, app.sim.st.tick);
PlayerAction a; a.type = A_WAIT; a.arg = 0;
if (busy() || !hasQueued) return a; // busy ticks record WAIT, the queued action waits its turn
a = queued; hasQueued = false; return a;
}
void tick() { // one simulation step, recorded for replay
if (app.sim.st.status != S_PLAYING || app.nActs >= TICK_CAP) return; // TICK_CAP = size of acts
prev = app.sim.st; // snapshot before stepping
PlayerAction a = nextAction();
app.sim.step(a); app.acts[app.nActs++] = a; app.frames.push_back(app.sim.st);
fx.onStep(app.level, prev, app.sim.st); // compare the two snapshots for new effects
std::string ev[MAX_EVENTS]; int n = stepEvents(app.level, prev, app.sim.st, ev); // what happened this tick, for the log
for (int i = 0; i < n; i++) { if (nLog >= LOG_CAP) { for (int k = 1; k < nLog; k++) { logTick[k - 1] = logTick[k]; logText[k - 1] = logText[k]; } nLog--; } logTick[nLog] = app.sim.st.tick; logText[nLog] = ev[i]; nLog++; }
if (app.sim.st.alert > prev.alert && app.sim.st.tick < TICK_CAP) alertAt[app.sim.st.tick] = true;
if (app.sim.st.status != S_PLAYING) { playing = false; playBtn.setText("Play"); endWait = 0.f; }
}
void queue(ActionType t, int arg) { queued.type = t; queued.arg = arg; hasQueued = true; noisePending = false; }
void handleKey(sf::Keyboard::Key k) {
if (k == sf::Keyboard::W) queue(A_WAIT, 0);
else if (k == sf::Keyboard::C) queue(A_CRACK, 0);
else if (k == sf::Keyboard::Num1 || k == sf::Keyboard::Numpad1) queue(A_EMP, 0);
else if (k == sf::Keyboard::Num2 || k == sf::Keyboard::Numpad2) queue(A_DISGUISE, 0);
else if (k == sf::Keyboard::Num3 || k == sf::Keyboard::Numpad3) { noisePending = true; hasQueued = false; } // the target room comes from the next click
}
int roomAt(float x, float y) const { // room whose box contains the point, or -1
sf::Vector2f hf = roomHalf(app.level);
for (int r = 0; r < app.level.nRooms; r++) { sf::Vector2f p = roomPos(app.level, r); if (x >= p.x - hf.x && x <= p.x + hf.x && y >= p.y - hf.y && y <= p.y + hf.y) return r; }
return -1;
}
void handleClick(float x, float y) {
if (x >= (float)Theme::MAP_W || y < (float)Theme::TOP_H || y >= (float)Theme::MAP_BOTTOM) return; // map clicks only
int r = roomAt(x, y); if (r < 0) return;
if (noisePending) { queue(A_NOISE, r); return; } // range is checked by the simulation
int here = app.sim.st.p.room; // p.room keeps the origin during a vent crossing
for (LNode<Edge>* n = app.level.adj[here].head(); n != NULL; n = n->next) if (n->data.to == r) { queue(A_MOVE, r); return; } // locked doors too: the sim decides
}
std::string actionText(const PlayerAction& a) const { // plain words for an action
if (a.type == A_MOVE) return "Move to " + displayName(app.level.rooms[a.arg].name);
if (a.type == A_CRACK) return "Crack the vault";
if (a.type == A_EMP) return "Use EMP";
if (a.type == A_DISGUISE) return "Put on disguise";
if (a.type == A_NOISE) return "Noise maker in " + displayName(app.level.rooms[a.arg].name);
return "Wait";
}
std::string nextText() const { // the "Next" status line
const PlayerState& p = app.sim.st.p;
if (app.sim.st.status != S_PLAYING) return "Run over";
if (p.transitLeft > 0) return "Crawling through a vent";
if (p.crackLeft > 0) return "Cracking the vault";
if (!manual) return actionText(planAction(app.plan, app.sim.st.tick));
if (noisePending) return "Noise maker: click a room";
if (hasQueued) return actionText(queued);
return "Wait (nothing chosen)";
}
std::string fitMono(const std::string& s, unsigned size, float maxW) const { // shorten a line with ".." until it fits the column
if (monoWidth(app.mono, s, size) <= maxW) return s;
std::string o = s; while (o.size() > 1) { o.erase(o.size() - 1); if (monoWidth(app.mono, o + "..", size) <= maxW) return o + ".."; }
return o;
}
void drawPanel(sf::RenderWindow& w) {
const GameState& s = app.sim.st; const PlayerState& p = s.p;
drawControlPanel(w, app, sf::FloatRect(PX, PY, PWID, PHGT), "RUN CONTROLS");
bool over = s.status != S_PLAYING; playBtn.enabled = !over; stepBtn.enabled = !over;
playBtn.draw(w); stepBtn.draw(w);
for (int i = 0; i < 3; i++) { speedBtn[i].selected = (i == speedIdx); speedBtn[i].draw(w); }
float y = 202.f; // status box: mode and next action
drawBox(w, sf::FloatRect(IX, y, IW, 56.f), MapTheme::InfoFill, Theme::PanelBorder);
std::string mode = "FOLLOWING THE PLAN"; if (manual) mode = "MANUAL CONTROL";
drawMono(w, app.monoMed, mode, IX + 12.f, y + 9.f, 13, Theme::Text);
drawMono(w, app.mono, fitMono("NEXT: " + upperCase(nextText()), 12, IW - 24.f), IX + 12.f, y + 31.f, 12, Theme::Label);
y += 64.f; // inventory box: gadgets, keys, loot, timers
float lines = 0.f; if (p.disguiseUntil > s.tick) lines += 1.f; if (s.tick < s.empUntil) lines += 1.f;
float ih = 112.f + 18.f * lines; drawBox(w, sf::FloatRect(IX, y, IW, ih), MapTheme::InfoFill, Theme::PanelBorder);
drawGadgets(w, IX + 12.f, y + 10.f);
drawKeys(w, IX + 12.f, y + 54.f);
float ly = y + 80.f;
drawMono(w, app.mono, "LOOT IN THE BAG:", IX + 12.f, ly, 12, Theme::Label); std::string lv = std::to_string(s.lootValue); drawMono(w, app.mono, lv, IX + IW - 12.f - monoWidth(app.mono, lv, 13), ly, 13, MapTheme::Gold); ly += 18.f;
if (p.disguiseUntil > s.tick) { drawMono(w, app.mono, "DISGUISED FOR " + std::to_string(p.disguiseUntil - s.tick) + " TICKS", IX + 12.f, ly, 12, Theme::Text); ly += 18.f; }
if (s.tick < s.empUntil) { drawMono(w, app.mono, "EMP: " + std::to_string(s.empUntil - s.tick) + " TICKS", IX + 12.f, ly, 12, Theme::Cyan); ly += 18.f; } // cameras are off
y += ih + 8.f; // log box fills the rest down to the hint lines
float logBottom = 612.f; drawBox(w, sf::FloatRect(IX, y, IW, logBottom - y), MapTheme::InfoFill, Theme::PanelBorder);
drawMono(w, app.monoMed, "LOG", IX + 12.f, y + 8.f, 12, Theme::Text);
int rows = (int)((logBottom - y - 34.f) / 16.f); if (rows < 1) rows = 1;
int from = nLog - rows; if (from < 0) from = 0;
if (nLog == 0) drawMono(w, app.mono, "NOTHING YET", IX + 12.f, y + 30.f, 12, Theme::Disabled);
for (int i = from; i < nLog; i++) { sf::Color lc = Theme::Label; if (i == nLog - 1) lc = Theme::Text; drawMono(w, app.mono, fitMono("t" + std::to_string(logTick[i]) + "  " + upperCase(logText[i]), 12, IW - 24.f), IX + 12.f, y + 30.f + 16.f * (float)(i - from), 12, lc); }
float hy = 622.f; // controls hint
if (manual) {
drawMono(w, app.mono, "CLICK A NEIGHBOURING ROOM TO MOVE", IX, hy, 10, Theme::Label); hy += 14.f;
drawMono(w, app.mono, "W WAIT  C CRACK  1 EMP  2 DISGUISE  3 NOISE", IX, hy, 10, Theme::Label); hy += 14.f;
}
drawMono(w, app.mono, "SPACE PLAYS OR PAUSES", IX, hy, 10, Theme::Label);
}
void drawGadgets(sf::RenderWindow& w, float x, float y) { // one icon per gadget type: Vent circle, letter, count
const char* letter[3] = { "E", "D", "N" }; const char* label[3] = { "EMP", "DISGUISE", "NOISE" };
for (int g = 0; g < 3; g++) {
int n = app.sim.st.p.gadget[g]; float gx = x + (float)g * 92.f;
sf::Color fc = Theme::Vent; if (n == 0) fc.a = 70; // none left: faded
sf::CircleShape c(9.f, 20); c.setOrigin(9.f, 9.f); c.setPosition(gx + 9.f, y + 9.f); c.setFillColor(fc); w.draw(c);
sf::Text lt(letter[g], app.mono, 12); lt.setFillColor(Theme::Bg); sf::FloatRect lb = lt.getLocalBounds(); lt.setPosition(std::floor(gx + 9.f - lb.width / 2.f - lb.left), std::floor(y + 9.f - 8.f)); w.draw(lt);
drawMono(w, app.mono, "x" + std::to_string(n), gx + 24.f, y + 2.f, 14, Theme::Text);
drawMono(w, app.mono, label[g], gx, y + 22.f, 10, Theme::Label);
}
}
void drawKeys(sf::RenderWindow& w, float x, float y) { // one small Locked-colour tile per key in the level; outlined until picked up
drawMono(w, app.mono, "KEYS:", x, y + 3.f, 12, Theme::Label);
if (app.level.nKeys == 0) { drawMono(w, app.mono, "NONE IN THIS LEVEL", x + 52.f, y + 3.f, 11, Theme::Disabled); return; }
for (int k = 0; k < app.level.nKeys; k++) {
int id = app.level.keys[k].keyId; bool held = (app.sim.st.p.keyMask & (1 << (id - 1))) != 0;
sf::RectangleShape r(sf::Vector2f(24.f, 18.f)); r.setPosition(x + 52.f + (float)k * 30.f, y);
sf::Color tc = Theme::Bg;
if (held) r.setFillColor(Theme::Locked); else { r.setFillColor(sf::Color::Transparent); r.setOutlineThickness(-1.f); r.setOutlineColor(Theme::BoxOutline); tc = Theme::TextDim; }
w.draw(r);
sf::Text t(std::to_string(id), app.mono, 12); t.setFillColor(tc); sf::FloatRect b = t.getLocalBounds(); t.setPosition(std::floor(r.getPosition().x + 12.f - b.width / 2.f - b.left), std::floor(r.getPosition().y + 9.f - 8.f)); w.draw(t);
}
}
};
Screen* makeRunScreen(App& app) { return new RunScreen(app); }
