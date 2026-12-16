// main.cpp: opens the window and runs the loop that feeds the current screen
#include <SFML/Graphics.hpp>
#include "ui/App.h"
#include "ui/Theme.h"
#include <filesystem>
static void findProjectRoot() { // IDEs start the game inside the build folder; walk up until assets/ and data/ are found
namespace fs = std::filesystem; fs::path p = fs::current_path();
for (int i = 0; i < 4; i++) { if (fs::exists(p / "assets" / "font.ttf") && fs::exists(p / "data" / "levels")) { fs::current_path(p); return; } if (!p.has_parent_path() || p.parent_path() == p) return; p = p.parent_path(); }
}
int main() {
findProjectRoot(); // paths in the code are relative to the project root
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
