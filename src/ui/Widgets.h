// Widgets.h: reusable Button, TextBox and Slider used by every screen
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
#include "Theme.h"

inline std::string upperCase(const std::string& s) { // ASCII upper case, used for every button and field label
std::string o = s; for (size_t i = 0; i < o.size(); i++) if (o[i] >= 'a' && o[i] <= 'z') o[i] = (char)(o[i] - 32);
return o;
}

enum ButtonStyle { BS_SECONDARY, BS_PRIMARY, BS_TAB }; // outlined, pink fill, or text with an underline

struct Button {
sf::RectangleShape box; sf::Text label; bool hot = false, enabled = true, selected = false; int style = BS_SECONDARY; // hot = mouse is over it; selected = chosen option; disabled = dim and no clicks
std::string raw; unsigned baseSize = Theme::SIZE_BODY; // label as given (drawn upper case) and the size it is shrunk from
void init(const sf::Font& f, const std::string& s, float x, float y, float w, float h) {
box.setPosition(x, y); box.setSize(sf::Vector2f(w, h));
label.setFont(f); raw = s; label.setCharacterSize(baseSize); // body size label
label.setFillColor(Theme::Text);
}
void init(const sf::Font& f, const std::string& s, float x, float y, float w, float h, unsigned size) { baseSize = size; init(f, s, x, y, w, h); } // with an explicit label size
void setFont(const sf::Font& f, unsigned size) { label.setFont(f); baseSize = size; } // switch to the display font
void setText(const std::string& s) { raw = s; } // change the label without moving it
bool clicked(const sf::Event& e) { // true on a left click inside the button
if (e.type == sf::Event::MouseMoved) hot = box.getGlobalBounds().contains((float)e.mouseMove.x, (float)e.mouseMove.y);
if (!enabled) return false; // disabled buttons ignore clicks
return e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left &&
box.getGlobalBounds().contains((float)e.mouseButton.x, (float)e.mouseButton.y);
}
void draw(sf::RenderWindow& w) {
sf::Vector2f p = box.getPosition(), s = box.getSize(); sf::Color txt = Theme::Text, fill = Theme::Button, edge = Theme::ButtonBorder; // secondary look
if (style == BS_PRIMARY) { txt = Theme::AccentText; fill = Theme::Accent; edge = Theme::Accent; if (hot && enabled) { fill = Theme::AccentHot; edge = Theme::AccentHot; } }
else if (style == BS_TAB) { fill = sf::Color::Transparent; edge = sf::Color::Transparent; txt = Theme::TextDim; if (selected) txt = Theme::Text; else if (hot && enabled) txt = Theme::Text; }
else { if (hot && enabled) fill = Theme::ButtonHot; if (selected) edge = Theme::Accent; }
if (!enabled) { txt = Theme::Disabled; edge = Theme::Disabled; if (style == BS_PRIMARY) fill = Theme::Panel; } // disabled: dim outline and text, still reads as a button
box.setFillColor(fill); box.setOutlineThickness(0.f);
w.draw(box);
if (style != BS_TAB) { sf::RectangleShape b(s - sf::Vector2f(2.f, 2.f)); b.setPosition(p + sf::Vector2f(1.f, 1.f)); b.setFillColor(sf::Color::Transparent); b.setOutlineThickness(1.f); b.setOutlineColor(edge); w.draw(b); } // 1px border just outside the fill
else if (selected) { sf::RectangleShape u(sf::Vector2f(s.x, 3.f)); u.setPosition(p.x, p.y + s.y - 3.f); u.setFillColor(Theme::Accent); w.draw(u); } // active tab underline
label.setString(upperCase(raw)); label.setFillColor(txt); label.setCharacterSize(baseSize);
while (label.getCharacterSize() > 9 && label.getLocalBounds().width > s.x - 12.f) label.setCharacterSize(label.getCharacterSize() - 1); // shrink long labels to fit
sf::FloatRect lb = label.getLocalBounds();
label.setPosition(std::floor(p.x + (s.x - lb.width) / 2.f - lb.left), std::floor(p.y + (s.y - lb.height) / 2.f - lb.top)); // centred
w.draw(label);
}
};

