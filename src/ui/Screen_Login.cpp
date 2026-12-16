// Screen_Login.cpp: the Login screen; log in, register or recover a password, with a 10 second lock after 3 wrong log-ins
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include <string>
#include <cmath>
const float PANEL_W_ = 436.f; // width of the framed panel
const float PANEL_X_ = 422.f; // left edge of the panel (window is 1280 wide)
const float FORM_W = 350.f; // width of the form column inside the panel
const float FORM_X = 465.f; // left edge of the form column
const float BOX_H = 40.f; // text box height
const float LOCK_SECS = 10.f; // seconds the form stays locked
const int MAX_TRIES = 3; // wrong log-ins before the lock
enum LoginMode { M_LOGIN, M_REGISTER, M_RECOVER };
class LoginScreen : public Screen {
public:
LoginScreen(App& a) : app(a) {
float tw = FORM_W / 3.f;
const char* names[3] = { "Log in", "Register", "Recover" };
for (int i = 0; i < 3; i++) { tabBtn[i].init(app.bold, names[i], FORM_X + (float)i * tw, 0.f, tw, 36.f, 17); tabBtn[i].style = BS_TAB; }
const char* rn[2] = { "Mastermind", "Security Chief" };
for (int i = 0; i < 2; i++) roleBtn[i].init(app.displaySemi, rn[i], FORM_X + (float)i * (FORM_W / 2.f + 3.f), 0.f, FORM_W / 2.f - 3.f, 38.f, 21);
for (int i = 0; i < 4; i++) { boxes[i].init(app.font, FORM_X, 0.f, FORM_W); boxes[i].box.setSize(sf::Vector2f(FORM_W, BOX_H)); boxes[i].maxLen = 16; }
boxes[B_USER].label = "Username"; boxes[B_PASS].label = "Password"; boxes[B_REC].label = "Recovery word"; boxes[B_NEW].label = "New password";
boxes[B_PASS].password = true; boxes[B_NEW].password = true;
submitBtn.init(app.displaySemi, "Log in", FORM_X, 0.f, FORM_W, 42.f, 23); submitBtn.style = BS_PRIMARY;
setMode(M_LOGIN);
}
void onEnter() override { // password boxes and messages are cleared every time the screen opens
boxes[B_PASS].value = ""; boxes[B_NEW].value = ""; err = ""; ok = "";
}
void handle(const sf::Event& e) override {
if (lockLeft > 0.f) return; // locked: inputs are ignored
for (int i = 0; i < 3; i++) if (tabBtn[i].clicked(e)) { setMode(i); return; }
if (mode == M_REGISTER) for (int i = 0; i < 2; i++) if (roleBtn[i].clicked(e)) role = i;
for (int i = 0; i < nActive; i++) boxes[active[i]].handle(e);
if (submitBtn.clicked(e)) { submit(); return; }
if (e.type == sf::Event::KeyPressed) {
if (e.key.code == sf::Keyboard::Return) submit();
else if (e.key.code == sf::Keyboard::Tab) nextFocus();
}
}
void update(float dt) override {
if (lockLeft > 0.f) { lockLeft -= dt; if (lockLeft <= 0.f) { lockLeft = 0.f; tries = 0; err = ""; } } // unlock when the time is up
}
void draw(sf::RenderWindow& w) override {
drawBackdrop(w, app, BD_VAULT);
drawPanelFrame(w, sf::FloatRect(PANEL_X_, panelY, PANEL_W_, panelH), Theme::Accent, true);
sf::Text t(upperCase("Heist Planner"), app.display, 46); t.setFillColor(sf::Color(255, 232, 244)); sf::FloatRect tb = t.getLocalBounds(); // title, display font
t.setPosition(std::floor(640.f - tb.width / 2.f - tb.left), std::floor(panelY + 62.f - tb.height / 2.f - tb.top)); w.draw(t);
for (int i = 0; i < 3; i++) { tabBtn[i].selected = (i == mode); tabBtn[i].draw(w); }
sf::RectangleShape div(sf::Vector2f(FORM_W, 1.f)); div.setPosition(FORM_X, panelY + 139.f); div.setFillColor(Theme::PanelBorder); w.draw(div); // divider under the tabs
sf::RectangleShape under(sf::Vector2f(FORM_W / 3.f, 3.f)); under.setPosition(FORM_X + (float)mode * FORM_W / 3.f, panelY + 137.f); under.setFillColor(Theme::Accent); w.draw(under); // active tab underline sits on the divider
for (int i = 0; i < nActive; i++) boxes[active[i]].draw(w);
if (mode == M_REGISTER) {
sf::Text l(upperCase("Role"), app.font, Theme::SIZE_SMALL); l.setFillColor(Theme::Label); l.setPosition(FORM_X, roleY - 21.f); w.draw(l);
for (int i = 0; i < 2; i++) { roleBtn[i].selected = (i == role); roleBtn[i].draw(w); }
}
submitBtn.enabled = (lockLeft <= 0.f); submitBtn.draw(w);
std::string msg = err; sf::Color col = Theme::Guard; // errors red
if (lockLeft > 0.f) msg = "Too many attempts. Try again in " + std::to_string((int)(lockLeft + 0.999f)) + " s.";
else if (!ok.empty()) { msg = ok; col = Theme::Cyan; } // success in cyan
sf::Text m(msg, app.font, Theme::SIZE_BODY); m.setFillColor(col);
while (m.getCharacterSize() > 11 && m.getLocalBounds().width > FORM_W) m.setCharacterSize(m.getCharacterSize() - 1); // long messages shrink to fit
m.setPosition(FORM_X, std::floor(submitBtn.box.getPosition().y + 42.f + 12.f)); w.draw(m);
}
private:
enum { B_USER, B_PASS, B_REC, B_NEW };
App& app; int mode = M_LOGIN, role = 0, tries = 0; float lockLeft = 0.f; float roleY = 0.f; float panelY = 150.f, panelH = 420.f; // panel rectangle, recomputed per mode
Button tabBtn[3], roleBtn[2], submitBtn; TextBox boxes[4]; int active[4]; int nActive = 0; std::string err, ok;
void place(int b, float y) { boxes[b].box.setPosition(FORM_X, y); }
void setMode(int m) { // lay out the panel and boxes for this mode
mode = m; err = ""; ok = ""; nActive = 0;
if (m == M_LOGIN) { active[0] = B_USER; active[1] = B_PASS; nActive = 2; }
else if (m == M_REGISTER) { active[0] = B_USER; active[1] = B_PASS; nActive = 2; }
else { active[0] = B_USER; active[1] = B_REC; active[2] = B_NEW; nActive = 3; }
float step = 72.f; if (m == M_LOGIN) step = 84.f; // the short form gets more air
float y = 176.f; // relative to the panel top for now
for (int i = 0; i < nActive; i++) { place(active[i], y); y += step; }
if (m == M_REGISTER) { // role row sits between the password and the recovery word
roleY = y; for (int i = 0; i < 2; i++) roleBtn[i].box.setPosition(roleBtn[i].box.getPosition().x, y);
y += step; active[nActive++] = B_REC; place(B_REC, y); y += step;
}
float subY = y - step + BOX_H + 26.f; // submit button sits under the last row
panelH = subY + 42.f + 64.f; panelY = std::floor(360.f - panelH / 2.f); // centred on the window
for (int i = 0; i < nActive; i++) boxes[active[i]].box.setPosition(FORM_X, panelY + boxes[active[i]].box.getPosition().y);
if (m == M_REGISTER) { roleY += panelY; for (int i = 0; i < 2; i++) roleBtn[i].box.setPosition(roleBtn[i].box.getPosition().x, roleY); }
for (int i = 0; i < 3; i++) tabBtn[i].box.setPosition(tabBtn[i].box.getPosition().x, panelY + 104.f); // tabs follow the panel
for (int i = 0; i < 4; i++) boxes[i].focus = false;
boxes[active[0]].focus = true;
std::string s = "Log in"; if (m == M_REGISTER) s = "Register"; if (m == M_RECOVER) s = "Change password";
submitBtn.setText(s); submitBtn.box.setPosition(FORM_X, panelY + subY);
}
void nextFocus() { // Tab moves to the next box
int cur = -1; for (int i = 0; i < nActive; i++) if (boxes[active[i]].focus) cur = i;
for (int i = 0; i < 4; i++) boxes[i].focus = false;
boxes[active[(cur + 1) % nActive]].focus = true;
}
void submit() {
err = ""; ok = ""; std::string e;
const std::string& name = boxes[B_USER].value;
if (mode == M_LOGIN) {
User u;
if (app.auth.login(name, boxes[B_PASS].value, u, e)) {
app.user = u; boxes[B_USER].value = ""; boxes[B_PASS].value = ""; tries = 0; app.jump(SC_MENU); return;
}
err = e; tries++;
if (tries >= MAX_TRIES) { lockLeft = LOCK_SECS; boxes[B_PASS].value = ""; }
} else if (mode == M_REGISTER) {
Role r = ROLE_MASTERMIND; if (role == 1) r = ROLE_CHIEF;
if (app.auth.registerUser(name, boxes[B_PASS].value, r, boxes[B_REC].value, e)) {
boxes[B_PASS].value = ""; boxes[B_REC].value = ""; setMode(M_LOGIN); ok = "Account created. You can log in now."; // go back to the log-in form
} else err = e;
} else {
if (app.auth.recover(name, boxes[B_REC].value, boxes[B_NEW].value, e)) {
boxes[B_REC].value = ""; boxes[B_NEW].value = ""; setMode(M_LOGIN); ok = "Password changed. You can log in now.";
} else err = e;
}
}
};
Screen* makeLoginScreen(App& app) { return new LoginScreen(app); }
