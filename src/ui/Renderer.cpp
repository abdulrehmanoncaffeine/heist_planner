// Renderer.cpp: top bar, text helper and the map renderer (rooms, corridors, guards, cameras, keys, gadgets, player)
#include "ui/Renderer.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"
#include <cmath>
sf::Vector2f roomPos(const Level& L, int room) { return sf::Vector2f((float)L.rooms[room].x, (float)L.rooms[room].y); }
std::string displayName(const std::string& s) { std::string o = s; for (size_t i = 0; i < o.size(); i++) if (o[i] == '_') o[i] = ' '; return o; }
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

// ---- blueprint map ----
namespace {
const float DEG = 57.29578f;
sf::Vector2f unitOf(sf::Vector2f d) { float n = std::sqrt(d.x * d.x + d.y * d.y); if (n < 0.0001f) return sf::Vector2f(0.f, 0.f); return d / n; }
void quad(sf::RenderWindow& w, sf::Vector2f c, float len, float wid, float angleDeg, sf::Color fill) { // rotated filled rectangle centred on c
sf::RectangleShape r(sf::Vector2f(len, wid)); r.setOrigin(len / 2.f, wid / 2.f); r.setPosition(c); r.setRotation(angleDeg); r.setFillColor(fill); w.draw(r);
}
void thickLine(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b, float th, sf::Color c) { // line of any thickness
sf::Vector2f d = b - a; float n = std::sqrt(d.x * d.x + d.y * d.y); if (n < 0.5f) return;
quad(w, (a + b) / 2.f, n, th, std::atan2(d.y, d.x) * DEG, c);
}
void dot(sf::RenderWindow& w, sf::Vector2f p, float r, sf::Color fill) { sf::CircleShape c(r, 20); c.setOrigin(r, r); c.setPosition(p); c.setFillColor(fill); w.draw(c); }
void sector(sf::RenderWindow& w, sf::Vector2f apex, float ang, float half, float rad, sf::Color fill, sf::Color edge) { // view cone: pie slice from apex, pointing at ang (radians)
sf::ConvexShape s(15); s.setPoint(0, apex);
for (int i = 0; i < 14; i++) { float a = ang - half + 2.f * half * (float)i / 13.f; s.setPoint((size_t)i + 1, apex + sf::Vector2f(std::cos(a) * rad, std::sin(a) * rad)); }
s.setFillColor(fill); s.setOutlineThickness(1.f); s.setOutlineColor(edge); w.draw(s);
}
void xMark(sf::RenderWindow& w, sf::Vector2f c, float r, float th, sf::Color col) { thickLine(w, c + sf::Vector2f(-r, -r), c + sf::Vector2f(r, r), th, col); thickLine(w, c + sf::Vector2f(-r, r), c + sf::Vector2f(r, -r), th, col); }
void boxOutline(sf::RenderWindow& w, sf::Vector2f c, sf::Vector2f half, float th, sf::Color edge, sf::Color fill) { // rectangle centred on c; th > 0 grows outward, th < 0 inward
sf::RectangleShape r(half * 2.f); r.setOrigin(half); r.setPosition(c); r.setFillColor(fill); r.setOutlineThickness(th); r.setOutlineColor(edge); w.draw(r);
}
float tagBox(sf::RenderWindow& w, const sf::Font& f, const std::string& s, float cx, float top, unsigned sz, sf::Color tc, sf::Color bc, float maxW) { // bordered tag with the text split in two lines when wider than maxW; returns its height
std::string l1 = s, l2; sf::Text t(s, f, sz);
if (t.getLocalBounds().width > maxW) { size_t best = std::string::npos, mid = s.size() / 2; for (size_t i = 0; i < s.size(); i++) if (s[i] == ' ') { int di = (int)i - (int)mid, db = 0; if (di < 0) di = -di; if (best != std::string::npos) { db = (int)best - (int)mid; if (db < 0) db = -db; } if (best == std::string::npos || di < db) best = i; } if (best != std::string::npos) { l1 = s.substr(0, best); l2 = s.substr(best + 1); } }
sf::Text a(l1, f, sz), b(l2, f, sz); float wa = a.getLocalBounds().width, wb = 0.f; if (!l2.empty()) wb = b.getLocalBounds().width;
float tw = wa; if (wb > tw) tw = wb; float ls = (float)sz + 3.f; int n = 1; if (!l2.empty()) n = 2;
float bw = std::floor(tw + 10.f), bh = ls * (float)n + 5.f; float x0 = std::floor(cx - bw / 2.f);
drawBox(w, sf::FloatRect(x0, top, bw, bh), MapTheme::TagFill, bc);
a.setFillColor(tc); a.setPosition(std::floor(cx - wa / 2.f - a.getLocalBounds().left), std::floor(top + 3.f - (float)sz * 0.12f)); w.draw(a);
if (n == 2) { b.setFillColor(tc); b.setPosition(std::floor(cx - wb / 2.f - b.getLocalBounds().left), std::floor(top + 3.f + ls - (float)sz * 0.12f)); w.draw(b); }
return bh;
}
bool passEnds(const Level& L, int ra, int rb, sf::Vector2f hf, sf::Vector2f& p0, sf::Vector2f& p1) { // where the corridor between two room boxes leaves one and enters the other
sf::Vector2f a = roomPos(L, ra), b = roomPos(L, rb), d = b - a; float tx = 1e9f, ty = 1e9f;
if (std::fabs(d.x) > 0.01f) tx = hf.x / std::fabs(d.x);
if (std::fabs(d.y) > 0.01f) ty = hf.y / std::fabs(d.y);
float t = tx; if (ty < t) t = ty;
if (t * 2.f >= 0.97f) return false; // boxes touch: no corridor to draw
p0 = a + d * t; p1 = b - d * t; return true;
}
int guardNext(const Level& L, int gi, const GuardRuntime& g, int tick) { // the next room the guard walks to, or -1
if (g.mode == GM_PATROL) {
const CircularList<int>& lp = L.guards[gi].loop; int n = lp.size(); if (n < 2) return -1;
for (int k = 1; k <= n; k++) { int r = lp.at(tick + k + g.phase); if (r != g.room) return r; } // skip pauses
return -1;
}
if (g.pathPos + 1 < g.pathLen) return g.path[g.pathPos + 1];
return -1;
}
}
sf::Vector2f roomHalf(const Level& L) { // 72x42 at most; shrinks until no two rooms come closer than 22px
float hw = 72.f, hh = 42.f;
while (hw > 40.f) {
bool ok = true;
for (int a = 0; a < L.nRooms && ok; a++) for (int b = a + 1; b < L.nRooms && ok; b++) {
float dx = std::fabs((float)(L.rooms[a].x - L.rooms[b].x)), dy = std::fabs((float)(L.rooms[a].y - L.rooms[b].y));
if (dx < 2.f * hw + 22.f && dy < 2.f * hh + 22.f) ok = false; // too close on both axes
}
if (ok) break;
hw -= 2.f; hh = hw * 0.59f;
}
return sf::Vector2f(hw, hh);
}
void drawMap(sf::RenderWindow& w, const sf::Font& f, const Level& L, const GameState& prev, const GameState& cur, float alpha, const sf::Font* mono) {
const sf::Font* mp = &f; if (mono != NULL) mp = mono; const sf::Font& mf = *mp; // tag font
sf::Vector2f hf = roomHalf(L); const float PW = 8.f; // PW = half width of a corridor
LineBatch walls; LineBatch vents; sf::Color wallC = Theme::RoomOutline;
for (int r = 0; r < L.nRooms; r++) for (LNode<Edge>* n = L.adj[r].head(); n != NULL; n = n->next) { // corridor floors, walls and vents
if (n->data.to < r) continue; // each corridor once
sf::Vector2f p0, p1; if (!passEnds(L, r, n->data.to, hf, p0, p1)) continue;
sf::Vector2f u = unitOf(p1 - p0), nm(-u.y, u.x); float len = std::sqrt((p1.x - p0.x) * (p1.x - p0.x) + (p1.y - p0.y) * (p1.y - p0.y));
if (n->data.kind == E_VENT) { // thin dashed cyan line with a grate in the middle
for (float s = 0.f; s < len; s += 10.f) { float e = s + 5.f; if (e > len) e = len; vents.seg(p0.x + u.x * s, p0.y + u.y * s, p0.x + u.x * e, p0.y + u.y * e, Theme::Vent); }
continue;
}
sf::Vector2f q0 = p0 - u * 14.f, q1 = p1 + u * 14.f; // run on into the rooms, which are drawn over the ends
quad(w, (q0 + q1) / 2.f, len + 28.f, PW * 2.f, std::atan2(u.y, u.x) * DEG, Theme::RoomFill); // floor
walls.seg(q0.x + nm.x * PW, q0.y + nm.y * PW, q1.x + nm.x * PW, q1.y + nm.y * PW, wallC); walls.seg(q0.x - nm.x * PW, q0.y - nm.y * PW, q1.x - nm.x * PW, q1.y - nm.y * PW, wallC);
}
w.draw(walls.va); w.draw(vents.va);
bool camTint[MAX_ROOMS]; int guardAt[MAX_ROOMS]; for (int r = 0; r < L.nRooms; r++) { camTint[r] = false; guardAt[r] = 0; }
for (int i = 0; i < L.nGuards; i++) guardAt[cur.g[i].room]++;
bool camOff = cur.tick < cur.empUntil; // cameras are off while the EMP runs
int camView[MAX_CAMERAS]; for (int c = 0; c < L.nCameras; c++) { camView[c] = -1; const CameraDef& cd = L.cameras[c]; if (cd.nViews <= 0) continue; int dw = cd.dwell; if (dw < 1) dw = 1; camView[c] = (cur.tick / dw) % cd.nViews; if (!camOff) for (int k = 0; k < cd.viewCount[camView[c]]; k++) camTint[cd.viewRooms[camView[c]][k]] = true; }
LineBatch rb; LineBatch fb; sf::Color dc = Theme::RoomOutline; dc.a = 90; // all room walls in one batch, and faint furniture in another
for (int r = 0; r < L.nRooms; r++) { // rooms: fill, double wall, danger tint
sf::Vector2f c = roomPos(L, r); sf::Color inner = Theme::RoomOutline; inner.a = 150;
if (L.rooms[r].type == R_START) inner = Theme::StartOutline; else if (L.rooms[r].type == R_VAULT) inner = MapTheme::Gold; else if (L.rooms[r].type == R_EXIT) inner = Theme::ExitOutline;
boxOutline(w, c, hf, 0.f, wallC, Theme::RoomFill);
rb.rect(c.x - hf.x + 0.5f, c.y - hf.y + 0.5f, c.x + hf.x - 0.5f, c.y + hf.y - 0.5f, wallC);
rb.rect(c.x - hf.x + 4.5f, c.y - hf.y + 4.5f, c.x + hf.x - 4.5f, c.y + hf.y - 4.5f, inner);
float lx = c.x - hf.x + 15.5f, rx = c.x + hf.x - 15.5f, cy = c.y + 0.5f; int v = r % 3; // furniture by the side walls, three layouts
if (v == 0) { fb.rect(lx - 4.f, cy - 9.f, lx + 4.f, cy + 9.f, dc); fb.circle(rx, cy, 5.f, dc, 12); }
else if (v == 1) { fb.rect(lx - 4.f, cy - 11.f, lx + 4.f, cy - 3.f, dc); fb.rect(lx - 4.f, cy + 3.f, lx + 4.f, cy + 11.f, dc); fb.rect(rx - 5.f, cy - 9.f, rx + 5.f, cy + 9.f, dc); }
else { fb.circle(lx, cy, 5.f, dc, 12); fb.rect(rx - 5.f, cy - 8.f, rx + 5.f, cy + 8.f, dc); fb.seg(rx - 5.f, cy, rx + 5.f, cy, dc); }
}
w.draw(rb.va); w.draw(fb.va);
for (int r = 0; r < L.nRooms; r++) { sf::Vector2f c = roomPos(L, r); if (guardAt[r] > 0 || camTint[r]) boxOutline(w, c, hf, 0.f, sf::Color::Transparent, Theme::Danger); } // watched rooms
for (int r = 0; r < L.nRooms; r++) for (LNode<Edge>* n = L.adj[r].head(); n != NULL; n = n->next) { // doorways cut into the walls, then door boxes
if (n->data.to < r || n->data.kind == E_VENT) continue;
sf::Vector2f p0, p1; if (!passEnds(L, r, n->data.to, hf, p0, p1)) continue;
sf::Vector2f u = unitOf(p1 - p0); float ang = std::atan2(u.y, u.x) * DEG;
quad(w, p0 - u * 4.f, 14.f, PW * 2.f - 3.f, ang, Theme::RoomFill); quad(w, p1 + u * 4.f, 14.f, PW * 2.f - 3.f, ang, Theme::RoomFill); // opening in each room wall
sf::Vector2f mid = (p0 + p1) / 2.f; float gap = std::sqrt((p1.x - p0.x) * (p1.x - p0.x) + (p1.y - p0.y) * (p1.y - p0.y)); float hs = 6.f; if (gap < 22.f) hs = 4.f;
bool locked = n->data.kind == E_LOCKED; sf::Color ec = Theme::Door, fc = sf::Color(30, 16, 44); if (locked) { ec = Theme::Locked; fc = sf::Color(110, 28, 54); }
boxOutline(w, mid, sf::Vector2f(hs, hs), -1.f, ec, fc); xMark(w, mid, hs - 3.f, 1.f, ec);
}
for (int c = 0; c < L.nCameras; c++) { // camera cones: from an icon above the covered rooms toward each of them
const CameraDef& cd = L.cameras[c]; int v = camView[c]; if (v < 0) continue;
float sx = 0.f, miny = 1e9f; int cnt = 0;
for (int k = 0; k < cd.viewCount[v]; k++) { sf::Vector2f p = roomPos(L, cd.viewRooms[v][k]); sx += p.x; if (p.y < miny) miny = p.y; cnt++; }
if (cnt == 0) continue;
sf::Vector2f ic(sx / (float)cnt, miny - hf.y - 28.f); if (ic.y < (float)Theme::TOP_H + 12.f) ic.y = (float)Theme::TOP_H + 12.f;
sf::Color tc = Theme::Camera; tc.a = 58; sf::Color ec = Theme::Camera; ec.a = 130; sf::Color ic2 = Theme::Camera;
if (camOff) { tc.a = 22; ec.a = 50; ic2 = Theme::TextDim; }
float firstAng = 1.5707963f;
for (int k = 0; k < cd.viewCount[v]; k++) {
sf::Vector2f to = roomPos(L, cd.viewRooms[v][k]) - ic; float len = std::sqrt(to.x * to.x + to.y * to.y); if (len < 1.f) continue;
float ang = std::atan2(to.y, to.x); if (k == 0) firstAng = ang;
sector(w, ic, ang, 0.40f, len + hf.y * 0.7f, tc, ec);
}
quad(w, ic, 14.f, 9.f, firstAng * DEG, ic2); quad(w, ic + sf::Vector2f(std::cos(firstAng), std::sin(firstAng)) * 8.f, 4.f, 5.f, firstAng * DEG, ic2); // camera body and lens
if (!camOff) { // thin ring that fills as this view's dwell time runs out
int dwell = cd.dwell; if (dwell < 1) dwell = 1;
float prog = ((float)(cur.tick % dwell) + alpha) / (float)dwell; if (prog > 1.f) prog = 1.f;
int segs = (int)(prog * 36.f + 0.5f);
if (segs > 0) { sf::VertexArray ring(sf::TriangleStrip, (size_t)(segs + 1) * 2); const float R0 = 11.5f, R1 = 13.f;
for (int k = 0; k <= segs; k++) { float a = -1.5707963f + 6.2831853f * prog * (float)k / (float)segs; float cs = std::cos(a), sn = std::sin(a);
ring[(size_t)k * 2] = sf::Vertex(ic + sf::Vector2f(cs * R0, sn * R0), Theme::Camera); ring[(size_t)k * 2 + 1] = sf::Vertex(ic + sf::Vector2f(cs * R1, sn * R1), Theme::Camera); }
w.draw(ring); }
}
}
sf::Vector2f gpos[MAX_GUARDS];
for (int i = 0; i < L.nGuards; i++) { // guard view cones, toward the next room
sf::Vector2f a = roomPos(L, prev.g[i].room), b = roomPos(L, cur.g[i].room); gpos[i] = a + (b - a) * alpha; sf::Vector2f dir = b - a;
if (prev.g[i].room == cur.g[i].room) { int nx = guardNext(L, i, cur.g[i], cur.tick); dir = sf::Vector2f(0.f, 0.f); if (nx >= 0) dir = roomPos(L, nx) - b; }
if (dir.x == 0.f && dir.y == 0.f) continue;
sf::Color fc = Theme::Guard; fc.a = 78; sf::Color ec = Theme::Guard; ec.a = 170;
sector(w, gpos[i], std::atan2(dir.y, dir.x), 0.52f, 76.f, fc, ec);
}
for (int r = 0; r < L.nRooms; r++) { // tags, markers and icons inside each room
sf::Vector2f p = roomPos(L, r); std::string nm = upperCase(displayName(L.rooms[r].name));
unsigned sz = 11; while (sz > 9 && monoWidth(mf, nm, sz) > hf.x * 2.f - 16.f) sz--; // smallest size is 9, after that the tag wraps
tagBox(w, mf, nm, p.x, p.y - hf.y + 8.f, sz, Theme::Text, Theme::RoomOutline, hf.x * 2.f - 16.f);
if (L.rooms[r].type == R_START) { // entrance: cyan triangle and tag under the room
sf::ConvexShape tri(3); tri.setPoint(0, sf::Vector2f(p.x, p.y + hf.y + 5.f)); tri.setPoint(1, sf::Vector2f(p.x - 6.f, p.y + hf.y + 15.f)); tri.setPoint(2, sf::Vector2f(p.x + 6.f, p.y + hf.y + 15.f)); tri.setFillColor(Theme::Cyan); w.draw(tri);
tagBox(w, mf, "ENTRANCE", p.x, p.y + hf.y + 20.f, 10, Theme::Cyan, Theme::RoomOutline, 200.f);
}
if (L.rooms[r].type == R_EXIT) drawMono(w, mf, "EXIT", p.x - monoWidth(mf, "EXIT", 10) / 2.f, p.y + hf.y - 20.f, 10, Theme::ExitOutline);
if (L.rooms[r].type == R_VAULT) { // loot glyphs: gold diamonds until the vault is cracked
for (int k = -1; k <= 1; k++) { sf::ConvexShape dm(4); sf::Vector2f c(p.x + 16.f * (float)k, p.y + hf.y - 15.f); dm.setPoint(0, c + sf::Vector2f(0.f, -6.f)); dm.setPoint(1, c + sf::Vector2f(6.f, 0.f)); dm.setPoint(2, c + sf::Vector2f(0.f, 6.f)); dm.setPoint(3, c + sf::Vector2f(-6.f, 0.f));
if (cur.p.cracked == 0) dm.setFillColor(sf::Color(240, 190, 60, 90)); else dm.setFillColor(sf::Color::Transparent);
dm.setOutlineThickness(1.f); dm.setOutlineColor(MapTheme::Gold); w.draw(dm); }
}
float kx = p.x - hf.x + 10.f; // key tiles, bottom left
for (int k = 0; k < L.nKeys; k++) {
if (L.keys[k].room != r) continue;
if ((cur.p.keyMask & (1 << (L.keys[k].keyId - 1))) != 0) continue; // already picked up
sf::RectangleShape kb(sf::Vector2f(14.f, 12.f)); kb.setPosition(kx, p.y + hf.y - 20.f); kb.setFillColor(Theme::Locked); w.draw(kb);
sf::Text kt(std::to_string(L.keys[k].keyId), mf, 11); kt.setFillColor(Theme::Bg); kt.setPosition(std::floor(kx + 7.f - kt.getLocalBounds().width / 2.f - kt.getLocalBounds().left), std::floor(p.y + hf.y - 20.f)); w.draw(kt);
kx += 18.f;
}
}
for (int i = 0; i < L.nItems; i++) { // gadget icons, bottom right of the room
if ((cur.p.itemsTaken & (1 << i)) != 0) continue; // already taken
sf::Vector2f p = roomPos(L, L.items[i].room); int slot = 0; // stack several gadgets of one room side by side
for (int j = 0; j < i; j++) if (L.items[j].room == L.items[i].room && (cur.p.itemsTaken & (1 << j)) == 0) slot++;
float cx = p.x + hf.x - 16.f - 16.f * (float)slot, cy = p.y + hf.y - 14.f;
dot(w, sf::Vector2f(cx, cy), 7.f, Theme::Vent);
std::string ch = "N"; if (L.items[i].type == G_EMP) ch = "E"; else if (L.items[i].type == G_DISGUISE) ch = "D";
sf::Text gt(ch, mf, 11); gt.setFillColor(Theme::Bg); gt.setPosition(std::floor(cx - gt.getLocalBounds().width / 2.f - gt.getLocalBounds().left), std::floor(cy - 8.f)); w.draw(gt);
}
for (int i = 0; i < L.nGuards; i++) { dot(w, gpos[i], 8.f, Theme::Bg); dot(w, gpos[i], 6.5f, Theme::Guard); } // guards: solid pink-red dots
sf::Vector2f pp = roomPos(L, prev.p.room) + (roomPos(L, cur.p.room) - roomPos(L, prev.p.room)) * alpha; // the player
if (cur.p.transitLeft > 0) pp = (roomPos(L, cur.p.room) + roomPos(L, cur.p.transitTo)) / 2.f; // in a vent: halfway, faded
if (cur.p.transitLeft == 0) { sf::Color rc = Theme::Cyan; rc.a = 200; boxOutline(w, roomPos(L, cur.p.room), hf - sf::Vector2f(1.f, 1.f), 1.f, rc, sf::Color::Transparent); } // player room gets a cyan wall
sf::Color pc = Theme::Player; if (cur.p.transitLeft > 0) pc.a = 110;
dot(w, pp, 9.f, Theme::Bg); dot(w, pp, 7.f, pc);
}

