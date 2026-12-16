// Effects.h: short-lived Run screen effects (alert flash, noise ripples, guard question marks) driven by snapshot changes
#pragma once
#include <SFML/Graphics.hpp>
#include "ui/App.h"
#include <string>
const int MAX_RIPPLES = 16;     // active ripples at once
const float FLASH_LEN = 0.3f;   // seconds the red map border stays
const float RIPPLE_LEN = 0.6f;  // seconds a noise ripple lives
struct Ripple { float x, y, age; };
struct Effects {
Ripple rip[MAX_RIPPLES]; int nRip = 0; float flash = 0.f; // flash = seconds left of the border
void reset();
void onStep(const Level& L, const GameState& prev, const GameState& cur); // call right after a tick is stepped
void update(float dt); // advance the timers in real seconds
void draw(sf::RenderWindow& w, const sf::Font& bold, const Level& L, const GameState& prev, const GameState& cur, float alpha) const; // over the map
};
const int MAX_EVENTS = 4; // events one tick can produce
int stepEvents(const Level& L, const GameState& prev, const GameState& cur, std::string* out); // plain words for what changed between two snapshots (at most MAX_EVENTS); returns the count
