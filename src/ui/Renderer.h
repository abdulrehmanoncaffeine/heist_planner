// Renderer.h: drawing helpers shared by the screens (top bar, text, the building map)
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "ui/App.h"
#include "ui/Theme.h"
sf::Vector2f roomPos(const Level& L, int room); // centre of a room on the map
std::string displayName(const std::string& s); // level and room names with underscores shown as spaces
void drawText(sf::RenderWindow& w, const sf::Font& f, const std::string& s, float x, float y, unsigned size, sf::Color c);
void drawTopBar(sf::RenderWindow& w, const App& app, const std::string& title, const std::string& right);
void drawMap(sf::RenderWindow& w, const sf::Font& f, const Level& L, const GameState& prev, const GameState& cur, float alpha);
void drawAlertBar(sf::RenderWindow& w, const App& app, const std::string& right, int alert); // 3-segment alert bar left of the top bar's status text
enum BackdropKind { BD_GRID, BD_RADAR, BD_VAULT }; // grid only; grid + radar (menu); grid + radar + vault door (login)
void drawBackdrop(sf::RenderWindow& w, const App& app, int kind); // the window background drawn behind every screen
void drawPanelFrame(sf::RenderWindow& w, sf::FloatRect r, sf::Color bracketColour, bool ticks = false); // panel fill, 1px border and corner brackets
