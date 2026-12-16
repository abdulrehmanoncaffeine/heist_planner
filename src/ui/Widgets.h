// Widgets.h: reusable Button, TextBox and Slider used by every screen
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "Theme.h"

struct Button {
sf::RectangleShape box; sf::Text label; bool hot = false, enabled = true; // hot = mouse is over it; disabled = grey and no clicks
void init(const sf::Font& f, const std::string& s, float x, float y, float w, float h) {
box.setPosition(x, y); box.setSize(sf::Vector2f(w, h));
label.setFont(f); label.setString(s); label.setCharacterSize(Theme::SIZE_BODY); // body size label
label.setFillColor(Theme::Text);
label.setPosition(x + 12.f, y + h / 2.f - 12.f);
}
void setText(const std::string& s) { label.setString(s); } // change the label without moving it
bool clicked(const sf::Event& e) { // true on a left click inside the button
if (e.type == sf::Event::MouseMoved) hot = box.getGlobalBounds().contains((float)e.mouseMove.x, (float)e.mouseMove.y);
if (!enabled) return false; // disabled buttons ignore clicks
return e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left &&
box.getGlobalBounds().contains((float)e.mouseButton.x, (float)e.mouseButton.y);
}
void draw(sf::RenderWindow& w) {
if (!enabled) { box.setFillColor(Theme::Panel); box.setOutlineThickness(-1.f); box.setOutlineColor(Theme::BoxOutline); label.setFillColor(Theme::TextDim); } // disabled: outline only, so it still reads as a button
else {
box.setOutlineThickness(0.f); label.setFillColor(Theme::Text);
if (hot) box.setFillColor(Theme::ButtonHot); // hover colour
else box.setFillColor(Theme::Button);
}
w.draw(box); w.draw(label);
}
};

struct TextBox {
sf::RectangleShape box; sf::Text text; std::string value; bool focus = false, password = false; size_t maxLen = 16; // focus = gets typed keys
void init(const sf::Font& f, float x, float y, float w) {
box.setPosition(x, y); box.setSize(sf::Vector2f(w, 36.f));
box.setFillColor(Theme::Panel); box.setOutlineThickness(2.f);
text.setFont(f); text.setCharacterSize(Theme::SIZE_BODY); text.setFillColor(Theme::Text);
text.setPosition(x + 8.f, y + 6.f);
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
if (focus) box.setOutlineColor(Theme::Focus); // focused outline
else box.setOutlineColor(Theme::BoxOutline);
std::string shown = value; if (password) shown = std::string(value.size(), '*'); // mask for passwords
text.setString(shown); w.draw(box); w.draw(text);
}
};

struct Slider {
sf::RectangleShape track, knob; int minV = 0, maxV = 100, value = 0; bool dragging = false; // knob is the draggable part
void init(float x, float y, float w, int lo, int hi) {
minV = lo; maxV = hi; value = lo;
track.setPosition(x, y); track.setSize(sf::Vector2f(w, 6.f)); track.setFillColor(Theme::BoxOutline);
knob.setSize(sf::Vector2f(12.f, 20.f)); knob.setFillColor(Theme::Text);
place();
}
void place() { // move the knob to match value
float span = (float)(maxV - minV); float frac = 0.f; // fraction of the way from minV to maxV
if (span > 0.f) frac = (float)(value - minV) / span;
float tx = track.getPosition().x; float tw = track.getSize().x; // track geometry
knob.setPosition(tx + frac * (tw - 12.f), track.getPosition().y - 7.f); // knob centred on the track
}
void setValue(int v) { // clamps to the range and moves the knob
if (v < minV) v = minV;
if (v > maxV) v = maxV;
value = v; place();
}
bool setFromMouse(float mx) { // value from mouse x; true when it changed
float tx = track.getPosition().x; float tw = track.getSize().x - 12.f; // usable width for the knob centre
if (tw <= 0.f) return false; // avoids dividing by zero on a zero-width track
float frac = (mx - tx - 6.f) / tw; // knob centre follows the mouse
if (frac < 0.f) frac = 0.f;
if (frac > 1.f) frac = 1.f;
int v = minV + (int)(frac * (float)(maxV - minV) + 0.5f); // round to nearest
if (v == value) return false;
setValue(v); return true;
}
bool handle(const sf::Event& e) { // true when the value changed
if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
sf::FloatRect hit(track.getPosition().x, track.getPosition().y - 7.f, track.getSize().x, 20.f); // covers track and knob
if (!hit.contains((float)e.mouseButton.x, (float)e.mouseButton.y)) return false;
dragging = true; return setFromMouse((float)e.mouseButton.x); // press jumps the value and starts the drag
}
if (e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Left) { dragging = false; return false; }
if (e.type == sf::Event::MouseMoved && dragging) return setFromMouse((float)e.mouseMove.x);
return false;
}
void draw(sf::RenderWindow& w) { w.draw(track); w.draw(knob); }
};
