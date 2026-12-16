// ScreenKit.h: small drawing helpers shared by the list and table screens (head bar with Back, headings, rules, aligned text in the display and mono fonts)
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
#include "ui/App.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/Theme.h"
namespace Kit {
inline const sf::Color Divider(110, 60, 140, 120);   // thin purple row divider
inline const sf::Color RowTint(255, 45, 120, 30);    // fill behind the player's own row
inline const sf::Color BarFill(130, 80, 170);        // chart bars (purple)
enum Align { A_LEFT, A_RIGHT, A_CENTRE };            // horizontal anchor for put()
inline sf::Text mk(const sf::Font& f, const std::string& s, unsigned size, sf::Color c) { // text from UTF-8 so the superscript and middle dot show
sf::Text t; t.setFont(f); t.setString(sf::String::fromUtf8(s.begin(), s.end())); t.setCharacterSize(size); t.setFillColor(c); return t;
}
inline float width(const sf::Font& f, const std::string& s, unsigned size) { sf::Text t = mk(f, s, size, sf::Color::White); return t.getLocalBounds().width + t.getLocalBounds().left; } // drawn width
inline void put(sf::RenderWindow& w, const sf::Font& f, const std::string& s, float x, float cy, unsigned size, sf::Color c, int align = A_LEFT) { // text whose capital letters are centred on cy; x is the left, right or middle edge
sf::Text t = mk(f, s, size, c); sf::Text ref = mk(f, "H", size, c); sf::FloatRect rb = ref.getLocalBounds(), b = t.getLocalBounds();
float px = x - b.left; if (align == A_RIGHT) px = x - (b.left + b.width); else if (align == A_CENTRE) px = x - b.width / 2.f - b.left;
t.setPosition(std::floor(px), std::floor(cy - (rb.top + rb.height / 2.f))); w.draw(t);
}
inline void rect(sf::RenderWindow& w, float x, float y, float wd, float h, sf::Color c) { sf::RectangleShape r(sf::Vector2f(wd, h)); r.setPosition(x, y); r.setFillColor(c); w.draw(r); } // flat box
inline void rule(sf::RenderWindow& w, float x, float y, float wd, sf::Color c) { rect(w, x, y, wd, 1.f, c); } // 1px horizontal line
inline void heading(sf::RenderWindow& w, const App& app, float x, float y, float wd, const std::string& s) { // small uppercase mono label with a thin rule under it
put(w, app.mono, upperCase(s), x, y + 8.f, Theme::SIZE_SMALL - 1, Theme::Label); rule(w, x, y + 22.f, wd, Theme::PanelBorder);
}
inline void panel(sf::RenderWindow& w, float x, float y, float wd, float h) { drawPanelFrame(w, sf::FloatRect(x, y, wd, h), Theme::Label); } // framed panel with corner brackets
inline void style(Button& b, const sf::Font& f, const std::string& s, float x, float y, float wd, float h, int st, unsigned size) { // display-font button in the given style
b.init(f, s, x, y, wd, h, size); b.style = st;
}
inline void initBack(App& app, Button& b) { style(b, app.displaySemi, "Back", (float)Theme::WIN_W - 24.f - 108.f, 12.f, 108.f, 36.f, BS_SECONDARY, 20); } // BACK outlined, top right
inline void head(sf::RenderWindow& w, const App& app, const std::string& title, Button* back) { // top bar: title left, user name, Back at the right edge
sf::RectangleShape bar(sf::Vector2f((float)Theme::WIN_W - 2.f, (float)Theme::TOP_H - 2.f)); bar.setPosition(1.f, 1.f); bar.setFillColor(Theme::TopBarFill);
bar.setOutlineThickness(1.f); bar.setOutlineColor(Theme::PanelBorder); w.draw(bar);
put(w, app.display, upperCase(title), 24.f, (float)Theme::TOP_H / 2.f, 27, Theme::Text);
float right = (float)Theme::WIN_W - 24.f; if (back != NULL) right = back->box.getPosition().x - 20.f; // the user name sits left of Back
put(w, app.font, "USER: " + upperCase(app.user.name), right, (float)Theme::TOP_H / 2.f, Theme::SIZE_BODY, Theme::TextDim, A_RIGHT);
if (back != NULL) back->draw(w);
}
}
