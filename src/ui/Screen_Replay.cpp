// Screen_Replay.cpp: the Replay screen; walks app.frames (a doubly linked list) forward and back, scrubs to any tick and loads a saved run
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Effects.h"
#include "ui/Widgets.h"
#include "systems/Replay.h"
#include <string>
static const float REPLAY_TICK = 0.6f; // seconds per tick at 1x speed, same as the Run screen
static const float PX = 932.f, PY = 74.f, PWID = 332.f, PHGT = 626.f; // right panel frame
static const float IX = 948.f, IW = 300.f; // inner column of the panel
const int REPLAY_LOG_CAP = 160; // events kept from the whole run
class ReplayScreen : public Screen {
public:
ReplayScreen(App& a) : app(a) {
const sf::Font& d = app.display; const sf::Font& ds = app.displaySemi;
styleButton(playBtn, d, "Play", IX, 118.f, IW, 36.f, BS_PRIMARY, 20);
styleButton(backOneBtn, ds, "Step back", IX, 162.f, 146.f, 30.f, BS_SECONDARY, 16); styleButton(stepBtn, ds, "Step", IX + 154.f, 162.f, 146.f, 30.f, BS_SECONDARY, 16);
styleButton(loadBtn, ds, "Load saved run", IX, 200.f, IW, 30.f, BS_SECONDARY, 16);
const char* sp[3] = { "0.5x", "1x", "2x" };
for (int i = 0; i < 3; i++) styleButton(speedBtn[i], ds, sp[i], IX + 102.f * (float)i, 238.f, 96.f, 30.f, BS_SECONDARY, 16);
sf::FloatRect br = backButtonRect(); styleButton(backBtn, ds, "Back", br.left, br.top, br.width, br.height, BS_SECONDARY, 18);
tl.init(16.f, 652.f, 900.f, 48.f, 1);
}
void onEnter() override {
cur = app.frames.head(); idx = 0; playing = false; acc = 0.f; msg = ""; playBtn.setText("Play");
speedIdx = 1; speed = 1.f; buildLog(); syncSlider();
}
void handle(const sf::Event& e) override {
if (backBtn.clicked(e)) { app.back(); return; }
if (playBtn.clicked(e)) togglePlay();
if (stepBtn.clicked(e)) { pause(); stepForward(); }
if (backOneBtn.clicked(e)) { pause(); stepBack(); }
if (loadBtn.clicked(e)) loadSaved();
for (int i = 0; i < 3; i++) if (speedBtn[i].clicked(e)) setSpeed(i);
int v = idx; if (tl.handle(e, v)) { pause(); scrubTo(v); }
if (e.type == sf::Event::KeyPressed) {
if (e.key.code == sf::Keyboard::Space) togglePlay();
else if (e.key.code == sf::Keyboard::Right) { pause(); stepForward(); }
else if (e.key.code == sf::Keyboard::Left) { pause(); stepBack(); }
}
}
void update(float dt) override {
if (cur == NULL || !playing) { acc = 0.f; return; }
acc += dt * speed;
if (acc >= REPLAY_TICK) {
acc -= REPLAY_TICK; stepForward();
if (cur->next == NULL) pause(); // reached the last frame
}
syncSlider();
}
void draw(sf::RenderWindow& w) override {
drawBackdrop(w, app, BD_GRID);
std::string last = "0"; if (app.frames.size() > 0) last = std::to_string(app.frames.size() - 1);
if (cur != NULL) {
const GameState* pv = &cur->data; if (cur->prev != NULL) pv = &cur->prev->data; // snapshot before the current one (itself at the head)
float alpha = 1.f; if (playing && cur->prev != NULL) { alpha = acc / REPLAY_TICK; if (alpha > 1.f) alpha = 1.f; }
drawMap(w, app.font, app.level, *pv, cur->data, alpha, &app.mono);
} else drawMono(w, app.mono, "NO RUN TO REPLAY YET. PLAY A LEVEL FIRST, OR LOAD A SAVED RUN.", 40.f, 90.f, 14, Theme::Label);
tl.draw(w, app, idx, alertAt); // cyan up to the shown frame, red where an alert was raised
drawPanel(w);
drawGameBar(w, app, displayName(app.level.title), "REPLAY", "TICK: " + std::to_string(idx) + " / " + last, -1);
backBtn.draw(w);
}
private:
App& app;
DNode<GameState>* cur = NULL; // the frame on screen
int idx = 0; // index of cur in the list, kept in step with cur
Button playBtn, stepBtn, backOneBtn, loadBtn, speedBtn[3], backBtn; Timeline tl;
bool playing = false; float acc = 0.f, speed = 1.f; int speedIdx = 1;
std::string msg; bool msgErr = false;
int logTick[REPLAY_LOG_CAP]; std::string logText[REPLAY_LOG_CAP]; int nLog = 0; // every event of the run, oldest first
bool alertAt[TICK_CAP]; // frames at which the alert level rose
void buildLog() { // one pass over the frames: what happened at each tick
nLog = 0; for (int i = 0; i < TICK_CAP; i++) alertAt[i] = false;
int i = 0;
for (DNode<GameState>* n = app.frames.head(); n != NULL && n->next != NULL; n = n->next) {
i++; std::string ev[MAX_EVENTS]; int c = stepEvents(app.level, n->data, n->next->data, ev);
for (int k = 0; k < c && nLog < REPLAY_LOG_CAP; k++) { logTick[nLog] = i; logText[nLog] = ev[k]; nLog++; }
if (n->next->data.alert > n->data.alert && i < TICK_CAP) alertAt[i] = true;
}
}
void stepForward() { if (cur != NULL && cur->next != NULL) { cur = cur->next; idx++; syncSlider(); } } // O(1)
void stepBack() { if (cur != NULL && cur->prev != NULL) { cur = cur->prev; idx--; syncSlider(); } } // O(1): the list is doubly linked
void scrubTo(int tick) { // from the head, O(n)
cur = app.frames.head(); idx = 0;
for (int i = 0; i < tick && cur != NULL && cur->next != NULL; i++) { cur = cur->next; idx++; }
syncSlider();
}
void syncSlider() { int m = app.frames.size() - 1; if (m < 0) m = 0; tl.maxT = m; } // the timeline follows the number of frames
void pause() { playing = false; acc = 0.f; playBtn.setText("Play"); }
void togglePlay() {
if (cur == NULL) return;
if (playing) { pause(); return; }
if (cur->next == NULL) scrubTo(0); // at the end: play again from the start
playing = true; acc = 0.f; playBtn.setText("Pause"); syncSlider();
}
void setSpeed(int i) { speedIdx = i; if (i == 0) speed = 0.5f; else if (i == 1) speed = 1.f; else speed = 2.f; }
void fail(const std::string& m) { msg = m; msgErr = true; }
void loadSaved() { // read data/replays/<user>_<level>.txt and rebuild every frame by stepping the simulation
std::string path = "data/replays/" + app.user.name + "_" + app.level.title + ".txt";
std::string lvl; int loot = 0, n = 0;
if (!loadReplay(path.c_str(), lvl, loot, app.acts, n, TICK_CAP)) { fail("No saved run for this level yet."); return; }
if (lvl != app.level.title) { fail("That replay is for another level."); return; }
app.nActs = n; app.lootValue = loot; pause();
app.sim.reset(app.level, loot);
app.frames.clear(); app.frames.push_back(app.sim.st); // frame 0 = start state
for (int i = 0; i < n; i++) { if (!app.sim.step(app.acts[i])) break; app.frames.push_back(app.sim.st); }
cur = app.frames.head(); idx = 0; buildLog(); syncSlider();
msg = "Saved run loaded."; msgErr = false;
}
std::string statusText(int s) const {
if (s == S_WON) return "ESCAPED WITH THE LOOT";
if (s == S_CAUGHT) return "CAUGHT BY A GUARD";
if (s == S_LOCKDOWN) return "LOCKDOWN, TOO MANY ALERTS";
if (s == S_TIMEOUT) return "OUT OF TIME";
return "HEIST IN PROGRESS";
}
std::string actionText(const PlayerAction& a) const {
if (a.type == A_MOVE) return "Move to " + displayName(app.level.rooms[a.arg].name);
if (a.type == A_CRACK) return "Crack the vault";
if (a.type == A_EMP) return "Use EMP";
if (a.type == A_DISGUISE) return "Put on disguise";
if (a.type == A_NOISE) return "Noise maker in " + displayName(app.level.rooms[a.arg].name);
return "Wait";
}
std::string fitMono(const std::string& s, unsigned size, float maxW) const { // shorten a line with ".." until it fits the column
if (monoWidth(app.mono, s, size) <= maxW) return s;
std::string o = s; while (o.size() > 1) { o.erase(o.size() - 1); if (monoWidth(app.mono, o + "..", size) <= maxW) return o + ".."; }
return o;
}
void drawPanel(sf::RenderWindow& w) {
drawControlPanel(w, app, sf::FloatRect(PX, PY, PWID, PHGT), "REPLAY CONTROLS");
bool has = cur != NULL; playBtn.enabled = has; stepBtn.enabled = has; backOneBtn.enabled = has;
playBtn.draw(w); backOneBtn.draw(w); stepBtn.draw(w); loadBtn.draw(w);
for (int i = 0; i < 3; i++) { speedBtn[i].selected = (i == speedIdx); speedBtn[i].draw(w); }
float y = 278.f;
if (has) { // status box: result, alert, loot, the action that led here, score at the end
const GameState& s = cur->data; bool fin = s.status != S_PLAYING; float bh = 90.f; if (fin) bh += 18.f;
drawBox(w, sf::FloatRect(IX, y, IW, bh), MapTheme::InfoFill, Theme::PanelBorder);
sf::Color sc = Theme::Text; if (s.status == S_WON) sc = Theme::Cyan; else if (fin) sc = MapTheme::Pink;
drawMono(w, app.monoMed, fitMono(statusText(s.status), 13, IW - 24.f), IX + 12.f, y + 9.f, 13, sc);
sf::Color ac = Theme::Text; if (s.alert > 0) ac = MapTheme::Pink;
drawMono(w, app.mono, "ALERT: " + std::to_string(s.alert) + " / " + std::to_string(ALERT_LIMIT), IX + 12.f, y + 31.f, 12, ac);
drawMono(w, app.mono, "LOOT IN THE BAG: " + std::to_string(s.lootValue), IX + 12.f, y + 49.f, 12, Theme::Text);
std::string act = "Start of the run"; if (idx > 0) act = "Nothing recorded";
if (idx > 0 && idx - 1 < app.nActs) act = actionText(app.acts[idx - 1]); // the action that led to this frame
drawMono(w, app.mono, fitMono("ACTION: " + upperCase(act), 12, IW - 24.f), IX + 12.f, y + 67.f, 12, Theme::Label);
if (fin) drawMono(w, app.mono, "SCORE: " + std::to_string(s.score), IX + 12.f, y + 85.f, 12, MapTheme::Gold);
y += bh + 8.f;
}
if (msg.size() > 0) { sf::Color c = Theme::Label; if (msgErr) c = MapTheme::Pink; drawMono(w, app.mono, fitMono(upperCase(msg), 11, IW), IX + 2.f, y, 11, c); y += 20.f; }
float logBottom = 612.f; drawBox(w, sf::FloatRect(IX, y, IW, logBottom - y), MapTheme::InfoFill, Theme::PanelBorder); // log: events up to the shown frame
drawMono(w, app.monoMed, "LOG", IX + 12.f, y + 8.f, 12, Theme::Text);
int shown = 0; for (int i = 0; i < nLog; i++) if (logTick[i] <= idx) shown++;
int rows = (int)((logBottom - y - 34.f) / 16.f); if (rows < 1) rows = 1;
int from = shown - rows; if (from < 0) from = 0;
if (shown == 0) drawMono(w, app.mono, "NOTHING YET", IX + 12.f, y + 30.f, 12, Theme::Disabled);
for (int i = from; i < shown; i++) { sf::Color lc = Theme::Label; if (i == shown - 1) lc = Theme::Text; drawMono(w, app.mono, fitMono("t" + std::to_string(logTick[i]) + "  " + upperCase(logText[i]), 12, IW - 24.f), IX + 12.f, y + 30.f + 16.f * (float)(i - from), 12, lc); }
drawMono(w, app.mono, "SPACE PLAYS OR PAUSES", IX, 622.f, 10, Theme::Label);
drawMono(w, app.mono, "LEFT AND RIGHT ARROWS STEP", IX, 636.f, 10, Theme::Label);
}
};
Screen* makeReplayScreen(App& app) { return new ReplayScreen(app); }
