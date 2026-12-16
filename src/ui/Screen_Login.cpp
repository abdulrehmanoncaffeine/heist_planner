// Screen_Login.cpp: the Login screen; log in, register or recover a password, with a 10 second lock after 3 wrong log-ins
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include <string>
const float FORM_W = 420.f; // width of the centred column
const float FORM_X = 430.f; // left edge of the column (window is 1280 wide)
const float LOCK_SECS = 10.f; // seconds the form stays locked
const int MAX_TRIES = 3; // wrong log-ins before the lock
enum LoginMode { M_LOGIN, M_REGISTER, M_RECOVER };
class LoginScreen : public Screen {
public:
LoginScreen(App& a) : app(a) {
float tw = (FORM_W - 12.f) / 3.f;
const char* names[3] = { "Log in", "Register", "Recover" };
for (int i = 0; i < 3; i++) { tabBtn[i].init(app.font, names[i], FORM_X + (float)i * (tw + 6.f), 150.f, tw, 36.f); centre(tabBtn[i]); }
const char* rn[2] = { "Mastermind", "Security Chief" };
for (int i = 0; i < 2; i++) roleBtn[i].init(app.font, rn[i], FORM_X + (float)i * (FORM_W / 2.f + 3.f), 0.f, FORM_W / 2.f - 3.f, 36.f);
for (int i = 0; i < 2; i++) centre(roleBtn[i]);
for (int i = 0; i < 4; i++) { boxes[i].init(app.font, FORM_X, 0.f, FORM_W); boxes[i].maxLen = 16; }
boxes[B_PASS].password = true; boxes[B_NEW].password = true;
submitBtn.init(app.font, "Log in", FORM_X, 0.f, FORM_W, 40.f); centre(submitBtn);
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
sf::Text t; t.setFont(app.bold); t.setCharacterSize(32); t.setFillColor(Theme::Text); t.setString("Heist Planner");
t.setPosition(640.f - t.getLocalBounds().width / 2.f, 50.f); w.draw(t);
t.setFont(app.font); t.setCharacterSize(Theme::SIZE_BODY); t.setFillColor(Theme::TextDim); t.setString("Plan the route, beat the guards, keep the loot.");
t.setPosition(640.f - t.getLocalBounds().width / 2.f, 98.f); w.draw(t);
for (int i = 0; i < 3; i++) drawSel(w, tabBtn[i], i == mode);
for (int i = 0; i < nActive; i++) { // label above each box
sf::Text l; l.setFont(app.font); l.setCharacterSize(Theme::SIZE_SMALL); l.setFillColor(Theme::TextDim); l.setString(labelOf(active[i]));
l.setPosition(FORM_X, boxes[active[i]].box.getPosition().y - 20.f); w.draw(l); boxes[active[i]].draw(w);
}
if (mode == M_REGISTER) {
sf::Text l; l.setFont(app.font); l.setCharacterSize(Theme::SIZE_SMALL); l.setFillColor(Theme::TextDim); l.setString("Role");
l.setPosition(FORM_X, roleY - 20.f); w.draw(l);
for (int i = 0; i < 2; i++) drawSel(w, roleBtn[i], i == role);
}
drawSel(w, submitBtn, false);
std::string msg = err; sf::Color col = Theme::Guard; // errors red
if (lockLeft > 0.f) msg = "Too many attempts. Try again in " + std::to_string((int)(lockLeft + 0.999f)) + " s.";
else if (!ok.empty()) { msg = ok; col = Theme::StartOutline; } // success green
t.setCharacterSize(Theme::SIZE_BODY); t.setFillColor(col); t.setString(msg);
t.setPosition(FORM_X, submitBtn.box.getPosition().y + 54.f); w.draw(t);
}
private:
enum { B_USER, B_PASS, B_REC, B_NEW };
App& app; int mode = M_LOGIN, role = 0, tries = 0; float lockLeft = 0.f; float roleY = 0.f;
Button tabBtn[3], roleBtn[2], submitBtn; TextBox boxes[4]; int active[4]; int nActive = 0; std::string err, ok;
void centre(Button& b) { // labels are centred in their button
sf::FloatRect r = b.label.getLocalBounds(); sf::Vector2f p = b.box.getPosition(); sf::Vector2f s = b.box.getSize();
b.label.setPosition(p.x + (s.x - r.width) / 2.f - r.left, p.y + (s.y - 20.f) / 2.f - 1.f);
}
void drawSel(sf::RenderWindow& w, Button& b, bool sel) { // a selected button uses the hover colour
bool h = b.hot; if (sel) b.hot = true; b.draw(w); b.hot = h;
}
const char* labelOf(int b) {
if (b == B_USER) return "Username";
if (b == B_PASS) return "Password";
if (b == B_REC) return "Recovery word";
return "New password";
}
void place(int b, float y) { boxes[b].box.setPosition(FORM_X, y); boxes[b].text.setPosition(FORM_X + 8.f, y + 6.f); }
void setMode(int m) { // lay out the boxes for this mode
mode = m; err = ""; ok = ""; nActive = 0; float y = 226.f; const float step = 70.f;
if (m == M_LOGIN) { active[0] = B_USER; active[1] = B_PASS; nActive = 2; }
else if (m == M_REGISTER) { active[0] = B_USER; active[1] = B_PASS; nActive = 2; }
else { active[0] = B_USER; active[1] = B_REC; active[2] = B_NEW; nActive = 3; }
for (int i = 0; i < nActive; i++) { place(active[i], y); y += step; }
if (m == M_REGISTER) { // role row sits between the password and the recovery word
roleY = y; for (int i = 0; i < 2; i++) { roleBtn[i].box.setPosition(roleBtn[i].box.getPosition().x, y); centre(roleBtn[i]); }
y += step; active[nActive++] = B_REC; place(B_REC, y); y += step;
}
for (int i = 0; i < 4; i++) boxes[i].focus = false;
boxes[active[0]].focus = true;
std::string s = "Log in"; if (m == M_REGISTER) s = "Register"; if (m == M_RECOVER) s = "Change password";
submitBtn.setText(s); submitBtn.box.setPosition(FORM_X, y + 2.f); centre(submitBtn);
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
