// Screen_Result.cpp: the Result screen (win or failure reason, score breakdown, rank, Replay / Retry / Main menu); submits the score once per run
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/ScreenKit.h"
#include "systems/Replay.h"
#include <ctime>
#include <string>
const float RS_X = 920.f, RS_Y = 76.f, RS_W = 340.f, RS_H = 624.f; // report panel
const float RS_IN = 16.f; // inner margin of the panel
class ResultScreen : public Screen {
public:
ResultScreen(App& a) : app(a) {
float x = RS_X + RS_IN, bw = RS_W - 2.f * RS_IN;
Kit::style(replayBtn, app.displaySemi, "Replay", x, 548.f, bw, 40.f, BS_SECONDARY, 22);
Kit::style(retryBtn, app.displaySemi, "Retry", x, 596.f, bw, 40.f, BS_SECONDARY, 22);
Kit::style(menuBtn, app.displaySemi, "Main menu", x, 644.f, bw, 40.f, BS_SECONDARY, 22);
}
void onEnter() override {
const GameState& s = app.sim.st; won = s.status == S_WON; rank = 0; saved = false;
if (won) { title = "Escaped"; ghost = 0; if (s.alertsRaised == 0) ghost = 200; score = app.lootValue + ghost - 5 * s.tick - 100 * s.alertsRaised; } // same formula as the simulation
else {
score = 0; ghost = 0;
if (s.status == S_CAUGHT) title = "Caught by a guard";
else if (s.status == S_LOCKDOWN) title = "Lockdown: three camera alerts";
else title = "Out of time";
}
replayBtn.style = BS_SECONDARY; retryBtn.style = BS_SECONDARY; // the main next step is pink: Replay after a win, Retry after a loss
if (won) replayBtn.style = BS_PRIMARY; else retryBtn.style = BS_PRIMARY;
if (won && !submitted) { // submit once per run; leaving through Retry or Menu clears the flag, coming back from Replay keeps it
ScoreRec r; r.player = app.user.name; r.level = app.level.title; r.score = score; r.ticks = s.tick; r.alerts = s.alertsRaised; r.stamp = (long long)time(NULL);
app.board.submit(r);
}
if (won) { submitted = true; rank = app.board.rankOf(app.level.title, app.user.name); }
saved = saveReplay(("data/replays/" + app.user.name + "_" + app.level.title + ".txt").c_str(), app.level.title, app.lootValue, app.acts, app.nActs); // every run, win or loss
}
void handle(const sf::Event& e) override {
if (replayBtn.clicked(e)) { app.go(SC_REPLAY); return; } // flag stays: it is the same run
if (retryBtn.clicked(e)) { submitted = false; app.jump(SC_LEVELS); app.go(SC_PLAN); return; } // Back from Plan lands on Level select
if (menuBtn.clicked(e)) { submitted = false; app.jump(SC_MENU); return; }
}
void update(float) override {}
void draw(sf::RenderWindow& w) override {
const GameState& s = app.sim.st;
drawBackdrop(w, app, BD_GRID);
drawMap(w, app.font, app.level, s, s, 1.f, &app.mono); // final state, no gliding
drawTopBar(w, app, displayName(app.level.title), "Tick " + std::to_string(s.tick) + " / " + std::to_string(app.level.maxTicks));
Kit::panel(w, RS_X, RS_Y, RS_W, RS_H);
float x = RS_X + RS_IN, r = RS_X + RS_W - RS_IN, iw = RS_W - 2.f * RS_IN, y = RS_Y + 14.f;
Kit::heading(w, app, x, y, iw, "Mission report");
sf::Color tc = Theme::Guard; if (won) tc = Theme::Cyan; // cyan for an escape, pink-red for a failure
y = drawTitle(w, x, y + 40.f, iw, tc) + 24.f; // rows start under the title, whatever its height
if (won) {
std::string alertText = "0"; if (s.alertsRaised > 0) alertText = "-" + std::to_string(100 * s.alertsRaised); // no minus sign on zero
std::string timeText = "-" + std::to_string(5 * s.tick);
sf::Color alertCol = Theme::TextDim; if (s.alertsRaised > 0) alertCol = Theme::Guard; // a penalty reads pink-red
sf::Color ghostCol = Theme::TextDim; if (ghost > 0) ghostCol = Theme::Cyan;
row(w, "Loot", "+" + std::to_string(app.lootValue), Theme::Cyan, x, r, y); y += 36.f;
row(w, "Ghost bonus", "+" + std::to_string(ghost), ghostCol, x, r, y); y += 36.f;
row(w, "Time (" + std::to_string(s.tick) + " ticks x 5)", timeText, Theme::Guard, x, r, y); y += 36.f;
row(w, "Alerts (" + std::to_string(s.alertsRaised) + " x 100)", alertText, alertCol, x, r, y); y += 36.f;
} else {
Kit::put(w, app.font, "The heist failed, so nothing is scored.", x, y + 12.f, Theme::SIZE_BODY, Theme::TextDim); y += 36.f;
}
Kit::rule(w, x, y + 4.f, iw, Theme::PanelBorder); y += 34.f;
Kit::put(w, app.displaySemi, "SCORE", x, y, 28, Theme::Text);
sf::Color sc = Theme::Cyan; if (!won) sc = Theme::TextDim;
Kit::put(w, app.monoMed, std::to_string(score), r, y, 34, sc, Kit::A_RIGHT); y += 48.f;
if (won) { Kit::put(w, app.mono, "RANK " + std::to_string(rank) + " ON THIS LEVEL", x, y, Theme::SIZE_SMALL, Theme::Text); y += 24.f; }
if (saved) Kit::put(w, app.mono, "REPLAY SAVED.", x, y, Theme::SIZE_SMALL - 1, Theme::Label);
replayBtn.draw(w); retryBtn.draw(w); menuBtn.draw(w);
}
private:
App& app; Button replayBtn, retryBtn, menuBtn;
std::string title; bool won = false, saved = false; int score = 0, ghost = 0, rank = 0;
bool submitted = false; // true while the current run's score is already on the leaderboard
float drawTitle(sf::RenderWindow& w, float x, float y, float iw, sf::Color c) { // big upper case title, split over two lines when it is too wide
std::string t = upperCase(title); unsigned size = 52; std::string l1 = t, l2;
while (size > 30 && Kit::width(app.display, t, size) > iw) size -= 2; // one line if it fits at a decent size
if (Kit::width(app.display, t, size) > iw) { // otherwise break at the last space that makes the first line fit
size = 44; size_t cut = t.rfind(' ');
while (cut != std::string::npos && Kit::width(app.display, t.substr(0, cut), size) > iw) cut = t.rfind(' ', cut - 1);
if (cut != std::string::npos) { l1 = t.substr(0, cut); l2 = t.substr(cut + 1); }
while (size > 20 && (Kit::width(app.display, l1, size) > iw || Kit::width(app.display, l2, size) > iw)) size--;
}
Kit::put(w, app.display, l1, x, y + 24.f, size, c); float bottom = y + 24.f + (float)size / 2.f + 8.f; // y below the last line
if (l2.size() > 0) { Kit::put(w, app.display, l2, x, y + 24.f + (float)size + 4.f, size, c); bottom += (float)size + 4.f; }
return bottom;
}
void row(sf::RenderWindow& w, const std::string& label, const std::string& val, sf::Color vc, float x, float r, float y) { // label left, number right-aligned in mono, thin divider under
Kit::put(w, app.mono, upperCase(label), x, y + 12.f, Theme::SIZE_SMALL - 1, Theme::Label);
Kit::put(w, app.monoMed, val, r, y + 12.f, 17, vc, Kit::A_RIGHT);
Kit::rule(w, x, y + 30.f, r - x, Kit::Divider);
}
};
Screen* makeResultScreen(App& app) { return new ResultScreen(app); }