struct TextBox {
sf::RectangleShape box; sf::Text text; std::string value, label; bool focus = false, password = false; size_t maxLen = 16; // focus = gets typed keys; label = small caption above the box
void init(const sf::Font& f, float x, float y, float w) {
box.setPosition(x, y); box.setSize(sf::Vector2f(w, 36.f));
box.setFillColor(Theme::InputBg); box.setOutlineThickness(-1.f);
text.setFont(f); text.setCharacterSize(Theme::SIZE_BODY); text.setFillColor(Theme::Text);
text.setPosition(x + 10.f, y + 6.f);
}
void handle(const sf::Event& e) {
if (e.type == sf::Event::MouseButtonPressed) focus = box.getGlobalBounds().contains((float)e.mouseButton.x, (float)e.mouseButton.y);
if (focus && e.type == sf::Event::TextEntered) {
unsigned c = e.text.unicode;
if (c == 8 && !value.empty()) value.pop_back(); // backspace
else if (c >= 32 && c < 127 && value.size() < maxLen) value += (char)c; // printable ASCII only
}
}
void draw(sf::RenderWindow& w) {
sf::Vector2f p = box.getPosition(), s = box.getSize();
if (focus) box.setOutlineColor(Theme::Accent); // focused border is pink
else box.setOutlineColor(Theme::InputBorder);
w.draw(box);
if (!label.empty() && text.getFont() != NULL) { sf::Text l(upperCase(label), *text.getFont(), Theme::SIZE_SMALL); l.setFillColor(Theme::Label); l.setPosition(std::floor(p.x), std::floor(p.y - 21.f)); w.draw(l); } // caption above
std::string shown = value; if (password) shown = std::string(value.size(), '*'); // mask for passwords
text.setString(shown); text.setPosition(std::floor(p.x + 12.f), std::floor(p.y + (s.y - (float)text.getCharacterSize()) / 2.f - 3.f)); w.draw(text);
if (focus) { float cx = p.x + 12.f + text.getLocalBounds().width + text.getLocalBounds().left + 2.f; sf::RectangleShape c(sf::Vector2f(1.f, s.y - 16.f)); c.setPosition(std::floor(cx), p.y + 8.f); c.setFillColor(Theme::Text); w.draw(c); } // caret after the text
}
};

struct Slider {
sf::RectangleShape track, knob; int minV = 0, maxV = 100, value = 0; bool dragging = false; // knob is the draggable part
void init(float x, float y, float w, int lo, int hi) {
minV = lo; maxV = hi; value = lo;
track.setPosition(x, y); track.setSize(sf::Vector2f(w, 4.f)); track.setFillColor(Theme::BoxOutline); // thin purple track
knob.setSize(sf::Vector2f(10.f, 20.f)); knob.setFillColor(Theme::Cyan); // cyan handle
place();
}
void place() { // move the knob to match value
float span = (float)(maxV - minV); float frac = 0.f; // fraction of the way from minV to maxV
if (span > 0.f) frac = (float)(value - minV) / span;
float tx = track.getPosition().x; float tw = track.getSize().x; // track geometry
knob.setPosition(tx + frac * (tw - 10.f), track.getPosition().y - 8.f); // knob centred on the track
}
void setValue(int v) { // clamps to the range and moves the knob
if (v < minV) v = minV;
if (v > maxV) v = maxV;
value = v; place();
}
bool setFromMouse(float mx) { // value from mouse x; true when it changed
float tx = track.getPosition().x; float tw = track.getSize().x - 10.f; // usable width for the knob centre
if (tw <= 0.f) return false; // avoids dividing by zero on a zero-width track
float frac = (mx - tx - 5.f) / tw; // knob centre follows the mouse
if (frac < 0.f) frac = 0.f;
if (frac > 1.f) frac = 1.f;
int v = minV + (int)(frac * (float)(maxV - minV) + 0.5f); // round to nearest
if (v == value) return false;
setValue(v); return true;
}
bool handle(const sf::Event& e) { // true when the value changed
if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
sf::FloatRect hit(track.getPosition().x, track.getPosition().y - 8.f, track.getSize().x, 20.f); // covers track and knob
if (!hit.contains((float)e.mouseButton.x, (float)e.mouseButton.y)) return false;
dragging = true; return setFromMouse((float)e.mouseButton.x); // press jumps the value and starts the drag
}
if (e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Left) { dragging = false; return false; }
if (e.type == sf::Event::MouseMoved && dragging) return setFromMouse((float)e.mouseMove.x);
return false;
}
void draw(sf::RenderWindow& w) { w.draw(track); w.draw(knob); }
};
