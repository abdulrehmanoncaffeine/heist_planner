// Renderer.cpp: top bar, text helper and the map renderer (rooms, corridors, guards, cameras, keys, gadgets, player)
#include "ui/Renderer.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"
#include <cmath>
sf::Vector2f roomPos(const Level& L, int room) { return sf::Vector2f((float)L.rooms[room].x, (float)L.rooms[room].y); }
std::string displayName(const std::string& s) { std::string o = s; for (size_t i = 0; i < o.size(); i++) if (o[i] == '_') o[i] = ' '; return o; }
static sf::Vector2f lerp(sf::Vector2f a, sf::Vector2f b, float t) { return a + (b - a) * t; }
void drawText(sf::RenderWindow& w, const sf::Font& f, const std::string& s, float x, float y, unsigned size, sf::Color c) {
sf::Text t(s, f, size); t.setFillColor(c); t.setPosition(x, y); w.draw(t);
}
static std::string topBarRight(const App& app, const std::string& right) { // "USER: NAME" plus the screen's own status text
std::string r = "USER: " + upperCase(app.user.name);
if (right.size() > 0) r += "    " + upperCase(right);
return r;
}
void drawTopBar(sf::RenderWindow& w, const App& app, const std::string& title, const std::string& right) {
sf::RectangleShape bar(sf::Vector2f((float)Theme::WIN_W - 2.f, (float)Theme::TOP_H - 2.f)); bar.setPosition(1.f, 1.f); bar.setFillColor(Theme::TopBarFill); // fill with a 1px purple border around it
bar.setOutlineThickness(1.f); bar.setOutlineColor(Theme::PanelBorder); w.draw(bar);
sf::Text ti(upperCase(title), app.display, 27); ti.setFillColor(Theme::Text); sf::FloatRect tb = ti.getLocalBounds(); // title, upper case display font
ti.setPosition(24.f, std::floor((float)Theme::TOP_H / 2.f - tb.height / 2.f - tb.top)); w.draw(ti);
sf::Text t(topBarRight(app, right), app.font, Theme::SIZE_BODY); t.setFillColor(Theme::TextDim); sf::FloatRect b = t.getLocalBounds();
t.setPosition(std::floor((float)Theme::WIN_W - 24.f - b.width - b.left), std::floor((float)Theme::TOP_H / 2.f - b.height / 2.f - b.top)); w.draw(t);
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
std::string r = topBarRight(app, right); // same string as drawTopBar, to find where its text starts
for (size_t i = 0; i < r.size(); i++) if (r[i] >= '1' && r[i] <= '9') r[i] = '0'; // equal-width digits so the bar does not jitter as the tick changes
sf::Text t(r, app.font, Theme::SIZE_BODY); float left = (float)Theme::WIN_W - 24.f - t.getLocalBounds().width;
const float SW = 28.f, SH = 14.f, GAP = 4.f; float x = left - 28.f - (3.f * SW + 2.f * GAP); // three segments left of the status text
sf::Text lab("ALERT", app.mono, Theme::SIZE_SMALL); lab.setFillColor(Theme::Label); lab.setPosition(std::floor(x - 8.f - lab.getLocalBounds().width), 21.f); w.draw(lab);
for (int i = 0; i < 3; i++) {
sf::RectangleShape seg(sf::Vector2f(SW, SH)); seg.setPosition(x + (float)i * (SW + GAP), 23.f);
if (i < alert) seg.setFillColor(Theme::Guard); else { seg.setFillColor(sf::Color::Transparent); seg.setOutlineThickness(-1.5f); seg.setOutlineColor(Theme::ButtonBorder); }
w.draw(seg);
}
}

