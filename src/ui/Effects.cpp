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
for (int i = 0; i < nRip; i++) { // two expanding cyan rings, radius 10 to 70
float t = rip[i].age / RIPPLE_LEN;
for (int k = 0; k < 2; k++) {
float tt = t - 0.18f * (float)k; if (tt < 0.f) continue;
float r = 10.f + 60.f * tt; sf::CircleShape c(r, 40); c.setOrigin(r, r); c.setPosition(rip[i].x, rip[i].y); c.setFillColor(sf::Color::Transparent);
sf::Color oc = Theme::Cyan; oc.a = (sf::Uint8)(230.f * (1.f - tt)); c.setOutlineColor(oc); c.setOutlineThickness(2.f); w.draw(c);
}
}
for (int i = 0; i < L.nGuards; i++) { // question mark above a guard that is investigating
if (cur.g[i].mode != GM_INVESTIGATE) continue;
sf::Vector2f a = roomPos(L, prev.g[i].room), b = roomPos(L, cur.g[i].room); sf::Vector2f p = a + (b - a) * alpha;
sf::Text q("?", bold, 20); q.setFillColor(Theme::Camera); sf::FloatRect bb = q.getLocalBounds();
q.setPosition(std::floor(p.x - bb.width / 2.f - bb.left), std::floor(p.y - 30.f)); w.draw(q);
}
if (flash > 0.f) { // pink-red border round the map, fading out
float k = flash / FLASH_LEN; sf::Color c = MapTheme::Danger; c.a = (sf::Uint8)(255.f * k); sf::Color c2 = c; c2.a = (sf::Uint8)(110.f * k); const float T = 5.f;
float x0 = 0.f, y0 = (float)Theme::TOP_H, x1 = (float)Theme::MAP_W, y1 = (float)Theme::MAP_BOTTOM;
sf::RectangleShape s; s.setFillColor(c);
s.setPosition(x0, y0); s.setSize(sf::Vector2f(x1 - x0, T)); w.draw(s);
s.setPosition(x0, y1 - T); w.draw(s);
s.setPosition(x0, y0); s.setSize(sf::Vector2f(T, y1 - y0)); w.draw(s);
s.setPosition(x1 - T, y0); w.draw(s);
sf::RectangleShape in(sf::Vector2f(x1 - x0 - 2.f * T - 8.f, y1 - y0 - 2.f * T - 8.f)); in.setPosition(x0 + T + 4.f, y0 + T + 4.f); in.setFillColor(sf::Color::Transparent); in.setOutlineThickness(1.f); in.setOutlineColor(c2); w.draw(in); // thin inner line
}
w.setView(old);
}
int stepEvents(const Level& L, const GameState& prev, const GameState& cur, std::string* out) { // same words as the simulation's own feed
int n = 0;
if ((cur.p.keyMask & ~prev.p.keyMask) != 0 && n < MAX_EVENTS) out[n++] = "Picked up a keycard";
if (cur.p.itemsTaken != prev.p.itemsTaken && n < MAX_EVENTS) out[n++] = "Picked up a gadget";
if (cur.empUntil > prev.empUntil && n < MAX_EVENTS) out[n++] = "EMP: cameras are down";
if (cur.p.disguiseUntil > prev.p.disguiseUntil && n < MAX_EVENTS) out[n++] = "Disguise on";
if (cur.p.cracked != 0 && prev.p.cracked == 0 && n < MAX_EVENTS) out[n++] = "Vault cracked";
bool heard = false; for (int i = 0; i < L.nGuards; i++) if (prev.g[i].mode == GM_PATROL && cur.g[i].mode == GM_INVESTIGATE) heard = true;
if (heard && n < MAX_EVENTS) out[n++] = "A guard heard something";
if (cur.alert > prev.alert && cur.status == S_PLAYING && n < MAX_EVENTS) out[n++] = "A camera spotted you";
if (cur.status != prev.status && n < MAX_EVENTS) {
if (cur.status == S_CAUGHT) out[n++] = "Caught by a guard"; else if (cur.status == S_LOCKDOWN) out[n++] = "Lockdown"; else if (cur.status == S_WON) out[n++] = "Escaped"; else if (cur.status == S_TIMEOUT) out[n++] = "Out of time";
}
return n;
}