// ---- game screen furniture ----
sf::FloatRect backButtonRect() { return sf::FloatRect(1158.f, 14.f, 98.f, 32.f); }
void drawBox(sf::RenderWindow& w, sf::FloatRect r, sf::Color fill, sf::Color border) {
sf::RectangleShape b(sf::Vector2f(r.width - 2.f, r.height - 2.f)); b.setPosition(r.left + 1.f, r.top + 1.f); b.setFillColor(fill); b.setOutlineThickness(1.f); b.setOutlineColor(border); w.draw(b);
}
float monoWidth(const sf::Font& f, const std::string& s, unsigned size) { sf::Text t(s, f, size); return t.getLocalBounds().left + t.getLocalBounds().width; }
float drawMono(sf::RenderWindow& w, const sf::Font& f, const std::string& s, float x, float y, unsigned size, sf::Color c) {
sf::Text t(s, f, size); t.setFillColor(c); t.setPosition(std::floor(x), std::floor(y)); w.draw(t); return t.getLocalBounds().left + t.getLocalBounds().width;
}
void drawGameBar(sf::RenderWindow& w, const App& app, const std::string& title, const std::string& word, const std::string& right, int alert) {
drawBox(w, sf::FloatRect(0.f, 0.f, (float)Theme::WIN_W, (float)Theme::TOP_H), Theme::TopBarFill, Theme::PanelBorder);
std::string full = upperCase(title) + " \xE2\x80\x94 " + word; // title as written in the level file, then an em dash
sf::Text ti(sf::String::fromUtf8(full.begin(), full.end()), app.display, 27); ti.setFillColor(Theme::Text); sf::FloatRect tb = ti.getLocalBounds();
ti.setPosition(24.f, std::floor((float)Theme::TOP_H / 2.f - tb.height / 2.f - tb.top)); w.draw(ti);
float x = backButtonRect().left - 20.f; // everything else sits left of BACK, right to left
if (!right.empty()) { float rw = monoWidth(app.mono, right, 14); x -= rw; drawMono(w, app.mono, right, x, 22.f, 14, Theme::Label); x -= 24.f; }
if (alert >= 0) { // three alert segments, filled up to the alert level
const float SW = 24.f, SH = 14.f, GAP = 4.f; x -= 3.f * SW + 2.f * GAP;
for (int i = 0; i < 3; i++) {
sf::RectangleShape seg(sf::Vector2f(SW, SH)); seg.setPosition(x + (float)i * (SW + GAP), 23.f);
if (i < alert) seg.setFillColor(MapTheme::Danger); else { seg.setFillColor(sf::Color::Transparent); seg.setOutlineThickness(-1.f); seg.setOutlineColor(Theme::ButtonBorder); }
w.draw(seg);
}
float lw = monoWidth(app.mono, "ALERT", 14); drawMono(w, app.mono, "ALERT", x - 10.f - lw, 22.f, 14, Theme::Label);
}
}
void drawControlPanel(sf::RenderWindow& w, const App& app, sf::FloatRect r, const std::string& heading) {
drawBox(w, r, Theme::Panel, Theme::PanelBorder);
drawMono(w, app.mono, heading, r.left + 16.f, r.top + 14.f, 13, Theme::Label);
sf::RectangleShape rule(sf::Vector2f(r.width - 32.f, 1.f)); rule.setPosition(r.left + 16.f, r.top + 38.f); rule.setFillColor(Theme::PanelBorder); w.draw(rule);
}
int Timeline::tickAt(float mx) const { int t = (int)std::floor((mx - cellsX()) / cellW()); if (t < 0) t = 0; if (t > maxT) t = maxT; return t; }
bool Timeline::handle(const sf::Event& e, int& value) {
if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left && r.contains((float)e.mouseButton.x, (float)e.mouseButton.y)) { dragging = true; int t = tickAt((float)e.mouseButton.x); if (t == value) return false; value = t; return true; }
if (e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Left) { dragging = false; return false; }
if (e.type == sf::Event::MouseMoved && dragging) { int t = tickAt((float)e.mouseMove.x); if (t == value) return false; value = t; return true; }
return false;
}
void Timeline::draw(sf::RenderWindow& w, const App& app, int value, const bool* bad) const {
drawBox(w, r, MapTheme::InfoFill, Theme::PanelBorder);
drawMono(w, app.mono, "TICK: " + std::to_string(value) + " / " + std::to_string(maxT), r.left + 16.f, r.top + r.height / 2.f - 9.f, 14, Theme::Label);
float cw = cellW(), x0 = cellsX(), cy = r.top + r.height / 2.f; float ch = 12.f; // cell height
for (int t = 0; t <= maxT; t++) {
float cx0 = std::floor(x0 + (float)t * cw), cx1 = std::floor(x0 + (float)(t + 1) * cw); sf::RectangleShape c(sf::Vector2f(cx1 - cx0 - 2.f, ch)); c.setPosition(cx0, cy - ch / 2.f); // snapped to whole pixels so every cell is the same width
bool unsafe = false; if (bad != NULL && t < TICK_CAP && bad[t]) unsafe = true;
if (unsafe) { c.setFillColor(MapTheme::Danger); c.setOutlineThickness(-1.f); c.setOutlineColor(MapTheme::Danger); }
else if (t <= value) { c.setFillColor(Theme::Cyan); c.setOutlineThickness(-1.f); c.setOutlineColor(Theme::Cyan); }
else { c.setFillColor(sf::Color::Transparent); c.setOutlineThickness(-1.f); c.setOutlineColor(Theme::ButtonBorder); }
w.draw(c);
}
sf::RectangleShape mk(sf::Vector2f(4.f, 24.f)); mk.setPosition(std::floor(x0 + (float)value * cw + (cw - 2.f) / 2.f - 2.f), cy - 12.f); mk.setFillColor(Theme::Cyan); mk.setOutlineThickness(1.f); mk.setOutlineColor(Theme::Bg); w.draw(mk); // scrubber handle
}
