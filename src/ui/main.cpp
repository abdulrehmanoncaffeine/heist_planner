// main.cpp: opens the window and runs the loop that feeds the current screen
#include <SFML/Graphics.hpp>
#include "ui/App.h"
#include "ui/Theme.h"
int main() {
sf::ContextSettings cs; cs.antialiasingLevel = 4; // smoother circles and lines
sf::RenderWindow win(sf::VideoMode(Theme::WIN_W, Theme::WIN_H), "Heist Planner", sf::Style::Default, cs);
win.setFramerateLimit(60);
static App app; // static: App holds a Level and a Simulation, too big for the stack
if (!app.loadFonts()) return 1; // all six fonts must load
app.init();
sf::Clock clock;
while (win.isOpen()) {
sf::Event ev;
Screen* s = app.screens[app.current]; // may be NULL until a screen is registered
while (win.pollEvent(ev)) {
if (ev.type == sf::Event::Closed) win.close();
if (ev.type == sf::Event::KeyPressed && ev.key.code == sf::Keyboard::F12) app.screenshot(win);
s = app.screens[app.current]; // a click may have changed screens
if (s != NULL) s->handle(ev);
}
s = app.screens[app.current];
float dt = clock.restart().asSeconds();
if (s != NULL) s->update(dt);
win.clear(Theme::Bg);
if (s != NULL) s->draw(win);
win.display();
}
return 0;
}
