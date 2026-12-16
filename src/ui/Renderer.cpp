// Renderer.cpp: top bar, text helper and the map renderer (rooms, corridors, guards, cameras, keys, gadgets, player)
#include "ui/Renderer.h"
#include "ui/Theme.h"
#include <cmath>
sf::Vector2f roomPos(const Level& L, int room) { return sf::Vector2f((float)L.rooms[room].x, (float)L.rooms[room].y); }
std::string displayName(const std::string& s) { std::string o = s; for (size_t i = 0; i < o.size(); i++) if (o[i] == '_') o[i] = ' '; return o; }
static sf::Vector2f lerp(sf::Vector2f a, sf::Vector2f b, float t) { return a + (b - a) * t; }
void drawText(sf::RenderWindow& w, const sf::Font& f, const std::string& s, float x, float y, unsigned size, sf::Color c) {
sf::Text t(s, f, size); t.setFillColor(c); t.setPosition(x, y); w.draw(t);
}
void drawTopBar(sf::RenderWindow& w, const App& app, const std::string& title, const std::string& right) {
sf::RectangleShape bar(sf::Vector2f((float)Theme::WIN_W, (float)Theme::TOP_H)); bar.setFillColor(Theme::Panel); w.draw(bar);
sf::RectangleShape line(sf::Vector2f((float)Theme::WIN_W, 1.f)); line.setPosition(0.f, (float)Theme::TOP_H - 1.f); line.setFillColor(Theme::BoxOutline); w.draw(line); // 1px line under the bar
drawText(w, app.bold, title, 24.f, 14.f, Theme::SIZE_TITLE, Theme::Text);
std::string r = app.user.name; // user name, then the screen's own status text
if (right.size() > 0) { if (r.size() > 0) r += "    "; r += right; }
sf::Text t(r, app.font, Theme::SIZE_BODY); t.setFillColor(Theme::TextDim);
t.setPosition((float)Theme::WIN_W - 24.f - t.getLocalBounds().width, 18.f); w.draw(t);
}
void drawMap(sf::RenderWindow& w, const sf::Font& f, const Level& L, const GameState& prev, const GameState& cur, float alpha) {
for (int r = 0; r < L.nRooms; r++) for (LNode<Edge>* n = L.adj[r].head(); n != NULL; n = n->next) { // corridors first
if (n->data.to < r) continue; // each corridor once
sf::Color c = Theme::Door; if (n->data.kind == E_VENT) c = Theme::Vent; else if (n->data.kind == E_LOCKED) c = Theme::Locked;
sf::Vertex line[2] = { sf::Vertex(roomPos(L, r), c), sf::Vertex(roomPos(L, n->data.to), c) }; w.draw(line, 2, sf::Lines);
}
int guardAt[MAX_ROOMS] = {}; for (int r = 0; r < L.nRooms; r++) guardAt[r] = 0; // guards standing in each room now
for (int i = 0; i < L.nGuards; i++) guardAt[cur.g[i].room]++;
for (int r = 0; r < L.nRooms; r++) { // rooms, tint, player outline
sf::RectangleShape box(sf::Vector2f(96.f, 52.f)); box.setOrigin(48.f, 26.f); box.setPosition(roomPos(L, r)); box.setFillColor(Theme::RoomFill); box.setOutlineThickness(3.f);
if (L.rooms[r].type == R_START) box.setOutlineColor(Theme::StartOutline); else if (L.rooms[r].type == R_VAULT) box.setOutlineColor(Theme::VaultOutline);
else if (L.rooms[r].type == R_EXIT) box.setOutlineColor(Theme::ExitOutline); else box.setOutlineColor(Theme::RoomOutline);
w.draw(box);
if (guardAt[r] > 0) { sf::RectangleShape tint(sf::Vector2f(96.f, 52.f)); tint.setOrigin(48.f, 26.f); tint.setPosition(roomPos(L, r)); tint.setFillColor(Theme::Danger); w.draw(tint); } // guard here now
if (cur.p.room == r) { sf::RectangleShape ring(sf::Vector2f(108.f, 64.f)); ring.setOrigin(54.f, 32.f); ring.setPosition(roomPos(L, r)); ring.setFillColor(sf::Color::Transparent); ring.setOutlineThickness(2.f); ring.setOutlineColor(Theme::Vent); w.draw(ring); } // player room
}
for (int c = 0; c < L.nCameras; c++) { // cameras: icon above the centroid of the rooms in view, triangle to each covered room
const CameraDef& cd = L.cameras[c]; if (cd.nViews <= 0) continue;
int dwell = cd.dwell; if (dwell < 1) dwell = 1;
int v = (cur.tick / dwell) % cd.nViews; bool off = cur.tick < cur.empUntil; // off while the EMP runs
float sx = 0.f, sy = 0.f; int cnt = 0;
for (int k = 0; k < cd.viewCount[v]; k++) { sf::Vector2f p = roomPos(L, cd.viewRooms[v][k]); sx += p.x; sy += p.y; cnt++; }
if (cnt == 0) continue;
sf::Vector2f ic(sx / cnt, sy / cnt - 30.f);
sf::Color tc = Theme::Camera; tc.a = 50; sf::Color ec = Theme::Camera;
if (off) { tc.a = 25; ec = Theme::TextDim; }
for (int k = 0; k < cd.viewCount[v]; k++) {
sf::Vector2f to = roomPos(L, cd.viewRooms[v][k]); sf::Vector2f d = to - ic; float len = std::sqrt(d.x * d.x + d.y * d.y); if (len < 1.f) continue;
sf::Vector2f nrm(-d.y / len * 20.f, d.x / len * 20.f); // half width of the beam at the room
sf::ConvexShape tri(3); tri.setPoint(0, ic); tri.setPoint(1, to + nrm); tri.setPoint(2, to - nrm); tri.setFillColor(tc); w.draw(tri);
}
sf::RectangleShape sq(sf::Vector2f(12.f, 12.f)); sq.setOrigin(6.f, 6.f); sq.setPosition(ic); sq.setFillColor(ec); w.draw(sq);
if (!off) { // thin ring that fills as this view's dwell time runs out
float prog = ((float)(cur.tick % dwell) + alpha) / (float)dwell; if (prog > 1.f) prog = 1.f;
int segs = (int)(prog * 36.f + 0.5f);
if (segs > 0) { sf::VertexArray ring(sf::TriangleStrip, (size_t)(segs + 1) * 2); const float R0 = 10.5f, R1 = 12.f; // 1.5px wide
for (int k = 0; k <= segs; k++) { float a = -1.5707963f + 6.2831853f * prog * (float)k / (float)segs; float cs = std::cos(a), sn = std::sin(a);
ring[(size_t)k * 2] = sf::Vertex(ic + sf::Vector2f(cs * R0, sn * R0), Theme::Camera); ring[(size_t)k * 2 + 1] = sf::Vertex(ic + sf::Vector2f(cs * R1, sn * R1), Theme::Camera); }
w.draw(ring); }
}
}
for (int r = 0; r < L.nRooms; r++) { // key icons, left-bottom of the room
sf::Vector2f p = roomPos(L, r); float x = p.x - 42.f;
for (int k = 0; k < L.nKeys; k++) {
if (L.keys[k].room != r) continue;
if ((cur.p.keyMask & (1 << (L.keys[k].keyId - 1))) != 0) continue; // already picked up
sf::RectangleShape kb(sf::Vector2f(14.f, 12.f)); kb.setPosition(x, p.y + 8.f); kb.setFillColor(Theme::Locked); w.draw(kb);
sf::Text kt(std::to_string(L.keys[k].keyId), f, 12); kt.setFillColor(Theme::Bg); kt.setPosition(x + 7.f - kt.getLocalBounds().width / 2.f, p.y + 6.f); w.draw(kt);
x += 18.f;
}
}
for (int i = 0; i < L.nItems; i++) { // gadget icons, right-bottom of the room
if ((cur.p.itemsTaken & (1 << i)) != 0) continue; // already taken
sf::Vector2f p = roomPos(L, L.items[i].room); int slot = 0; // stack several gadgets of one room side by side
for (int j = 0; j < i; j++) if (L.items[j].room == L.items[i].room && (cur.p.itemsTaken & (1 << j)) == 0) slot++;
float cx = p.x + 36.f - 16.f * slot; float cy = p.y + 15.f;
sf::CircleShape cs(7.f); cs.setOrigin(7.f, 7.f); cs.setPosition(cx, cy); cs.setFillColor(Theme::Vent); w.draw(cs);
std::string ch = "N"; if (L.items[i].type == G_EMP) ch = "E"; else if (L.items[i].type == G_DISGUISE) ch = "D";
sf::Text gt(ch, f, 12); gt.setFillColor(Theme::Bg); gt.setPosition(cx - gt.getLocalBounds().width / 2.f - gt.getLocalBounds().left, cy - 9.f); w.draw(gt);
}
for (int r = 0; r < L.nRooms; r++) { // room names, centred in the box
sf::Text t(displayName(L.rooms[r].name), f, 13); t.setFillColor(Theme::Text); sf::FloatRect b = t.getLocalBounds();
sf::Vector2f p = roomPos(L, r); t.setPosition(std::floor(p.x - b.width / 2.f - b.left), std::floor(p.y - 23.f)); w.draw(t);
}
for (int i = 0; i < L.nGuards; i++) { // guards glide between rooms
sf::Vector2f p = lerp(roomPos(L, prev.g[i].room), roomPos(L, cur.g[i].room), alpha);
sf::CircleShape d(11.f); d.setOrigin(11.f, 11.f); d.setPosition(p); d.setFillColor(Theme::Guard); w.draw(d);
}
sf::Vector2f pp = lerp(roomPos(L, prev.p.room), roomPos(L, cur.p.room), alpha); // the player
if (cur.p.transitLeft > 0) pp = lerp(roomPos(L, cur.p.room), roomPos(L, cur.p.transitTo), 0.5f); // in a vent: halfway, faded
sf::CircleShape me(10.f); me.setOrigin(10.f, 10.f); me.setPosition(pp); me.setFillColor(Theme::Player);
if (cur.p.transitLeft > 0) me.setFillColor(sf::Color(80, 220, 140, 110));
w.draw(me);
}
void drawAlertBar(sf::RenderWindow& w, const App& app, const std::string& right, int alert) {
std::string r = app.user.name; if (right.size() > 0) { if (r.size() > 0) r += "    "; r += right; } // same string as drawTopBar, to find where its text starts
for (size_t i = 0; i < r.size(); i++) if (r[i] >= '1' && r[i] <= '9') r[i] = '0'; // equal-width digits so the bar does not jitter as the tick changes
sf::Text t(r, app.font, Theme::SIZE_BODY); float left = (float)Theme::WIN_W - 24.f - t.getLocalBounds().width;
const float SW = 28.f, SH = 14.f, GAP = 4.f; float x = left - 28.f - (3.f * SW + 2.f * GAP); // three segments left of the status text
sf::Text lab("Alert", app.font, Theme::SIZE_SMALL); lab.setFillColor(Theme::TextDim); lab.setPosition(std::floor(x - 8.f - lab.getLocalBounds().width), 21.f); w.draw(lab);
for (int i = 0; i < 3; i++) {
sf::RectangleShape seg(sf::Vector2f(SW, SH)); seg.setPosition(x + (float)i * (SW + GAP), 23.f);
if (i < alert) seg.setFillColor(Theme::Guard); else { seg.setFillColor(sf::Color::Transparent); seg.setOutlineThickness(-1.5f); seg.setOutlineColor(Theme::BoxOutline); }
w.draw(seg);
}
}
