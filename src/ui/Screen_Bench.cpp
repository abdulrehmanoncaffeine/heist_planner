// Screen_Bench.cpp: the Benchmark screen; sorting table for four sizes, a bar chart at n = 5000 and planner timings on ring levels
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/Theme.h"
#include "ui/ScreenKit.h"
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
const float BN_TX = 56.f;             // table left edge
const float BN_CLASS_X = 142.f;       // complexity class column
const float BN_GROUP_X = 250.f;       // first size group
const float BN_GROUP_W = 154.f;       // width of one size group
const float BN_ROW_H = 28.f;          // table row height
const float BN_ROWS_Y = 134.f;        // first table row
const float BN_INNER_W = 808.f;       // width of the content inside the left panels
const float BN_BAR_X = 176.f;         // chart bars start here
const float BN_BAR_MAX = 520.f;       // longest bar
const float BN_BAR_Y = 388.f;         // first chart row
const float BN_BAR_ROW = 50.f;        // chart row height
const float BN_BAR_H = 26.f;          // bar thickness

enum BenchState { BS_PENDING, BS_ARMED, BS_DONE }; // pending = first frame shows the wait text, armed = measure on the next update

class BenchScreen : public Screen {
public:
BenchScreen(App& a) : app(a) {
ring = new Level(); // Level is big and non-copyable, so it lives on the heap and is reused
Kit::style(chartBtn[0], app.displaySemi, "Comparisons", 560.f, 338.f, 160.f, 30.f, BS_TAB, 18);
Kit::style(chartBtn[1], app.displaySemi, "Time", 724.f, 338.f, 100.f, 30.f, BS_TAB, 18);
Kit::style(againBtn, app.displaySemi, "Run again", (float)Theme::PANEL_X + 16.f, 596.f, (float)Theme::PANEL_W - 32.f, 40.f, BS_PRIMARY, 22);
Kit::initBack(app, backBtn);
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
drawBackdrop(w, app, BD_GRID);
Kit::head(w, app, "Benchmark", &backBtn);
if (state != BS_DONE) {
Kit::panel(w, 40.f, 76.f, 840.f, 120.f);
Kit::put(w, app.display, "MEASURING...", 64.f, 118.f, 32, Theme::Text);
Kit::put(w, app.mono, "THIS TAKES A FEW SECONDS.", 64.f, 158.f, Theme::SIZE_SMALL, Theme::TextDim);
} else { drawTable(w); drawChart(w); drawPlanner(w); }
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
Kit::panel(w, 40.f, 72.f, 840.f, 246.f);
const unsigned hs = Theme::SIZE_SMALL - 2;
Kit::put(w, app.mono, "ALGORITHM", BN_TX, 116.f, hs, Theme::Label);
Kit::put(w, app.mono, "GROWTH", BN_CLASS_X, 116.f, hs, Theme::Label);
for (int g = 0; g < BN_SIZES; g++) {
float gx = BN_GROUP_X + (float)g * BN_GROUP_W;
Kit::put(w, app.displaySemi, "N = " + std::to_string(BN_SIZE[g]), gx + 6.f, 92.f, 20, Theme::Text);
Kit::put(w, app.mono, "COMPARES", gx + 90.f, 116.f, hs, Theme::Label, Kit::A_RIGHT);
Kit::put(w, app.mono, "MS", gx + 150.f, 116.f, hs, Theme::Label, Kit::A_RIGHT);
}
Kit::rule(w, BN_TX, BN_ROWS_Y - 3.f, BN_INNER_W, Theme::PanelBorder); // header rule
for (int a = 0; a < nAlgos; a++) {
float y = BN_ROWS_Y + (float)a * BN_ROW_H, cy = y + BN_ROW_H / 2.f; std::string nm = res[0][a].name;
Kit::put(w, app.displaySemi, upperCase(nm), BN_TX, cy, 20, Theme::Text);
Kit::put(w, app.mono, classOf(nm), BN_CLASS_X, cy, 12, Theme::TextDim);
for (int g = 0; g < BN_SIZES; g++) {
float gx = BN_GROUP_X + (float)g * BN_GROUP_W;
Kit::put(w, app.mono, commas(res[g][a].comparisons), gx + 90.f, cy, 13, Theme::Text, Kit::A_RIGHT);
Kit::put(w, app.mono, msText(res[g][a].ms), gx + 150.f, cy, 13, Theme::Text, Kit::A_RIGHT);
}
Kit::rule(w, BN_TX, y + BN_ROW_H, BN_INNER_W, Kit::Divider); // thin purple divider under each row
}
Kit::put(w, app.font, "Every size sorts the same pseudo-random numbers; quick sort is O(n\xC2\xB2) only in its worst case.", BN_TX, BN_ROWS_Y + (float)nAlgos * BN_ROW_H + 18.f, Theme::SIZE_SMALL, Theme::TextDim);
}
void drawChart(sf::RenderWindow& w) {
Kit::panel(w, 40.f, 330.f, 840.f, 320.f);
std::string head = "Comparisons at n = 5000"; if (showTime) head = "Time at n = 5000";
Kit::put(w, app.mono, upperCase(head), BN_TX, 352.f, Theme::SIZE_SMALL - 1, Theme::Label);
Kit::rule(w, BN_TX, 368.f, BN_INNER_W, Theme::PanelBorder);
chartBtn[0].selected = !showTime; chartBtn[1].selected = showTime; chartBtn[0].draw(w); chartBtn[1].draw(w); // tabs sit on the rule
int g = BN_SIZES - 1; double top = 0.0; // g = the n = 5000 results
for (int a = 0; a < nAlgos; a++) { double v = res[g][a].ms; if (!showTime) v = (double)res[g][a].comparisons; if (v > top) top = v; }
float gridBottom = BN_BAR_Y + (float)(nAlgos - 1) * BN_BAR_ROW + BN_BAR_H + 10.f;
for (int k = 0; k <= 4; k++) { float gx = BN_BAR_X + (float)k * BN_BAR_MAX / 4.f; Kit::rect(w, gx, BN_BAR_Y - 8.f, 1.f, gridBottom - BN_BAR_Y + 8.f, Theme::Grid); } // faint quarter lines
for (int a = 0; a < nAlgos; a++) {
double v = res[g][a].ms; std::string label;
if (showTime) label = msText(v) + " ms";
else { v = (double)res[g][a].comparisons; label = commas(res[g][a].comparisons); }
float len = 0.f; if (top > 0.0) len = (float)(v / top) * BN_BAR_MAX;
if (len < 3.f) len = 3.f; // a bar that rounds to nothing still shows
float y = BN_BAR_Y + (float)a * BN_BAR_ROW;
Kit::put(w, app.displaySemi, upperCase(res[g][a].name), BN_TX, y + BN_BAR_H / 2.f, 20, Theme::Text);
Kit::rect(w, BN_BAR_X, y, len, BN_BAR_H, Kit::BarFill); // purple bar
Kit::put(w, app.monoMed, label, BN_BAR_X + len + 10.f, y + BN_BAR_H / 2.f, 15, Theme::Text);
}
}
void drawPlanner(sf::RenderWindow& w) {
float x = (float)Theme::PANEL_X + 16.f, iw = (float)Theme::PANEL_W - 32.f, r = x + iw;
Kit::panel(w, (float)Theme::PANEL_X, 72.f, (float)Theme::PANEL_W, 578.f);
Kit::heading(w, app, x, 86.f, iw, "Planner timings");
Kit::put(w, app.font, "Average of " + std::to_string(BN_REPS) + " plans per ring.", x, 132.f, Theme::SIZE_SMALL, Theme::TextDim);
for (int i = 0; i < BN_RINGS; i++) {
float cy = 168.f + (float)i * 38.f;
Kit::put(w, app.mono, std::to_string(BN_ROOMS[i]) + " ROOMS", x, cy, 14, Theme::Text);
Kit::put(w, app.monoMed, msText(planMs[i]) + " MS", r, cy, 15, Theme::Cyan, Kit::A_RIGHT);
Kit::rule(w, x, cy + 19.f, iw, Kit::Divider);
}
Kit::heading(w, app, x, 296.f, iw, "Growth");
Kit::put(w, app.monoMed, "O(R\xC2\xB7T\xC2\xB7log(R\xC2\xB7T))", x, 346.f, 17, Theme::Text);
Kit::put(w, app.font, "for R rooms over T ticks", x, 376.f, Theme::SIZE_BODY, Theme::Text);
Kit::put(w, app.font, "Each room and tick is a state, and every", x, 416.f, Theme::SIZE_SMALL, Theme::TextDim);
Kit::put(w, app.font, "state costs one heap operation of O(log)", x, 436.f, Theme::SIZE_SMALL, Theme::TextDim);
Kit::put(w, app.font, "time. Keys and door counts only add", x, 456.f, Theme::SIZE_SMALL, Theme::TextDim);
Kit::put(w, app.font, "constant factors.", x, 476.f, Theme::SIZE_SMALL, Theme::TextDim);
againBtn.draw(w);
}
};

Screen* makeBenchScreen(App& app) { return new BenchScreen(app); }
