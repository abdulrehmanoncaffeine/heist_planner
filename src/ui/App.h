// App.h: the Screen interface, screen ids and the App object that owns the engine objects shared by every screen
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <cstddef>
#include "core/Types.h"
#include "core/Level.h"
#include "core/DangerMap.h"
#include "core/Planner.h"
#include "sim/Simulation.h"
#include "systems/Auth.h"
#include "systems/Scores.h"
#include "ds/LinkedStack.h"
#include "ds/DoublyList.h"
class Screen { public: virtual ~Screen() {} virtual void onEnter() {} virtual void handle(const sf::Event& e) = 0; virtual void update(float dt) = 0; virtual void draw(sf::RenderWindow& w) = 0; };
enum ScreenId { SC_LOGIN, SC_MENU, SC_LEVELS, SC_PLAN, SC_RUN, SC_RESULT, SC_REPLAY, SC_BOARD, SC_BENCH, SC_CHIEF, SC_ADMIN, SC_COUNT };
class App {
public:
sf::Font font, bold; // regular and semibold Barlow
sf::Font display, displaySemi, mono, monoMed; // Barlow Condensed Bold and SemiBold (headings, buttons), IBM Plex Mono and Medium (labels)
bool loadFonts() { // loads all six fonts; false when any file is missing
return font.loadFromFile("assets/font.ttf") && bold.loadFromFile("assets/font_bold.ttf") && display.loadFromFile("assets/display.ttf") &&
displaySemi.loadFromFile("assets/display_semi.ttf") && mono.loadFromFile("assets/mono.ttf") && monoMed.loadFromFile("assets/mono_medium.ttf");
}
Level level; Simulation sim; DangerMap dm; AuthService auth; Leaderboard board; User user; // shared engine objects
Screen* screens[SC_COUNT]; int current = 0; LinkedStack<int> history; // history = where Back returns to
std::string levelFile, levelTitle; // the level chosen on Level select
bool levelLoaded = false;
Plan plan; bool havePlan = false; // route chosen on the Plan screen
int lootValue = 0; // bag value chosen on the Plan screen
DoublyList<GameState> frames; // snapshots of the last run, frames.head() = tick 0 state
PlayerAction acts[TICK_CAP]; int nActs = 0; // one action per tick of the last run, for saveReplay
App() { for (int i = 0; i < SC_COUNT; i++) screens[i] = NULL; }
void init(); // loads the user file and the leaderboard, current = SC_LOGIN
void go(int id); // push the current screen and show id (ignored while id has no screen)
void back(); // return to the previous screen
void jump(int id); // forget the history and show id (Menu, Logout)
void screenshot(sf::RenderWindow& w); // F12 saves docs/screenshots/shot_N.png
bool loadLevelFile(const std::string& file, std::string& err); // loads data/levels/<file> into level
};
