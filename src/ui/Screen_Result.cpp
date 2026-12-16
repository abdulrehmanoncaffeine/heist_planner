// Screen_Result.cpp: the Result screen (win or failure reason, score breakdown, rank, Replay / Retry / Main menu); submits the score once per run
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "systems/Replay.h"
#include <ctime>
#include <string>
class ResultScreen : public Screen {
public:
ResultScreen(App& a) : app(a) {
float x = (float)Theme::PANEL_X;
replayBtn.init(app.font, "Replay", x, 456.f, 340.f, 40.f); retryBtn.init(app.font, "Retry", x, 504.f, 340.f, 40.f); menuBtn.init(app.font, "Main menu", x, 552.f, 340.f, 40.f);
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
drawMap(w, app.font, app.level, s, s, 1.f); // final state, no gliding
drawTopBar(w, app, displayName(app.level.title), "Tick " + std::to_string(s.tick) + " / " + std::to_string(app.level.maxTicks));
float x = (float)Theme::PANEL_X, r = x + (float)Theme::PANEL_W - 20.f, y = 84.f;
sf::Color tc = Theme::Guard; if (won) tc = Theme::StartOutline;
drawText(w, app.bold, title, x, y, 32, tc); y += 64.f;
if (won) {
std::string alertText = "0"; if (s.alertsRaised > 0) alertText = "-" + std::to_string(100 * s.alertsRaised); // no minus sign on zero
std::string timeText = "-" + std::to_string(5 * s.tick);
row(w, "Loot", "+" + std::to_string(app.lootValue), x, r, y); y += 30.f;
row(w, "Ghost bonus", "+" + std::to_string(ghost), x, r, y); y += 30.f;
row(w, "Time (" + std::to_string(s.tick) + " ticks x 5)", "-" + std::to_string(5 * s.tick), x, r, y); y += 30.f;
row(w, "Alerts (" + std::to_string(s.alertsRaised) + " x 100)", alertText, x, r, y); y += 34.f;
} else {
drawText(w, app.font, "The heist failed, so nothing is scored.", x, y, Theme::SIZE_BODY, Theme::TextDim); y += 34.f;
}
sf::RectangleShape line(sf::Vector2f(r - x, 1.f)); line.setPosition(x, y); line.setFillColor(Theme::BoxOutline); w.draw(line); y += 10.f;
drawText(w, app.bold, "Score", x, y, 22, Theme::Text);
sf::Text t("", app.bold, 22); t.setString(std::to_string(score)); t.setFillColor(Theme::Text); t.setPosition(r - t.getLocalBounds().width, y); w.draw(t); y += 48.f;
if (won) { drawText(w, app.font, "Rank " + std::to_string(rank) + " on this level", x, y, Theme::SIZE_BODY, Theme::Text); y += 28.f; }
if (saved) drawText(w, app.font, "Replay saved.", x, y, Theme::SIZE_BODY, Theme::TextDim);
replayBtn.draw(w); retryBtn.draw(w); menuBtn.draw(w);
}
private:
App& app; Button replayBtn, retryBtn, menuBtn;
std::string title; bool won = false, saved = false; int score = 0, ghost = 0, rank = 0;
bool submitted = false; // true while the current run's score is already on the leaderboard
void row(sf::RenderWindow& w, const std::string& label, const std::string& val, float x, float r, float y) { // label left, number right-aligned
drawText(w, app.font, label, x, y, Theme::SIZE_BODY, Theme::TextDim);
sf::Text t(val, app.font, Theme::SIZE_BODY); t.setFillColor(Theme::Text); t.setPosition(r - t.getLocalBounds().width, y); w.draw(t);
}
};
Screen* makeResultScreen(App& app) { return new ResultScreen(app); }
