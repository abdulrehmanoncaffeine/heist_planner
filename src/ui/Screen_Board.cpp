// Screen_Board.cpp: the Leaderboard screen; level tabs, a top 10 table with the player's row highlighted, and merge sort buttons for score, time and alerts
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/Theme.h"
#include "ui/ScreenKit.h"
#include "ds/Sorting.h"
#include "core/Level.h"
#include <ctime>
#include <string>

const int BOARD_TOP = 10;             // rows in the table
const int BOARD_LEVELS = 12;          // most level tabs read from the index
const float TABLE_X = 56.f;           // table left edge
const float TABLE_R = 864.f;          // table right edge
const float ROW_H = 40.f;             // row height
const float TAB_Y = 84.f;             // level tab row
const float HEAD_Y = 142.f;           // header row, vertical centre
const float ROWS_Y = 158.f;           // first data row
const float PANEL_TOP = 76.f;         // top of both panels

enum SortMode { SORT_RANK, SORT_SCORE, SORT_TIME, SORT_ALERTS }; // SORT_RANK = leaderboard order, no sort run
struct Row { ScoreRec rec; int rank; }; // rank = place on the leaderboard by score, kept when the rows are re-sorted

static std::string dateOf(long long stamp) { // YYYY-MM-DD in local time
std::time_t t = (std::time_t)stamp; std::tm* tmv = std::localtime(&t);
if (tmv == NULL) return "-"; // time could not be converted
char buf[16]; std::strftime(buf, sizeof buf, "%Y-%m-%d", tmv); // date only
return std::string(buf);
}