// ---- backdrop and panel frame ----
namespace {
struct LineBatch { // one vertex array of 1px lines with a colour per vertex, drawn with a single call
sf::VertexArray va; LineBatch() : va(sf::Lines) {}
void seg(float x0, float y0, float x1, float y1, sf::Color c) { va.append(sf::Vertex(sf::Vector2f(x0, y0), c)); va.append(sf::Vertex(sf::Vector2f(x1, y1), c)); }
void rect(float x0, float y0, float x1, float y1, sf::Color c) { seg(x0, y0, x1, y0, c); seg(x1, y0, x1, y1, c); seg(x1, y1, x0, y1, c); seg(x0, y1, x0, y0, c); } // outline of a box
void arc(float cx, float cy, float r, float a0, float a1, sf::Color c, int segs) { // circle arc, angles in radians
for (int i = 0; i < segs; i++) { float t0 = a0 + (a1 - a0) * (float)i / (float)segs, t1 = a0 + (a1 - a0) * (float)(i + 1) / (float)segs;
seg(cx + r * std::cos(t0), cy + r * std::sin(t0), cx + r * std::cos(t1), cy + r * std::sin(t1), c); }
}
void circle(float cx, float cy, float r, sf::Color c, int segs) { arc(cx, cy, r, 0.f, 6.2831853f, c, segs); }
void plus(float cx, float cy, float arm, sf::Color c) { seg(cx - arm, cy + 0.5f, cx + arm + 1.f, cy + 0.5f, c); seg(cx + 0.5f, cy - arm, cx + 0.5f, cy + arm + 1.f, c); } // small + mark
};
const float PI2 = 6.2831853f;
void gridLines(LineBatch& b) { // the faint square grid over the whole window
for (int i = 0; i * 40 <= Theme::WIN_W; i++) { sf::Color c = Theme::Grid; if (i % 4 == 0) c = Theme::GridMajor; b.seg((float)(i * 40) + 0.5f, 0.f, (float)(i * 40) + 0.5f, (float)Theme::WIN_H, c); }
for (int i = 0; i * 40 <= Theme::WIN_H; i++) { sf::Color c = Theme::Grid; if (i % 4 == 0) c = Theme::GridMajor; b.seg(0.f, (float)(i * 40) + 0.5f, (float)Theme::WIN_W, (float)(i * 40) + 0.5f, c); }
}
void crossTicks(LineBatch& b, float cx, float cy, float from, float to, float step, sf::Color c, float topEdge) { // tick marks along both axes, outside radius 'from'
for (float d = from; d <= to; d += step) {
float len = 6.f; if (((int)((d - from) / step)) % 4 == 0) len = 10.f; // every fourth tick is longer
b.seg(std::floor(cx - d) + 0.5f, cy - len, std::floor(cx - d) + 0.5f, cy + len, c); b.seg(std::floor(cx + d) + 0.5f, cy - len, std::floor(cx + d) + 0.5f, cy + len, c);
if (cy - d > topEdge) b.seg(cx - len, std::floor(cy - d) + 0.5f, cx + len, std::floor(cy - d) + 0.5f, c);
if (cy + d < (float)Theme::WIN_H) b.seg(cx - len, std::floor(cy + d) + 0.5f, cx + len, std::floor(cy + d) + 0.5f, c);
}
}
void vaultDoor(sf::RenderWindow& w, LineBatch& b, float cx, float cy) { // line drawing of a round vault door, in mockup coordinates scaled to the window
const float K = 0.952f; const float MX = 672.f, MY = 378.f; // mockup is 1344 wide; its centre is (672, 378)
float X0 = cx - MX * K, Y0 = cy - MY * K; // maps a mockup point to the window
sf::CircleShape body(244.f, 96); body.setOrigin(244.f, 244.f); body.setPosition(cx, cy); body.setFillColor(sf::Color(32, 19, 48)); w.draw(body); // slightly lighter door face
sf::Color c = Theme::VaultLine; sf::Color f = Theme::RadarFaint;
b.circle(cx, cy, 244.f, c, 120); b.circle(cx, cy, 234.f, c, 120); b.circle(cx, cy, 218.f, f, 120); b.circle(cx, cy, 206.f, f, 120); b.circle(cx, cy, 152.f, f, 96); // door rim rings
b.arc(cx, cy, 271.f, 2.55f, 3.73f, c, 24); b.arc(cx, cy, 262.f, 2.6f, 3.68f, f, 24); // hinge-side arc
#define MX_(x) (X0 + (x) * K)
#define MY_(y) (Y0 + (y) * K)
const float hb[4][4] = { {312, 126, 380, 180}, {312, 575, 380, 630}, {330, 186, 446, 252}, {330, 505, 446, 572} }; // hinge blocks and plates
for (int i = 0; i < 4; i++) { sf::RectangleShape fr(sf::Vector2f((hb[i][2] - hb[i][0]) * K, (hb[i][3] - hb[i][1]) * K)); fr.setPosition(MX_(hb[i][0]), MY_(hb[i][1])); fr.setFillColor(sf::Color(40, 24, 60)); w.draw(fr); } // filled hinge blocks
for (int i = 0; i < 4; i++) b.rect(MX_(hb[i][0]), MY_(hb[i][1]), MX_(hb[i][2]), MY_(hb[i][3]), c);
b.seg(MX_(330), MY_(252), MX_(330), MY_(505), c); b.rect(MX_(344), MY_(180), MX_(366), MY_(190), f); b.rect(MX_(344), MY_(570), MX_(366), MY_(580), f); // door edge and hinge pins
b.circle(MX_(322), MY_(140), 3.f, c, 10); b.circle(MX_(322), MY_(160), 3.f, c, 10); b.circle(MX_(322), MY_(590), 3.f, c, 10); b.circle(MX_(322), MY_(612), 3.f, c, 10); // hinge bolts
b.rect(MX_(352), MY_(350), MX_(376), MY_(406), c); b.rect(MX_(428), MY_(350), MX_(446), MY_(406), c); b.rect(MX_(376), MY_(370), MX_(428), MY_(386), c); b.circle(MX_(363), MY_(364), 2.5f, c, 10); b.circle(MX_(363), MY_(392), 2.5f, c, 10); // left lock bolt
b.rect(MX_(632), MY_(128), MX_(712), MY_(162), c); b.rect(MX_(654), MY_(128), MX_(690), MY_(148), f); b.circle(MX_(642), MY_(140), 2.5f, c, 10); b.circle(MX_(700), MY_(140), 2.5f, c, 10); // top bolt
b.rect(MX_(632), MY_(594), MX_(712), MY_(628), c); b.rect(MX_(654), MY_(608), MX_(690), MY_(628), f); b.circle(MX_(642), MY_(616), 2.5f, c, 10); b.circle(MX_(700), MY_(616), 2.5f, c, 10); // bottom bolt
b.seg(MX_(900), MY_(288), MX_(968), MY_(288), c); b.seg(MX_(968), MY_(288), MX_(986), MY_(302), c); b.seg(MX_(986), MY_(302), MX_(986), MY_(452), c); // handle, outer edge
b.seg(MX_(986), MY_(452), MX_(968), MY_(465), c); b.seg(MX_(968), MY_(465), MX_(900), MY_(465), c); b.seg(MX_(900), MY_(302), MX_(972), MY_(302), f); b.seg(MX_(972), MY_(302), MX_(972), MY_(452), f); b.seg(MX_(972), MY_(452), MX_(900), MY_(452), f); // handle, inner edge
const float bars[2][4] = { {906, 252, 960, 238}, {906, 500, 960, 514} }; // slanted locking bars on the right of the door
for (int i = 0; i < 2; i++) { b.seg(MX_(bars[i][0]), MY_(bars[i][1]), MX_(bars[i][2]), MY_(bars[i][3]), c); b.seg(MX_(bars[i][0]), MY_(bars[i][1] + 14.f), MX_(bars[i][2]), MY_(bars[i][3] + 14.f), c); b.seg(MX_(bars[i][2]), MY_(bars[i][3]), MX_(bars[i][2]), MY_(bars[i][3] + 14.f), c); }
b.rect(MX_(901), MY_(372), MX_(918), MY_(384), f); // dial stub
#undef MX_
#undef MY_
}
}
void drawBackdrop(sf::RenderWindow& w, const App& app, int kind) {
(void)app; // reserved for per-user tinting; the backdrop is static
LineBatch b; gridLines(b);
if (kind == BD_RADAR) { // menu: purple rings, faint diagonals, purple crosshair, orange registration marks
const float cx = 640.f, cy = 360.f; const float rad[6] = { 600.f, 499.f, 439.f, 320.f, 254.f, 192.f };
for (int i = 0; i < 6; i++) { b.circle(cx, cy, rad[i], Theme::Radar, 160); b.circle(cx, cy, rad[i] + 1.f, Theme::Radar, 160); } // two passes make the ring about 2px
b.seg(0.f, cy - cx * 0.5625f, (float)Theme::WIN_W, cy + cx * 0.5625f, Theme::RadarFaint); b.seg(0.f, cy + cx * 0.5625f, (float)Theme::WIN_W, cy - cx * 0.5625f, Theme::RadarFaint); // diagonals
b.seg(84.f, cy + 0.5f, 1196.f, cy + 0.5f, Theme::Radar); b.seg(cx + 0.5f, (float)Theme::TOP_H, cx + 0.5f, (float)Theme::WIN_H, Theme::Radar); // crosshair
crossTicks(b, cx, cy, 400.f, 560.f, 40.f, Theme::Radar, (float)Theme::TOP_H + 4.f);
crossTicks(b, cx, cy, 190.f, 340.f, 29.f, Theme::Radar, (float)Theme::TOP_H + 4.f);
const float mk[10][2] = { {80, 78}, {320, 160}, {960, 160}, {1200, 78}, {80, 640}, {320, 560}, {960, 560}, {1200, 640}, {84, 360}, {1196, 360} }; // registration marks
for (int i = 0; i < 10; i++) b.plus(mk[i][0], mk[i][1], 6.f, Theme::Orange);
sf::Color dot(Theme::Orange.r, Theme::Orange.g, Theme::Orange.b, 110); // tiny dots on a sparse grid
for (int i = 0; i < 8; i++) for (int j = 0; j < 6; j++) b.plus(80.f + (float)i * 160.f, 78.f + (float)j * 112.f, 1.f, dot);
w.draw(b.va);
} else if (kind == BD_VAULT) { // login: purple rings, teal diagonals and crosshair, then the vault door
const float cx = 640.f, cy = 360.f; const float rad[5] = { 578.f, 500.f, 435.f, 373.f, 320.f };
for (int i = 0; i < 5; i++) { b.circle(cx, cy, rad[i], Theme::Radar, 160); b.circle(cx, cy, rad[i] + 1.f, Theme::Radar, 160); }
sf::Color tl(Theme::Teal.r, Theme::Teal.g, Theme::Teal.b, 210); // teal at reduced strength
b.seg(cx - 640.f, cy - 640.f, cx + 640.f, cy + 640.f, tl); b.seg(cx - 640.f, cy + 640.f, cx + 640.f, cy - 640.f, tl); // 45 degree diagonals
b.seg(0.f, cy + 0.5f, (float)Theme::WIN_W, cy + 0.5f, tl); b.seg(cx + 0.5f, 0.f, cx + 0.5f, (float)Theme::WIN_H, tl); // crosshair
crossTicks(b, cx, cy, 330.f, 500.f, 16.f, tl, 0.f);
w.draw(b.va);
LineBatch d; vaultDoor(w, d, cx, cy); w.draw(d.va); // the door covers the lines behind it
} else w.draw(b.va); // grid only
}
void drawPanelFrame(sf::RenderWindow& w, sf::FloatRect r, sf::Color bracket, bool ticks) {
sf::RectangleShape f(sf::Vector2f(r.width - 2.f, r.height - 2.f)); f.setPosition(r.left + 1.f, r.top + 1.f); f.setFillColor(Theme::Panel); f.setOutlineThickness(1.f); f.setOutlineColor(Theme::PanelBorder); w.draw(f); // fill with a 1px border outside it
const float L = 14.f, T = 3.f; // bracket arm length and thickness
const float xs[2] = { r.left, r.left + r.width }, ys[2] = { r.top, r.top + r.height };
for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { // one L-shaped bracket per corner
float hx = xs[i], hy = ys[j], vx = xs[i], vy = ys[j]; // top-left of the two arms
if (i == 1) { hx -= L; vx -= T; } // right corners: arms point left
if (j == 1) { hy -= T; vy -= L; } // bottom corners: arms point up
sf::RectangleShape h(sf::Vector2f(L, T)); sf::RectangleShape v(sf::Vector2f(T, L)); h.setFillColor(bracket); v.setFillColor(bracket);
h.setPosition(hx, hy); v.setPosition(vx, vy); w.draw(h); w.draw(v);
}
if (ticks) { // login: thin inner corner marks and mid-edge ticks
LineBatch b; sf::Color c(150, 110, 175); const float in = 12.f, a = 9.f;
for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
float x = xs[i] + in, y = ys[j] + in, sx = a, sy = a; // arms point into the panel
if (i == 1) { x = xs[i] - in; sx = -a; }
if (j == 1) { y = ys[j] - in; sy = -a; }
b.seg(x, y, x + sx, y, c); b.seg(x, y, x, y + sy, c);
}
float mx = r.left + r.width / 2.f, my = r.top + r.height / 2.f;
b.seg(mx, r.top + 12.f, mx, r.top + 20.f, c); b.seg(mx, r.top + r.height - 12.f, mx, r.top + r.height - 20.f, c);
b.seg(r.left + 12.f, my, r.left + 20.f, my, c); b.seg(r.left + r.width - 12.f, my, r.left + r.width - 20.f, my, c);
w.draw(b.va);
}
}
