// Screen_Board.cpp: the Leaderboard screen; level tabs, a top 10 table with the player's row highlighted, and merge sort buttons for score, time and alerts
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/Theme.h"
#include "ds/Sorting.h"
#include "core/Level.h"
#include <ctime>
#include <string>

const int BOARD_TOP = 10;             // rows in the table
const int BOARD_LEVELS = 12;          // most level tabs read from the index
const float TABLE_X = 60.f;           // table left edge
const float TABLE_R = 860.f;          // table right edge
const float ROW_H = 34.f;             // row height
const float HEAD_Y = 132.f;           // header row text
const float ROWS_Y = 162.f;           // first data row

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
float x = (float)Theme::PANEL_X;
const char* sn[3] = { "By score", "By time", "By alerts" };
for (int i = 0; i < 3; i++) sortBtn[i].init(app.font, sn[i], x, 76.f + (float)i * 48.f, 340.f, 40.f);
backBtn.init(app.font, "Back", x, 596.f, 340.f, 40.f);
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
drawTopBar(w, app, "Leaderboard", "");
for (int i = 0; i < nLevels; i++) drawButton(w, tabBtn[i], i == sel);
drawTable(w);
drawPanel(w);
drawButton(w, backBtn, false);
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
for (int i = 0; i < nLevels; i++) tabBtn[i].init(app.font, displayName(entries[i].title), TABLE_X + (float)i * (wdt + gap), 76.f, wdt, 36.f);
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
void drawButton(sf::RenderWindow& w, Button& b, bool selected) { bool h = b.hot; if (selected) b.hot = true; b.draw(w); b.hot = h; } // selected = drawn in the hover colour
void drawRight(sf::RenderWindow& w, const std::string& s, float rightX, float y, unsigned size, sf::Color c) { // text whose right edge sits at rightX
sf::Text t(s, app.font, size); t.setFillColor(c);
sf::FloatRect b = t.getLocalBounds(); t.setPosition(rightX - (b.left + b.width), y); w.draw(t);
}
void drawTable(sf::RenderWindow& w) {
// column layout: Rank and the numbers right-aligned, Player and Date left-aligned
drawRight(w, "Rank", 120.f, HEAD_Y, Theme::SIZE_SMALL, Theme::TextDim);
drawText(w, app.font, "Player", 150.f, HEAD_Y, Theme::SIZE_SMALL, Theme::TextDim);
drawRight(w, "Score", 500.f, HEAD_Y, Theme::SIZE_SMALL, Theme::TextDim);
drawRight(w, "Ticks", 600.f, HEAD_Y, Theme::SIZE_SMALL, Theme::TextDim);
drawRight(w, "Alerts", 700.f, HEAD_Y, Theme::SIZE_SMALL, Theme::TextDim);
drawText(w, app.font, "Date", 740.f, HEAD_Y, Theme::SIZE_SMALL, Theme::TextDim);
sf::RectangleShape rule(sf::Vector2f(TABLE_R - TABLE_X, 1.f)); rule.setPosition(TABLE_X, ROWS_Y - 6.f); rule.setFillColor(Theme::BoxOutline); w.draw(rule); // header rule
if (nRows == 0) { drawText(w, app.font, "No runs yet on this level.", TABLE_X, ROWS_Y + 8.f, Theme::SIZE_BODY, Theme::TextDim); return; }
for (int i = 0; i < nRows; i++) {
float y = ROWS_Y + (float)i * ROW_H; const ScoreRec& r = shown[i].rec;
if (r.player == app.user.name) { // the player's own row
sf::RectangleShape bg(sf::Vector2f(TABLE_R - TABLE_X, ROW_H)); bg.setPosition(TABLE_X, y); bg.setFillColor(Theme::Panel); w.draw(bg);
sf::RectangleShape bar(sf::Vector2f(3.f, ROW_H)); bar.setPosition(TABLE_X, y); bar.setFillColor(Theme::StartOutline); w.draw(bar); // 3px marker at the left edge
}
float ty = y + 8.f; // text baseline inside the row
drawRight(w, std::to_string(shown[i].rank), 120.f, ty, Theme::SIZE_BODY, Theme::Text);
drawText(w, app.font, r.player, 150.f, ty, Theme::SIZE_BODY, Theme::Text);
drawRight(w, std::to_string(r.score), 500.f, ty, Theme::SIZE_BODY, Theme::Text);
drawRight(w, std::to_string(r.ticks), 600.f, ty, Theme::SIZE_BODY, Theme::Text);
drawRight(w, std::to_string(r.alerts), 700.f, ty, Theme::SIZE_BODY, Theme::Text);
drawText(w, app.font, dateOf(r.stamp), 740.f, ty, Theme::SIZE_BODY, Theme::Text);
}
}
void drawPanel(sf::RenderWindow& w) {
float x = (float)Theme::PANEL_X;
for (int i = 0; i < 3; i++) { bool on = (i == 0 && mode == SORT_SCORE) || (i == 1 && mode == SORT_TIME) || (i == 2 && mode == SORT_ALERTS); drawButton(w, sortBtn[i], on); }
if (cmpCount < 0) drawText(w, app.font, "Leaderboard order, by score.", x, 228.f, Theme::SIZE_BODY, Theme::TextDim);
else {
std::string word = "comparisons"; if (cmpCount == 1) word = "comparison"; // singular for one
drawText(w, app.font, "Merge sort: " + std::to_string(cmpCount) + " " + word, x, 228.f, Theme::SIZE_BODY, Theme::TextDim);
}
drawText(w, app.font, "Rank is the place by score.", x, 256.f, Theme::SIZE_SMALL, Theme::TextDim);
}
};

Screen* makeBoardScreen(App& app) { return new BoardScreen(app); }
