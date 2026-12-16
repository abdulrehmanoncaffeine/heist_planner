// Screen_Menu.cpp: the main menu after login; Play, Leaderboard, Benchmark, role-only buttons and Log out
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include <string>
#include <cmath>

const float MENU_PW = 257.f; // panel width
const float MENU_BW = 218.f, MENU_BH = 38.f, MENU_GAP = 9.f; // button size and gap between buttons
const float MENU_HEAD = 61.f; // height of the "Main menu" header row
enum MenuButton { B_PLAY, B_BOARD, B_BENCH, B_CHIEF, B_ADMIN, B_LOGOUT, B_COUNT }; // column order

static std::string roleName(Role r) { // the name shown to the player for a role
    if (r == ROLE_ADMIN) return "Game Master"; // admin is the game master
    if (r == ROLE_CHIEF) return "Security Chief";
    return "Mastermind";
}

class MenuScreen : public Screen {
public:
    MenuScreen(App& a) : app(a) {
        names[B_PLAY] = "Play"; names[B_BOARD] = "Leaderboard"; names[B_BENCH] = "Benchmark";
        names[B_CHIEF] = "Security Chief"; names[B_ADMIN] = "Admin Panel"; names[B_LOGOUT] = "Log out";
        layout();
    }
    void onEnter() override { layout(); } // role may have changed at login
    void handle(const sf::Event& e) override {
        layout();
        for (int i = 0; i < B_COUNT; i++) if (shown(i) && btn[i].clicked(e)) act(i); // hidden buttons do nothing
    }
    void update(float dt) override { (void)dt; } // the menu has no animation
    void draw(sf::RenderWindow& w) override {
        drawBackdrop(w, app, BD_RADAR);
        drawTopBar(w, app, "Heist Planner", "");
        drawPanelFrame(w, sf::FloatRect(px, py, MENU_PW, ph), Theme::Label);
        sf::Text t(upperCase("Main menu"), app.display, 32); t.setFillColor(Theme::Text); sf::FloatRect b = t.getLocalBounds(); // panel heading
        t.setPosition(std::floor(px + MENU_PW / 2.f - b.width / 2.f - b.left), std::floor(py + MENU_HEAD / 2.f - b.height / 2.f - b.top)); w.draw(t);
        sf::RectangleShape div(sf::Vector2f(MENU_PW - 2.f, 1.f)); div.setPosition(px + 1.f, py + MENU_HEAD - 1.f); div.setFillColor(Theme::PanelBorder); w.draw(div); // line under the heading
        for (int i = 0; i < B_COUNT; i++) if (shown(i)) btn[i].draw(w);
        sf::Vector2f bp = btn[B_PLAY].box.getPosition(); sf::Color bc(255, 160, 195); // small corner marks inside the Play button
        for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
            float x = bp.x + 4.f, y = bp.y + 4.f, sx = 6.f, sy = 6.f; // arms point into the button
            if (i == 1) { x = bp.x + MENU_BW - 4.f; sx = -6.f; }
            if (j == 1) { y = bp.y + MENU_BH - 4.f; sy = -6.f; }
            sf::Vertex l[4] = { sf::Vertex(sf::Vector2f(x, y), bc), sf::Vertex(sf::Vector2f(x + sx, y), bc), sf::Vertex(sf::Vector2f(x, y), bc), sf::Vertex(sf::Vector2f(x, y + sy), bc) }; w.draw(l, 4, sf::Lines);
        }
        sf::Text r(upperCase("Signed in as " + roleName(app.user.role)), app.mono, Theme::SIZE_SMALL); r.setFillColor(Theme::Label); sf::FloatRect rb = r.getLocalBounds(); // role under the panel
        r.setPosition(std::floor(640.f - rb.width / 2.f - rb.left), std::floor(py + ph + 16.f)); w.draw(r);
    }
private:
    App& app; float px = 511.f, py = 170.f, ph = 380.f; // panel rectangle, recomputed by layout
    Button btn[B_COUNT]; std::string names[B_COUNT];
    bool shown(int i) const { // role-only buttons
        if (i == B_CHIEF) return app.user.role == ROLE_CHIEF || app.user.role == ROLE_ADMIN;
        if (i == B_ADMIN) return app.user.role == ROLE_ADMIN;
        return true;
    }
    void layout() { // stack the visible buttons from the top, so hidden ones leave no gap; the panel is centred on the window
        int n = 0;
        for (int i = 0; i < B_COUNT; i++) if (shown(i)) n++;
        ph = MENU_HEAD + 22.f + (float)n * MENU_BH + (float)(n - 1) * MENU_GAP + 22.f;
        px = std::floor(640.f - MENU_PW / 2.f); py = std::floor(360.f - ph / 2.f);
        int slot = 0;
        for (int i = 0; i < B_COUNT; i++) {
            if (!shown(i)) continue;
            bool hot = btn[i].hot;
            btn[i].init(app.displaySemi, names[i], px + (MENU_PW - MENU_BW) / 2.f, py + MENU_HEAD + 22.f + (float)slot * (MENU_BH + MENU_GAP), MENU_BW, MENU_BH, 22);
            btn[i].hot = hot; // layout runs on every event; keep the hover state
            if (i == B_PLAY) btn[i].style = BS_PRIMARY; // Play is the main action
            slot++;
        }
    }
    void act(int i) {
        if (i == B_PLAY) app.go(SC_LEVELS);
        else if (i == B_BOARD) app.go(SC_BOARD);
        else if (i == B_BENCH) app.go(SC_BENCH);
        else if (i == B_CHIEF) app.go(SC_CHIEF);
        else if (i == B_ADMIN) app.go(SC_ADMIN);
        else { app.user = User(); app.jump(SC_LOGIN); } // log out: forget the user and start again at Login
    }
};

Screen* makeMenuScreen(App& app) { return new MenuScreen(app); }
