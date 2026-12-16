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
const int FEED_LINES = 6; // feed lines shown in the bottom strip
static PlayerAction planAction(const Plan& p, int tick) { // the action the plan wants at this tick
for (int i = 0; i < p.nSteps; i++) if (p.steps[i].tick == tick) { PlayerAction a; a.type = p.steps[i].act; a.arg = p.steps[i].toRoom; return a; }
PlayerAction w; w.type = A_WAIT; w.arg = 0; return w; // busy ticks (vent, crack) and ticks after the plan: WAIT
}
class RunScreen : public Screen {
public:
RunScreen(App& a) : app(a) {
float x = (float)Theme::PANEL_X;
playBtn.init(app.font, "Play", x, 80.f, 164.f, 40.f); stepBtn.init(app.font, "Step", x + 176.f, 80.f, 164.f, 40.f);
const char* sp[3] = { "0.5x", "1x", "2x" };
for (int i = 0; i < 3; i++) speedBtn[i].init(app.font, sp[i], x + (float)i * 118.f, 132.f, 104.f, 40.f);
backBtn.init(app.font, "Back", x, 596.f, 340.f, 40.f);
}
void onEnter() override {
app.sim.reset(app.level, app.lootValue);
app.frames.clear(); app.frames.push_back(app.sim.st); app.nActs = 0; // frame 0 = start state
prev = app.sim.st; fx.reset(); acc = 0.f; alpha = 1.f; endWait = 0.f; finished = false; playing = false; speedIdx = 1; speed = 1.f;
manual = !app.havePlan; hasQueued = false; noisePending = false; queued.type = A_WAIT; queued.arg = 0;
playBtn.setText("Play"); refreshFeed();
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
drawMap(w, app.font, app.level, prev, app.sim.st, alpha);
fx.draw(w, app.bold, app.level, prev, app.sim.st, alpha); // flash, ripples, question marks over the map
std::string tickText = "Tick " + std::to_string(app.sim.st.tick) + " / " + std::to_string(app.level.maxTicks);
drawTopBar(w, app, displayName(app.level.title), tickText); drawAlertBar(w, app, tickText, app.sim.st.alert);
drawPanel(w); drawFeed(w);
}
private:
App& app;
Button playBtn, stepBtn, speedBtn[3], backBtn;
Effects fx; // alert flash and noise ripples
GameState prev; // state before the last step, for gliding
float acc = 0.f, alpha = 1.f, speed = 1.f, endWait = 0.f; // acc = time into the current tick
bool playing = false, finished = false, manual = false;
int speedIdx = 1; // 0 = 0.5x, 1 = 1x, 2 = 2x
PlayerAction queued; bool hasQueued = false, noisePending = false; // manual mode: the chosen action, and NOISE waiting for a room
std::string feedLines[FEED_LINES]; int nFeed = 0; // newest last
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
refreshFeed();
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
for (int r = 0; r < app.level.nRooms; r++) { sf::Vector2f p = roomPos(app.level, r); if (x >= p.x - 48.f && x <= p.x + 48.f && y >= p.y - 26.f && y <= p.y + 26.f) return r; }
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
void drawButton(sf::RenderWindow& w, Button& b, bool selected) { bool h = b.hot; if (selected) b.hot = true; b.draw(w); b.hot = h; } // selected = drawn in the hover colour
void drawPanel(sf::RenderWindow& w) {
const GameState& s = app.sim.st; const PlayerState& p = s.p;
bool over = s.status != S_PLAYING; playBtn.enabled = !over; stepBtn.enabled = !over;
drawButton(w, playBtn, false); drawButton(w, stepBtn, false);
for (int i = 0; i < 3; i++) drawButton(w, speedBtn[i], i == speedIdx);
drawButton(w, backBtn, false);
float x = (float)Theme::PANEL_X, y = 192.f; const float LH = 26.f; // line height
std::string mode = "Following the plan"; if (manual) mode = "Manual control";
drawText(w, app.bold, mode, x, y, Theme::SIZE_BODY, Theme::Text); y += LH + 4.f;
drawText(w, app.font, "Next: " + nextText(), x, y, Theme::SIZE_BODY, Theme::Text); y += LH;
drawGadgets(w, x, y); y += 48.f;
drawKeys(w, x, y); y += 32.f;
drawText(w, app.font, "Loot in the bag: " + std::to_string(s.lootValue), x, y, Theme::SIZE_BODY, Theme::Text); y += LH;
if (p.disguiseUntil > s.tick) { drawText(w, app.font, "Disguised for " + std::to_string(p.disguiseUntil - s.tick) + " ticks", x, y, Theme::SIZE_BODY, Theme::Text); y += LH; }
if (s.tick < s.empUntil) { drawText(w, app.font, "EMP: " + std::to_string(s.empUntil - s.tick) + " ticks", x, y, Theme::SIZE_BODY, Theme::Vent); y += LH; } // cameras are off
if (manual) { // controls hint, wrapped by hand to fit the panel
y += 12.f;
drawText(w, app.font, "Click a neighbouring room to move.", x, y, Theme::SIZE_SMALL, Theme::TextDim); y += 20.f;
drawText(w, app.font, "W wait, C crack, 1 EMP, 2 disguise,", x, y, Theme::SIZE_SMALL, Theme::TextDim); y += 20.f;
drawText(w, app.font, "3 noise. Space plays or pauses.", x, y, Theme::SIZE_SMALL, Theme::TextDim);
} else drawText(w, app.font, "Space plays or pauses.", x, y + 12.f, Theme::SIZE_SMALL, Theme::TextDim);
}
void drawGadgets(sf::RenderWindow& w, float x, float y) { // one icon per gadget type: Vent circle, letter, count
const char* letter[3] = { "E", "D", "N" }; const char* label[3] = { "EMP", "Disguise", "Noise maker" };
for (int g = 0; g < 3; g++) {
int n = app.sim.st.p.gadget[g]; float gx = x + (float)g * 112.f;
sf::Color fc = Theme::Vent; if (n == 0) fc.a = 80; // none left: faded
sf::CircleShape c(10.f); c.setOrigin(10.f, 10.f); c.setPosition(gx + 10.f, y + 12.f); c.setFillColor(fc); w.draw(c);
sf::Text lt(letter[g], app.bold, 14); lt.setFillColor(Theme::Bg); sf::FloatRect lb = lt.getLocalBounds(); lt.setPosition(std::floor(gx + 10.f - lb.width / 2.f - lb.left), std::floor(y + 12.f - 10.f)); w.draw(lt);
sf::Text ct(sf::String(L"\u00D7") + std::to_string(n), app.font, Theme::SIZE_BODY); ct.setFillColor(Theme::Text); ct.setPosition(gx + 26.f, y + 1.f); w.draw(ct);
drawText(w, app.font, label[g], gx, y + 26.f, 13, Theme::TextDim);
}
}
void drawKeys(sf::RenderWindow& w, float x, float y) { // one small Locked-colour tile per key in the level; outlined until picked up
drawText(w, app.font, "Keys", x, y, Theme::SIZE_BODY, Theme::Text);
if (app.level.nKeys == 0) { drawText(w, app.font, "none in this level", x + 60.f, y + 2.f, Theme::SIZE_SMALL, Theme::TextDim); return; }
for (int k = 0; k < app.level.nKeys; k++) {
int id = app.level.keys[k].keyId; bool held = (app.sim.st.p.keyMask & (1 << (id - 1))) != 0;
sf::RectangleShape r(sf::Vector2f(26.f, 20.f)); r.setPosition(x + 60.f + (float)k * 32.f, y + 3.f);
sf::Color tc = Theme::Bg;
if (held) r.setFillColor(Theme::Locked); else { r.setFillColor(sf::Color::Transparent); r.setOutlineThickness(-1.5f); r.setOutlineColor(Theme::BoxOutline); tc = Theme::TextDim; }
w.draw(r);
sf::Text t(std::to_string(id), app.bold, 14); t.setFillColor(tc); sf::FloatRect b = t.getLocalBounds(); t.setPosition(std::floor(r.getPosition().x + 13.f - b.width / 2.f - b.left), std::floor(r.getPosition().y + 10.f - 9.f)); w.draw(t);
}
}
std::string fitText(const std::string& s, float maxW) const { // shorten a line with ".." until it fits the column
sf::Text t(s, app.font, Theme::SIZE_SMALL); if (t.getLocalBounds().width <= maxW) return s;
std::string o = s; while (o.size() > 1) { o.erase(o.size() - 1); t.setString(o + ".."); if (t.getLocalBounds().width <= maxW) return o + ".."; }
return o;
}
void refreshFeed() { // copy the last lines of the feed; a full dequeue/enqueue cycle leaves the queue unchanged
int n = app.sim.feed.size(); nFeed = 0;
for (int i = 0; i < n; i++) {
std::string m = app.sim.feed.dequeue(); app.sim.feed.enqueue(m);
if (i >= n - FEED_LINES) feedLines[nFeed++] = m; // keep only the newest FEED_LINES
}
}
void drawFeed(sf::RenderWindow& w) {
sf::RectangleShape line(sf::Vector2f((float)Theme::WIN_W, 1.f)); line.setPosition(0.f, (float)Theme::STRIP_Y); line.setFillColor(Theme::BoxOutline); w.draw(line);
for (int i = 0; i < nFeed; i++) { // two columns of three, read left column first, newest last
float x = 24.f, y = (float)Theme::STRIP_Y + 6.f + (float)(i % 3) * 20.f;
if (i >= 3) x = 480.f;
sf::Color fc = Theme::TextDim; if (i == nFeed - 1) fc = Theme::Text; // newest line stands out
drawText(w, app.font, fitText(feedLines[i], 430.f), x, y, Theme::SIZE_SMALL, fc);
}
}
};
Screen* makeRunScreen(App& app) { return new RunScreen(app); }
