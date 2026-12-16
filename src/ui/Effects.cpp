// Effects.cpp: alert flash border, noise ripples and the guard question mark, drawn over the map viewport
#include "ui/Effects.h"
#include "ui/Renderer.h"
#include <cmath>
void Effects::reset() { nRip = 0; flash = 0.f; }
void Effects::onStep(const Level& L, const GameState& prev, const GameState& cur) {
if (cur.alert > prev.alert) flash = FLASH_LEN; // alert rose this tick
for (int i = 0; i < L.nGuards; i++) {
if (prev.g[i].mode != GM_PATROL || cur.g[i].mode != GM_INVESTIGATE) continue; // heard a noise this tick
if (cur.g[i].pathLen <= 0) continue;
int room = cur.g[i].path[cur.g[i].pathLen - 1]; if (room < 0 || room >= L.nRooms) continue; // the noise source
if (nRip >= MAX_RIPPLES) { for (int k = 1; k < nRip; k++) rip[k - 1] = rip[k]; nRip--; } // full: drop the oldest
sf::Vector2f p = roomPos(L, room); rip[nRip].x = p.x; rip[nRip].y = p.y; rip[nRip].age = 0.f; nRip++;
}
}
void Effects::update(float dt) {
if (flash > 0.f) { flash -= dt; if (flash < 0.f) flash = 0.f; }
int keep = 0;
for (int i = 0; i < nRip; i++) { rip[i].age += dt; if (rip[i].age < RIPPLE_LEN) rip[keep++] = rip[i]; } // drop finished ripples
nRip = keep;
}
void Effects::draw(sf::RenderWindow& w, const sf::Font& bold, const Level& L, const GameState& prev, const GameState& cur, float alpha) const {
sf::View old = w.getView(); sf::View clip(sf::FloatRect(0.f, (float)Theme::TOP_H, (float)Theme::MAP_W, (float)(Theme::MAP_BOTTOM - Theme::TOP_H)));
clip.setViewport(sf::FloatRect(0.f, (float)Theme::TOP_H / (float)Theme::WIN_H, (float)Theme::MAP_W / (float)Theme::WIN_W, (float)(Theme::MAP_BOTTOM - Theme::TOP_H) / (float)Theme::WIN_H));
w.setView(clip); // keep ripples inside the map viewport
for (int i = 0; i < nRip; i++) { // expanding outline circles, radius 10 to 60
float t = rip[i].age / RIPPLE_LEN; float r = 10.f + 50.f * t;
sf::CircleShape c(r); c.setOrigin(r, r); c.setPosition(rip[i].x, rip[i].y); c.setFillColor(sf::Color::Transparent);
sf::Color oc = Theme::Text; oc.a = (sf::Uint8)(220.f * (1.f - t)); c.setOutlineColor(oc); c.setOutlineThickness(2.f); w.draw(c);
}
for (int i = 0; i < L.nGuards; i++) { // question mark above a guard that is investigating
if (cur.g[i].mode != GM_INVESTIGATE) continue;
sf::Vector2f a = roomPos(L, prev.g[i].room), b = roomPos(L, cur.g[i].room); sf::Vector2f p = a + (b - a) * alpha;
sf::Text q("?", bold, 18); q.setFillColor(Theme::Camera); sf::FloatRect bb = q.getLocalBounds();
q.setPosition(std::floor(p.x - bb.width / 2.f - bb.left), std::floor(p.y - 46.f)); w.draw(q);
}
if (flash > 0.f) { // red border round the map, fading out
sf::Color c = Theme::Guard; c.a = (sf::Uint8)(255.f * flash / FLASH_LEN); const float T = 6.f;
float x0 = 0.f, y0 = (float)Theme::TOP_H, x1 = (float)Theme::MAP_W, y1 = (float)Theme::MAP_BOTTOM;
sf::RectangleShape s; s.setFillColor(c);
s.setPosition(x0, y0); s.setSize(sf::Vector2f(x1 - x0, T)); w.draw(s);
s.setPosition(x0, y1 - T); w.draw(s);
s.setPosition(x0, y0); s.setSize(sf::Vector2f(T, y1 - y0)); w.draw(s);
s.setPosition(x1 - T, y0); w.draw(s);
}
w.setView(old);
}
