// Screen_Bench.cpp: the Benchmark screen; sorting table for four sizes, a bar chart at n = 5000 and planner timings on ring levels
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/Theme.h"
#include "systems/SortBench.h"
#include "core/Bench.h"
#include <string>
#include <cstdio>

const int BN_SIZES = 4;               // table column groups
const int BN_ALGOS = 5;               // bubble, insertion, selection, merge, quick
const int BN_RINGS = 3;               // planner ring sizes
const int BN_SIZE[BN_SIZES] = { 100, 500, 2000, 5000 }; // array sizes, same as the guide
const int BN_ROOMS[BN_RINGS] = { 10, 30, 60 };           // rooms in the planner rings
const int BN_REPS = 20;               // planner calls averaged per ring
const float BN_TX = 40.f;             // table left edge
const float BN_CLASS_X = 130.f;       // complexity class column
const float BN_GROUP_X = 250.f;       // first size group
const float BN_GROUP_W = 162.f;       // width of one size group
const float BN_ROW_H = 32.f;          // table row height
const float BN_ROWS_Y = 136.f;        // first table row
const float BN_BAR_X = 130.f;         // chart bars start here
const float BN_BAR_MAX = 560.f;       // longest bar
const float BN_BAR_Y = 404.f;         // first chart row
const float BN_BAR_ROW = 40.f;        // chart row height

enum BenchState { BS_PENDING, BS_ARMED, BS_DONE }; // pending = first frame shows the wait text, armed = measure on the next update

static sf::Text mk(const sf::Font& f, const std::string& s, unsigned size, sf::Color c) { // text from UTF-8 so the superscript and middle dot show
sf::Text t; t.setFont(f); t.setString(sf::String::fromUtf8(s.begin(), s.end())); t.setCharacterSize(size); t.setFillColor(c); return t;
}

