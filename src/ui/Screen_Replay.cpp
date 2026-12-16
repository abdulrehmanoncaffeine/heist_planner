// Screen_Replay.cpp: the Replay screen; walks app.frames (a doubly linked list) forward and back, scrubs to any tick and loads a saved run
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "systems/Replay.h"
#include <string>
static const float REPLAY_TICK = 0.6f; // seconds per tick at 1x speed, same as the Run screen
class ReplayScreen : public Screen {
public:
ReplayScreen(App& a) : app(a) {
float x = (float)Theme::PANEL_X;
playBtn.init(app.font, "Play", x, 80.f, 164.f, 40.f); stepBtn.init(app.font, "Step", x + 176.f, 80.f, 164.f, 40.f);
backOneBtn.init(app.font, "Step back", x, 132.f, 164.f, 40.f); loadBtn.init(app.font, "Load saved run", x + 176.f, 132.f, 164.f, 40.f);
const char* sp[3] = { "0.5x", "1x", "2x" };
for (int i = 0; i < 3; i++) speedBtn[i].init(app.font, sp[i], x + (float)i * 118.f, 184.f, 104.f, 40.f);
backBtn.init(app.font, "Back", x, 596.f, 340.f, 40.f);
scrub.init(24.f, 688.f, 760.f, 0, 0);
}
void onEnter() override {
cur = app.frames.head(); idx = 0; playing = false; acc = 0.f; msg = ""; playBtn.setText("Play");
speedIdx = 1; speed = 1.f; syncSlider();
}
void handle(const sf::Event& e) override {
if (backBtn.clicked(e)) { app.back(); return; }
if (playBtn.clicked(e)) togglePlay();
if (stepBtn.clicked(e)) { pause(); stepForward(); }
if (backOneBtn.clicked(e)) { pause(); stepBack(); }
if (loadBtn.clicked(e)) loadSaved();
for (int i = 0; i < 3; i++) if (speedBtn[i].clicked(e)) setSpeed(i);
if (scrub.handle(e)) { pause(); scrubTo(scrub.value); }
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
std::string last = "0"; if (app.frames.size() > 0) last = std::to_string(app.frames.size() - 1);
std::string tt = "Tick " + std::to_string(idx) + " / " + last;
drawTopBar(w, app, "Replay: " + displayName(app.level.title), tt);
if (cur != NULL) {
const GameState* pv = &cur->data; if (cur->prev != NULL) pv = &cur->prev->data; // snapshot before the current one (itself at the head)
float alpha = 1.f; if (playing && cur->prev != NULL) { alpha = acc / REPLAY_TICK; if (alpha > 1.f) alpha = 1.f; }
drawMap(w, app.font, app.level, *pv, cur->data, alpha);
} else drawText(w, app.font, "No run to replay yet. Play a level first, or load a saved run.", 40.f, 90.f, Theme::SIZE_BODY, Theme::TextDim);
drawPanel(w); drawStrip(w);
}
private:
App& app;
DNode<GameState>* cur = NULL; // the frame on screen
int idx = 0; // index of cur in the list, kept in step with cur
Button playBtn, stepBtn, backOneBtn, loadBtn, speedBtn[3], backBtn; Slider scrub;
bool playing = false; float acc = 0.f, speed = 1.f; int speedIdx = 1;
std::string msg; bool msgErr = false;
void stepForward() { if (cur != NULL && cur->next != NULL) { cur = cur->next; idx++; syncSlider(); } } // O(1)
void stepBack() { if (cur != NULL && cur->prev != NULL) { cur = cur->prev; idx--; syncSlider(); } } // O(1): the list is doubly linked
void scrubTo(int tick) { // from the head, O(n)
cur = app.frames.head(); idx = 0;
for (int i = 0; i < tick && cur != NULL && cur->next != NULL; i++) { cur = cur->next; idx++; }
}
void syncSlider() { scrub.maxV = app.frames.size() - 1; if (scrub.maxV < 0) scrub.maxV = 0; if (!scrub.dragging) scrub.setValue(idx); }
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
cur = app.frames.head(); idx = 0; syncSlider();
msg = "Saved run loaded."; msgErr = false;
}
std::string statusText(int s) const {
if (s == S_WON) return "Escaped with the loot";
if (s == S_CAUGHT) return "Caught by a guard";
if (s == S_LOCKDOWN) return "Lockdown, too many alerts";
if (s == S_TIMEOUT) return "Out of time";
return "Heist in progress";
}
std::string actionText(const PlayerAction& a) const {
if (a.type == A_MOVE) return "Move to " + displayName(app.level.rooms[a.arg].name);
if (a.type == A_CRACK) return "Crack the vault";
if (a.type == A_EMP) return "Use EMP";
if (a.type == A_DISGUISE) return "Put on disguise";
if (a.type == A_NOISE) return "Noise maker in " + displayName(app.level.rooms[a.arg].name);
return "Wait";
}
void drawButton(sf::RenderWindow& w, Button& b, bool selected) { bool h = b.hot; if (selected) b.hot = true; b.draw(w); b.hot = h; } // selected = drawn in the hover colour
void drawPanel(sf::RenderWindow& w) {
bool has = cur != NULL; playBtn.enabled = has; stepBtn.enabled = has; backOneBtn.enabled = has;
drawButton(w, playBtn, false); drawButton(w, stepBtn, false); drawButton(w, backOneBtn, false); drawButton(w, loadBtn, false);
for (int i = 0; i < 3; i++) drawButton(w, speedBtn[i], i == speedIdx);
drawButton(w, backBtn, false);
float x = (float)Theme::PANEL_X, y = 244.f; const float LH = 26.f;
if (has) {
const GameState& s = cur->data;
drawText(w, app.bold, statusText(s.status), x, y, Theme::SIZE_BODY, Theme::Text); y += LH + 4.f;
sf::Color ac = Theme::Text; if (s.alert > 0) ac = Theme::Guard;
drawText(w, app.font, "Alert " + std::to_string(s.alert) + " / " + std::to_string(ALERT_LIMIT), x, y, Theme::SIZE_BODY, ac); y += LH;
drawText(w, app.font, "Loot in the bag: " + std::to_string(s.lootValue), x, y, Theme::SIZE_BODY, Theme::Text); y += LH;
std::string act = "Start of the run"; if (idx > 0) act = "Nothing recorded";
if (idx > 0 && idx - 1 < app.nActs) act = actionText(app.acts[idx - 1]); // the action that led to this frame
drawText(w, app.font, "Action: " + act, x, y, Theme::SIZE_BODY, Theme::Text); y += LH;
if (s.status != S_PLAYING) { drawText(w, app.font, "Score: " + std::to_string(s.score), x, y, Theme::SIZE_BODY, Theme::Text); y += LH; }
}
if (msg.size() > 0) { sf::Color c = Theme::Text; if (msgErr) c = Theme::Guard; drawText(w, app.font, msg, x, y + 8.f, Theme::SIZE_SMALL, c); }
drawText(w, app.font, "Space plays or pauses. Left and right arrows step.", x, 566.f, Theme::SIZE_SMALL, Theme::TextDim);
}
void drawStrip(sf::RenderWindow& w) {
sf::RectangleShape line(sf::Vector2f((float)Theme::WIN_W, 1.f)); line.setPosition(0.f, (float)Theme::STRIP_Y); line.setFillColor(Theme::BoxOutline); w.draw(line);
drawText(w, app.font, "Scrub the run", 24.f, 658.f, Theme::SIZE_SMALL, Theme::TextDim);
scrub.draw(w);
std::string last = "0"; if (app.frames.size() > 0) last = std::to_string(app.frames.size() - 1);
drawText(w, app.font, "Tick " + std::to_string(idx) + " / " + last, 810.f, 680.f, Theme::SIZE_BODY, Theme::Text);
}
};
Screen* makeReplayScreen(App& app) { return new ReplayScreen(app); }
