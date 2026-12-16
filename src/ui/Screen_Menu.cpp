// Screen_Menu.cpp: the main menu after login; Play, Leaderboard, Benchmark, role-only buttons and Log out
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include <string>

const int MENU_X = 80, MENU_Y = 120; // top-left of the button column
const float BTN_W = 320.f, BTN_H = 44.f, BTN_GAP = 12.f; // button size and gap between buttons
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
        names[B_CHIEF] = "Security Chief"; names[B_ADMIN] = "Admin"; names[B_LOGOUT] = "Log out";
        layout();
    }
    void onEnter() override { layout(); } // role may have changed at login
    void handle(const sf::Event& e) override {
        layout();
        for (int i = 0; i < B_COUNT; i++) if (shown(i) && btn[i].clicked(e)) act(i); // hidden buttons do nothing
    }
    void update(float dt) override { (void)dt; } // the menu has no animation
    void draw(sf::RenderWindow& w) override {
        drawTopBar(w, app, "Heist Planner", roleName(app.user.role));
        for (int i = 0; i < B_COUNT; i++) if (shown(i)) btn[i].draw(w);
        drawText(w, app.font, "Signed in as " + app.user.name + " (" + roleName(app.user.role) + ")", (float)MENU_X + BTN_W + 24.f, (float)MENU_Y + 12.f, Theme::SIZE_BODY, Theme::TextDim);
    }
private:
    App& app;
    Button btn[B_COUNT]; std::string names[B_COUNT];
    bool shown(int i) const { // role-only buttons
        if (i == B_CHIEF) return app.user.role == ROLE_CHIEF || app.user.role == ROLE_ADMIN;
        if (i == B_ADMIN) return app.user.role == ROLE_ADMIN;
        return true;
    }
    void layout() { // stack the visible buttons from the top, so hidden ones leave no gap
        int slot = 0;
        for (int i = 0; i < B_COUNT; i++) {
            if (!shown(i)) continue;
            btn[i].init(app.font, names[i], (float)MENU_X, (float)MENU_Y + (float)slot * (BTN_H + BTN_GAP), BTN_W, BTN_H);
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
