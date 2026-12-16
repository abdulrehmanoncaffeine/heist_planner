// App.cpp: App setup, screen navigation, level loading and the F12 screenshot
#include "ui/App.h"
#include "ui/Screens.h"
#include <filesystem>
void App::init() {
auth.load("data/users.txt"); board.load("data/scores.txt"); // users and leaderboard from disk
for (int i = 0; i < SC_COUNT; i++) screens[i] = NULL; // screens are created by the screen files
screens[SC_PLAN] = makePlanScreen(*this);
screens[SC_RUN] = makeRunScreen(*this);
screens[SC_LOGIN] = makeLoginScreen(*this);
screens[SC_MENU] = makeMenuScreen(*this);
screens[SC_LEVELS] = makeLevelsScreen(*this);
screens[SC_RESULT] = makeResultScreen(*this);
screens[SC_BOARD] = makeBoardScreen(*this);
screens[SC_REPLAY] = makeReplayScreen(*this);
screens[SC_BENCH] = makeBenchScreen(*this);
screens[SC_CHIEF] = makeChiefScreen(*this);
screens[SC_ADMIN] = makeAdminScreen(*this);
current = SC_LOGIN;
}
void App::go(int id) {
if (id < 0 || id >= SC_COUNT || screens[id] == NULL) return; // nothing to show
history.push(current); current = id; screens[id]->onEnter();
}
void App::back() {
if (history.empty()) return; // nowhere to go
int prev = history.top(); // peek first so a missing screen keeps the history intact
if (screens[prev] == NULL) return;
history.pop(); current = prev; screens[current]->onEnter();
}
void App::jump(int id) {
if (id < 0 || id >= SC_COUNT || screens[id] == NULL) return; // nothing to show
history.clear(); current = id; screens[id]->onEnter(); // a fresh start, so Back never walks into an old run
}
void App::screenshot(sf::RenderWindow& w) {
static int n = 0; sf::Texture t; t.create(w.getSize().x, w.getSize().y); t.update(w);
std::filesystem::create_directories("docs/screenshots"); // glue: make sure the folder exists
t.copyToImage().saveToFile("docs/screenshots/shot_" + std::to_string(++n) + ".png");
}
bool App::loadLevelFile(const std::string& file, std::string& err) {
if (!loadLevel(("data/levels/" + file).c_str(), level, err)) { levelLoaded = false; return false; } // loadLevel already fills hop and key bits
levelFile = file; levelTitle = level.title; levelLoaded = true; havePlan = false; // a new level drops the old plan
return true;
}
