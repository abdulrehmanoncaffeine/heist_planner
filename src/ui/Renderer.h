// Renderer.h: drawing helpers shared by the screens (top bar, text, the building map)
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "ui/App.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"
sf::Vector2f roomPos(const Level& L, int room); // centre of a room on the map
std::string displayName(const std::string& s); // level and room names with underscores shown as spaces
void drawText(sf::RenderWindow& w, const sf::Font& f, const std::string& s, float x, float y, unsigned size, sf::Color c);
void drawTopBar(sf::RenderWindow& w, const App& app, const std::string& title, const std::string& right);
sf::Vector2f roomHalf(const Level& L); // half width and height of every room box, as big as the layout allows
void drawMap(sf::RenderWindow& w, const sf::Font& f, const Level& L, const GameState& prev, const GameState& cur, float alpha, const sf::Font* mono = NULL); // blueprint map; mono = font for the room tags (falls back to f)
void drawAlertBar(sf::RenderWindow& w, const App& app, const std::string& right, int alert); // 3-segment alert bar left of the top bar's status text
enum BackdropKind { BD_GRID, BD_RADAR, BD_VAULT }; // grid only; grid + radar (menu); grid + radar + vault door (login)
void drawBackdrop(sf::RenderWindow& w, const App& app, int kind); // the window background drawn behind every screen
void drawPanelFrame(sf::RenderWindow& w, sf::FloatRect r, sf::Color bracketColour, bool ticks = false); // panel fill, 1px border and corner brackets
// ---- game screen furniture shared by Plan, Run and Replay ----
namespace MapTheme {
inline const sf::Color InfoFill(20, 12, 31);        // fill of info boxes and the timeline
inline const sf::Color TagFill(24, 14, 36);         // fill of room tags
inline const sf::Color Pink(255, 45, 120);          // alert and result accent
inline const sf::Color Danger(235, 70, 90);         // guards, flash, unsafe ticks
inline const sf::Color Gold(240, 190, 60);          // loot and vault glyphs
}
sf::FloatRect backButtonRect(); // BACK button in the top bar's right corner
void drawGameBar(sf::RenderWindow& w, const App& app, const std::string& title, const std::string& word, const std::string& right, int alert); // top bar: "<TITLE> - <WORD>" left; right text and alert segments (alert < 0 = none) left of BACK
void drawBox(sf::RenderWindow& w, sf::FloatRect r, sf::Color fill, sf::Color border); // 1px bordered box
float drawMono(sf::RenderWindow& w, const sf::Font& f, const std::string& s, float x, float y, unsigned size, sf::Color c); // text at the top-left (x, y); returns its width
float monoWidth(const sf::Font& f, const std::string& s, unsigned size); // width of a text without drawing it
void drawControlPanel(sf::RenderWindow& w, const App& app, sf::FloatRect r, const std::string& heading); // bordered right panel with a small mono heading and a rule under it
struct Timeline { // bottom bar: "TICK: t / max" and one cell per tick; cells up to the current tick are cyan, unsafe ticks red
sf::FloatRect r; int maxT = 0; bool dragging = false;
void init(float x, float y, float width, float height, int maxTick) { r = sf::FloatRect(x, y, width, height); maxT = maxTick; dragging = false; }
float cellsX() const { return r.left + 150.f; } // where the cells start
float cellW() const { return (r.left + r.width - 14.f - cellsX()) / (float)(maxT + 1); }
int tickAt(float mx) const; // cell under mouse x, clamped
bool handle(const sf::Event& e, int& value); // press or drag inside the bar sets value; true when it changed
void draw(sf::RenderWindow& w, const App& app, int value, const bool* bad) const; // bad = per-tick unsafe flags or NULL
};
inline void styleButton(Button& b, const sf::Font& f, const std::string& s, float x, float y, float w, float h, int style, unsigned size) { b.init(f, s, x, y, w, h); b.style = style; b.setFont(f, size); } // button in one call: text, box, style (BS_PRIMARY...), display-font size