class BenchScreen : public Screen {
public:
BenchScreen(App& a) : app(a) {
ring = new Level(); // Level is big and non-copyable, so it lives on the heap and is reused
chartBtn[0].init(app.font, "Comparisons", 640.f, 342.f, 120.f, 36.f);
chartBtn[1].init(app.font, "Time", 770.f, 342.f, 130.f, 36.f);
againBtn.init(app.font, "Run again", (float)Theme::PANEL_X, 548.f, 340.f, 40.f);
backBtn.init(app.font, "Back", (float)Theme::PANEL_X, 596.f, 340.f, 40.f);
}
~BenchScreen() { delete ring; }
void onEnter() override { state = BS_PENDING; showTime = false; } // measure on the frame after this one
void handle(const sf::Event& e) override {
if (backBtn.clicked(e)) { app.back(); return; }
if (state == BS_DONE && againBtn.clicked(e)) { state = BS_PENDING; return; }
if (state == BS_DONE) {
if (chartBtn[0].clicked(e)) { showTime = false; return; }
if (chartBtn[1].clicked(e)) { showTime = true; return; }
} else { chartBtn[0].clicked(e); chartBtn[1].clicked(e); againBtn.clicked(e); } // keep hover state current while waiting
}
void update(float) override {
if (state == BS_PENDING) { state = BS_ARMED; return; } // let one frame with the wait text reach the screen
if (state == BS_ARMED) { measure(); state = BS_DONE; }
}
void draw(sf::RenderWindow& w) override {
drawTopBar(w, app, "Benchmark", "");
if (state != BS_DONE) {
drawText(w, app.font, "Measuring...", BN_TX, 80.f, Theme::SIZE_BODY, Theme::TextDim);
drawText(w, app.font, "This takes a few seconds.", BN_TX, 108.f, Theme::SIZE_SMALL, Theme::TextDim);
} else { drawTable(w); drawChart(w); drawPlanner(w); }
drawButton(w, backBtn, false);
if (state == BS_DONE) drawButton(w, againBtn, false);
}
private:
App& app; Level* ring; BenchState state = BS_PENDING; bool showTime = false;
SortStat res[BN_SIZES][BN_ALGOS]; int nAlgos = 0; // results per size
double planMs[BN_RINGS]; // ms per planner call
Button chartBtn[2], againBtn, backBtn;
void measure() {
nAlgos = 0;
for (int i = 0; i < BN_SIZES; i++) { int got = runSortBench(BN_SIZE[i], res[i]); if (i == 0) nAlgos = got; }
if (nAlgos > BN_ALGOS) nAlgos = BN_ALGOS;
for (int i = 0; i < BN_RINGS; i++) { makeRingLevel(*ring, BN_ROOMS[i]); planMs[i] = timePlanner(*ring, BN_REPS); } // same Level object each time
}
void drawButton(sf::RenderWindow& w, Button& b, bool selected) { bool h = b.hot; if (selected) b.hot = true; b.draw(w); b.hot = h; } // selected = drawn in the hover colour
const sf::Font& pick(bool useBold) const { if (useBold) return app.bold; else return app.font; } // regular or semibold
void drawRight(sf::RenderWindow& w, const std::string& s, float rightX, float y, unsigned size, sf::Color c, bool useBold) { // text whose right edge sits at rightX
sf::Text t = mk(pick(useBold), s, size, c);
sf::FloatRect b = t.getLocalBounds(); t.setPosition(rightX - (b.left + b.width), y); w.draw(t);
}
void drawLeft(sf::RenderWindow& w, const std::string& s, float x, float y, unsigned size, sf::Color c, bool useBold) { // UTF-8 text at x
sf::Text t = mk(pick(useBold), s, size, c); t.setPosition(x, y); w.draw(t);
}
static std::string commas(long long v) { // 12497500 -> 12,497,500
std::string s = std::to_string(v), out;
for (size_t i = 0; i < s.size(); i++) { if (i > 0 && (s.size() - i) % 3 == 0) out += ','; out += s[i]; }
return out;
}
static std::string msText(double ms) { // 3 significant-looking decimals that never print as a bare 0
char buf[32];
if (ms < 10.0) std::snprintf(buf, sizeof buf, "%.3f", ms);
else if (ms < 100.0) std::snprintf(buf, sizeof buf, "%.2f", ms);
else std::snprintf(buf, sizeof buf, "%.1f", ms);
return std::string(buf);
}
static std::string classOf(const std::string& name) { // growth of the average case
if (name == "Merge") return "O(n log n)";
if (name == "Quick") return "O(n log n) avg";
return "O(n\xC2\xB2)"; // bubble, insertion, selection
}
void drawTable(sf::RenderWindow& w) {
drawLeft(w, "Algorithm", BN_TX, 104.f, Theme::SIZE_SMALL, Theme::TextDim, false);
drawLeft(w, "Growth", BN_CLASS_X, 104.f, Theme::SIZE_SMALL, Theme::TextDim, false);
for (int g = 0; g < BN_SIZES; g++) {
float gx = BN_GROUP_X + (float)g * BN_GROUP_W;
drawLeft(w, "n = " + std::to_string(BN_SIZE[g]), gx + 12.f, 76.f, Theme::SIZE_BODY, Theme::Text, true);
drawRight(w, "Comparisons", gx + 98.f, 104.f, Theme::SIZE_SMALL, Theme::TextDim, false);
drawRight(w, "ms", gx + 154.f, 104.f, Theme::SIZE_SMALL, Theme::TextDim, false);
}
sf::RectangleShape rule(sf::Vector2f(860.f, 1.f)); rule.setPosition(BN_TX, BN_ROWS_Y - 6.f); rule.setFillColor(Theme::BoxOutline); w.draw(rule); // header rule
for (int a = 0; a < nAlgos; a++) {
float y = BN_ROWS_Y + (float)a * BN_ROW_H; std::string nm = res[0][a].name;
drawLeft(w, nm, BN_TX, y + 4.f, Theme::SIZE_BODY, Theme::Text, false);
drawLeft(w, classOf(nm), BN_CLASS_X, y + 6.f, Theme::SIZE_SMALL, Theme::TextDim, false);
for (int g = 0; g < BN_SIZES; g++) {
float gx = BN_GROUP_X + (float)g * BN_GROUP_W;
drawRight(w, commas(res[g][a].comparisons), gx + 98.f, y + 5.f, 16, Theme::Text, false);
drawRight(w, msText(res[g][a].ms), gx + 154.f, y + 5.f, 16, Theme::Text, false);
}
}
drawLeft(w, "Every size sorts the same pseudo-random numbers; quick sort is O(n\xC2\xB2) only in its worst case.", BN_TX, BN_ROWS_Y + (float)nAlgos * BN_ROW_H + 6.f, Theme::SIZE_SMALL, Theme::TextDim, false);
}
void drawChart(sf::RenderWindow& w) {
std::string head = "Comparisons at n = 5000"; if (showTime) head = "Time at n = 5000";
drawLeft(w, head, BN_TX, 346.f, Theme::SIZE_TITLE - 2, Theme::Text, true);
drawButton(w, chartBtn[0], !showTime); drawButton(w, chartBtn[1], showTime);
int g = BN_SIZES - 1; double top = 0.0; // g = the n = 5000 results
for (int a = 0; a < nAlgos; a++) { double v = res[g][a].ms; if (!showTime) v = (double)res[g][a].comparisons; if (v > top) top = v; }
for (int a = 0; a < nAlgos; a++) {
double v = res[g][a].ms; std::string label;
if (showTime) label = msText(v) + " ms";
else { v = (double)res[g][a].comparisons; label = commas(res[g][a].comparisons); }
float len = 0.f; if (top > 0.0) len = (float)(v / top) * BN_BAR_MAX;
if (len < 2.f) len = 2.f; // a bar that rounds to nothing still shows
float y = BN_BAR_Y + (float)a * BN_BAR_ROW;
drawLeft(w, res[g][a].name, BN_TX, y + 2.f, Theme::SIZE_BODY, Theme::Text, false);
sf::RectangleShape bar(sf::Vector2f(len, 24.f)); bar.setPosition(BN_BAR_X, y); bar.setFillColor(Theme::Door); w.draw(bar);
drawLeft(w, label, BN_BAR_X + len + 10.f, y + 2.f, Theme::SIZE_BODY, Theme::Text, false);
}
}
void drawPlanner(sf::RenderWindow& w) {
float x = (float)Theme::PANEL_X, r = x + (float)Theme::PANEL_W;
drawLeft(w, "Planner timings", x, 70.f, Theme::SIZE_TITLE - 2, Theme::Text, true);
drawLeft(w, "Average of " + std::to_string(BN_REPS) + " plans per ring.", x, 104.f, Theme::SIZE_SMALL, Theme::TextDim, false);
for (int i = 0; i < BN_RINGS; i++) {
float y = 142.f + (float)i * 36.f;
drawLeft(w, std::to_string(BN_ROOMS[i]) + " rooms", x, y, Theme::SIZE_BODY, Theme::Text, false);
drawRight(w, msText(planMs[i]) + " ms per call", r, y, Theme::SIZE_BODY, Theme::Text, false);
}
sf::RectangleShape rule(sf::Vector2f((float)Theme::PANEL_W, 1.f)); rule.setPosition(x, 262.f); rule.setFillColor(Theme::BoxOutline); w.draw(rule);
drawLeft(w, "Growth", x, 276.f, Theme::SIZE_SMALL, Theme::TextDim, false);
drawLeft(w, "O(R\xC2\xB7T\xC2\xB7log(R\xC2\xB7T))", x, 298.f, Theme::SIZE_BODY, Theme::Text, true);
drawLeft(w, "for R rooms over T ticks", x, 326.f, Theme::SIZE_BODY, Theme::Text, false);
drawLeft(w, "Each room and tick is a state, and every state costs", x, 362.f, Theme::SIZE_SMALL, Theme::TextDim, false);
drawLeft(w, "one heap operation of O(log) time. Keys and door", x, 382.f, Theme::SIZE_SMALL, Theme::TextDim, false);
drawLeft(w, "counts only add constant factors.", x, 402.f, Theme::SIZE_SMALL, Theme::TextDim, false);
}
};

Screen* makeBenchScreen(App& app) { return new BenchScreen(app); }