class BoardScreen : public Screen {
public:
BoardScreen(App& a) : app(a) {
float x = (float)Theme::PANEL_X + 16.f;
const char* sn[3] = { "By score", "By time", "By alerts" };
for (int i = 0; i < 3; i++) Kit::style(sortBtn[i], app.displaySemi, sn[i], x, PANEL_TOP + 52.f + (float)i * 48.f, (float)Theme::PANEL_W - 32.f, 40.f, BS_SECONDARY, 22);
Kit::initBack(app, backBtn);
}
void onEnter() override {
nLevels = readLevelIndex("data/levels/index.txt", entries, BOARD_LEVELS); // tab list, titles are the leaderboard keys
layoutTabs();
sel = 0; // default: first level
for (int i = 0; i < nLevels; i++) if (app.levelLoaded && entries[i].title == app.levelTitle) sel = i; // open on the level just played
mode = SORT_RANK; reload();
}
void handle(const sf::Event& e) override {
if (backBtn.clicked(e)) { app.back(); return; }
for (int i = 0; i < nLevels; i++) if (tabBtn[i].clicked(e)) { if (i != sel) { sel = i; reload(); } return; }
const SortMode modes[3] = { SORT_SCORE, SORT_TIME, SORT_ALERTS }; // same order as sortBtn
for (int i = 0; i < 3; i++) if (sortBtn[i].clicked(e)) { mode = modes[i]; applySort(); return; }
}
void update(float) override {} // nothing moves on this screen
void draw(sf::RenderWindow& w) override {
drawBackdrop(w, app, BD_GRID);
Kit::head(w, app, "Leaderboard", &backBtn);
Kit::panel(w, 40.f, PANEL_TOP, 840.f, 500.f);
for (int i = 0; i < nLevels; i++) { tabBtn[i].selected = i == sel; tabBtn[i].draw(w); } // active tab has the pink underline
Kit::rule(w, TABLE_X, TAB_Y + 38.f, TABLE_R - TABLE_X, Theme::PanelBorder); // line under the tab row
drawTable(w);
drawPanel(w);
}
private:
App& app;
LevelEntry entries[BOARD_LEVELS]; int nLevels = 0, sel = 0; // level tabs and the one shown
Button tabBtn[BOARD_LEVELS], sortBtn[3], backBtn;
Row base[BOARD_TOP], shown[BOARD_TOP]; int nRows = 0; // base = leaderboard order, shown = after the sort
SortMode mode = SORT_RANK; long long cmpCount = -1; // -1 = no sort run yet, so no count line
void layoutTabs() { // tabs share the table width, at most 180 px each
float gap = 8.f, wdt = 180.f;
if (nLevels > 0) { float fit = (TABLE_R - TABLE_X - (float)(nLevels - 1) * gap) / (float)nLevels; if (fit < wdt) wdt = fit; }
for (int i = 0; i < nLevels; i++) { Kit::style(tabBtn[i], app.displaySemi, displayName(entries[i].title), TABLE_X + (float)i * (wdt + gap), TAB_Y, wdt, 38.f, BS_TAB, 20); }
}
void reload() { // top 10 of the selected level, best first
nRows = 0;
if (nLevels > 0) {
ScoreRec recs[BOARD_TOP];
nRows = app.board.top(entries[sel].title, recs, BOARD_TOP);
for (int i = 0; i < nRows; i++) { base[i].rec = recs[i]; base[i].rank = i + 1; } // rank = position in the leaderboard
}
applySort();
}
void applySort() { // copy the leaderboard order, then merge sort it for the chosen mode
for (int i = 0; i < nRows; i++) shown[i] = base[i];
if (mode == SORT_RANK) { cmpCount = -1; return; } // leaderboard order, nothing sorted
auto byScore = [](const Row& a, const Row& b) { return a.rec.score > b.rec.score; }; // highest score first
auto byTime = [](const Row& a, const Row& b) { // fewest ticks first, ties by score
if (a.rec.ticks != b.rec.ticks) return a.rec.ticks < b.rec.ticks;
return a.rec.score > b.rec.score;
};
auto byAlerts = [](const Row& a, const Row& b) { // fewest alerts first, ties by score
if (a.rec.alerts != b.rec.alerts) return a.rec.alerts < b.rec.alerts;
return a.rec.score > b.rec.score;
};
if (mode == SORT_SCORE) cmpCount = mergeSort(shown, nRows, byScore);
else if (mode == SORT_TIME) cmpCount = mergeSort(shown, nRows, byTime);
else cmpCount = mergeSort(shown, nRows, byAlerts);
}
void drawTable(sf::RenderWindow& w) {
// column layout: Rank and the numbers right-aligned, Player and Date left-aligned
const unsigned hs = Theme::SIZE_SMALL - 1;
Kit::put(w, app.mono, "RANK", 130.f, HEAD_Y, hs, Theme::Label, Kit::A_RIGHT);
Kit::put(w, app.mono, "PLAYER", 160.f, HEAD_Y, hs, Theme::Label);
Kit::put(w, app.mono, "SCORE", 480.f, HEAD_Y, hs, Theme::Label, Kit::A_RIGHT);
Kit::put(w, app.mono, "TICKS", 590.f, HEAD_Y, hs, Theme::Label, Kit::A_RIGHT);
Kit::put(w, app.mono, "ALERTS", 700.f, HEAD_Y, hs, Theme::Label, Kit::A_RIGHT);
Kit::put(w, app.mono, "DATE", 740.f, HEAD_Y, hs, Theme::Label);
Kit::rule(w, TABLE_X, ROWS_Y - 2.f, TABLE_R - TABLE_X, Theme::PanelBorder); // header rule
if (nRows == 0) { Kit::put(w, app.mono, "NO RUNS YET ON THIS LEVEL.", TABLE_X, ROWS_Y + 24.f, Theme::SIZE_SMALL, Theme::TextDim); return; }
for (int i = 0; i < nRows; i++) {
float y = ROWS_Y + (float)i * ROW_H, cy = y + ROW_H / 2.f + 1.f; const ScoreRec& r = shown[i].rec;
bool mine = r.player == app.user.name; sf::Color col = Theme::Text; if (mine) col = Theme::Cyan; // the player's own row
if (mine) { Kit::rect(w, TABLE_X, y + 1.f, TABLE_R - TABLE_X, ROW_H - 1.f, Kit::RowTint); Kit::rect(w, TABLE_X, y + 1.f, 3.f, ROW_H - 1.f, Theme::Accent); } // pink tint with a 3px marker at the left edge
Kit::put(w, app.mono, std::to_string(shown[i].rank), 130.f, cy, 16, col, Kit::A_RIGHT);
Kit::put(w, app.font, r.player, 160.f, cy, Theme::SIZE_BODY, col);
Kit::put(w, app.mono, std::to_string(r.score), 480.f, cy, 16, col, Kit::A_RIGHT);
Kit::put(w, app.mono, std::to_string(r.ticks), 590.f, cy, 16, col, Kit::A_RIGHT);
Kit::put(w, app.mono, std::to_string(r.alerts), 700.f, cy, 16, col, Kit::A_RIGHT);
Kit::put(w, app.mono, dateOf(r.stamp), 740.f, cy, 15, col);
Kit::rule(w, TABLE_X, y + ROW_H, TABLE_R - TABLE_X, Kit::Divider); // thin purple divider under each row
}
}
void drawPanel(sf::RenderWindow& w) {
float x = (float)Theme::PANEL_X + 16.f, iw = (float)Theme::PANEL_W - 32.f;
Kit::panel(w, (float)Theme::PANEL_X, PANEL_TOP, (float)Theme::PANEL_W, 292.f);
Kit::heading(w, app, x, PANEL_TOP + 14.f, iw, "Sort the table");
for (int i = 0; i < 3; i++) { sortBtn[i].selected = (i == 0 && mode == SORT_SCORE) || (i == 1 && mode == SORT_TIME) || (i == 2 && mode == SORT_ALERTS); sortBtn[i].draw(w); } // chosen sort has the pink outline
if (cmpCount < 0) Kit::put(w, app.mono, "LEADERBOARD ORDER, BY SCORE.", x, PANEL_TOP + 220.f, Theme::SIZE_SMALL - 1, Theme::TextDim);
else {
std::string word = "COMPARISONS"; if (cmpCount == 1) word = "COMPARISON"; // singular for one
Kit::put(w, app.mono, "MERGE SORT", x, PANEL_TOP + 220.f, Theme::SIZE_SMALL - 1, Theme::Label);
Kit::put(w, app.monoMed, std::to_string(cmpCount) + " " + word, x + iw, PANEL_TOP + 220.f, Theme::SIZE_SMALL, Theme::Cyan, Kit::A_RIGHT);
}
Kit::put(w, app.mono, "RANK IS THE PLACE BY SCORE.", x, PANEL_TOP + 250.f, Theme::SIZE_SMALL - 1, Theme::TextDim);
}
};

Screen* makeBoardScreen(App& app) { return new BoardScreen(app); }
