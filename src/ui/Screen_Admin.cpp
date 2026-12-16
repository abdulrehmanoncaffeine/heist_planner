// Screen_Admin.cpp: the Admin screen (Game Master); user table with role, ban and delete, level index editing, leaderboard reset and statistics
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/Theme.h"
#include "ds/Sorting.h"
#include "core/Level.h"
#include <string>

static const int ADM_MAX_USERS = 200;       // most users read from the user file
static const int ADM_PAGE = 10;             // user rows per page
static const int ADM_MAX_LEVELS = 32;       // most index entries kept when the index is rewritten
static const int ADM_SHOW_LEVELS = 6;       // level rows drawn on screen
static const float ADM_CONFIRM_TIME = 3.f;  // seconds a Confirm button stays armed
static const float ADM_X = 40.f;            // left edge of the tables
static const float ADM_ROW_Y = 132.f;       // first user row
static const float ADM_ROW_H = 26.f;        // user row height
static const float ADM_LVL_Y = 548.f;       // first level row
static const float ADM_LVL_H = 28.f;        // level row height
static const char* ADM_INDEX = "data/levels/index.txt"; // level index, relative to the project root

enum PendKind { PEND_NONE, PEND_USER, PEND_BOARD }; // which destructive button is armed

static const char* roleName(Role r) { // names shown for the three roles
if (r == ROLE_ADMIN) return "Game Master";
if (r == ROLE_CHIEF) return "Security Chief";
return "Mastermind";
}

static void setLabel(Button& b, const std::string& s) { // small label centred in its button
b.label.setString(s); b.label.setCharacterSize(Theme::SIZE_SMALL);
sf::FloatRect lb = b.label.getLocalBounds(); sf::Vector2f p = b.box.getPosition(); sf::Vector2f sz = b.box.getSize();
b.label.setPosition(p.x + (sz.x - lb.width) / 2.f - lb.left, p.y + (sz.y - (float)Theme::SIZE_SMALL) / 2.f - 2.f); // optical centre
}

class AdminScreen : public Screen {
public:
AdminScreen(App& a) : app(a) {
probe = new Level(); // scratch level used to check a file before it is added
float x = ADM_X;
for (int i = 0; i < ADM_PAGE; i++) {
float y = ADM_ROW_Y + (float)i * ADM_ROW_H + 1.f;
roleBtn[i].init(app.font, "", x + 470.f, y, 120.f, ADM_ROW_H - 2.f);
banBtn[i].init(app.font, "", x + 598.f, y, 80.f, ADM_ROW_H - 2.f);
delBtn[i].init(app.font, "", x + 686.f, y, 80.f, ADM_ROW_H - 2.f);
}
prevBtn.init(app.font, "Previous", x, 396.f, 90.f, 26.f); nextBtn.init(app.font, "Next", x + 98.f, 396.f, 70.f, 26.f);
setLabel(prevBtn, "Previous"); setLabel(nextBtn, "Next");
fileBox.init(app.font, x + 130.f, 484.f, 320.f); fileBox.maxLen = 40;
addBtn.init(app.font, "Add", x + 460.f, 484.f, 80.f, 36.f);
for (int i = 0; i < ADM_SHOW_LEVELS; i++) {
float y = ADM_LVL_Y + (float)i * ADM_LVL_H + 1.f;
rmBtn[i].init(app.font, "", x + 470.f, y, 90.f, ADM_LVL_H - 2.f);
resetBtn[i].init(app.font, "", x + 568.f, y, 170.f, ADM_LVL_H - 2.f);
}
backBtn.init(app.font, "Back", (float)Theme::PANEL_X, 596.f, 340.f, 40.f);
}
~AdminScreen() { delete probe; }
void onEnter() override {
page = 0; pend = PEND_NONE; pendLeft = 0.f; userMsg = ""; levelMsg = ""; fileBox.value = ""; fileBox.focus = false;
refreshUsers(); refreshLevels();
}
void handle(const sf::Event& e) override {
fileBox.handle(e);
if (backBtn.clicked(e)) { app.back(); return; }
if (prevBtn.clicked(e) && page > 0) { page--; cancelPend(); syncRows(); return; }
if (nextBtn.clicked(e) && (page + 1) * ADM_PAGE < nUsers) { page++; cancelPend(); syncRows(); return; }
for (int i = 0; i < ADM_PAGE; i++) {
int k = page * ADM_PAGE + i; bool rc = roleBtn[i].clicked(e), bc = banBtn[i].clicked(e), dc = delBtn[i].clicked(e); // update hover for all three
if (k >= nUsers) continue;
if (rc) { changeRole(users[k]); return; }
if (bc) { toggleBan(users[k]); return; }
if (dc) { deleteUser(users[k]); return; }
}
bool addClick = addBtn.clicked(e);
if (addClick || (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Return && fileBox.focus)) { addLevel(); return; }
for (int i = 0; i < ADM_SHOW_LEVELS; i++) {
bool rc = rmBtn[i].clicked(e), bc = resetBtn[i].clicked(e);
if (i >= nLevels) continue;
if (rc) { removeLevel(i); return; }
if (bc) { resetBoard(i); return; }
}
}
void update(float dt) override {
if (pend != PEND_NONE) { pendLeft -= dt; if (pendLeft <= 0.f) { cancelPend(); syncRows(); } } // Confirm runs out after 3 seconds
}
void draw(sf::RenderWindow& w) override {
drawTopBar(w, app, "Admin", "");
drawUsers(w); drawLevels(w); drawStats(w);
backBtn.draw(w);
}
private:
App& app; Level* probe; // probe is only used by addLevel
User users[ADM_MAX_USERS]; int nUsers = 0, page = 0; // users sorted by name
LevelEntry entries[ADM_MAX_LEVELS]; int nLevels = 0; // the whole index, only the first rows are drawn
Button roleBtn[ADM_PAGE], banBtn[ADM_PAGE], delBtn[ADM_PAGE], prevBtn, nextBtn, addBtn, rmBtn[ADM_SHOW_LEVELS], resetBtn[ADM_SHOW_LEVELS], backBtn;
TextBox fileBox;
PendKind pend = PEND_NONE; std::string pendName; float pendLeft = 0.f; // the armed destructive button: kind, user name or level title, seconds left
std::string userMsg, levelMsg; bool userErr = false, levelErr = false;
void say(std::string& slot, bool& isErr, const std::string& s, bool err) { slot = s; isErr = err; } // set a message line
void cancelPend() { pend = PEND_NONE; pendName = ""; pendLeft = 0.f; }
void arm(PendKind k, const std::string& name) { pend = k; pendName = name; pendLeft = ADM_CONFIRM_TIME; }
bool isArmed(PendKind k, const std::string& name) const { return pend == k && pendName == name; }
void refreshUsers() { // read the users again and sort them by name so rows stay put
nUsers = app.auth.listUsers(users, ADM_MAX_USERS);
mergeSort(users, nUsers, [](const User& a, const User& b) { return a.name < b.name; });
int pages = (nUsers + ADM_PAGE - 1) / ADM_PAGE; if (pages < 1) pages = 1;
if (page >= pages) page = pages - 1; // a delete can empty the last page
syncRows();
}
void refreshLevels() { nLevels = readLevelIndex(ADM_INDEX, entries, ADM_MAX_LEVELS); syncRows(); }
void syncRows() { // button labels and enabled flags for the rows on screen
for (int i = 0; i < ADM_PAGE; i++) {
int k = page * ADM_PAGE + i;
if (k < nUsers) {
bool self = users[k].name == app.user.name;
setLabel(roleBtn[i], "Change role"); roleBtn[i].enabled = !self;
if (users[k].banned) setLabel(banBtn[i], "Unban"); else setLabel(banBtn[i], "Ban");
banBtn[i].enabled = !self;
if (isArmed(PEND_USER, users[k].name)) setLabel(delBtn[i], "Confirm"); else setLabel(delBtn[i], "Delete");
delBtn[i].enabled = !self;
}
}
for (int i = 0; i < ADM_SHOW_LEVELS; i++) {
if (i < nLevels) {
setLabel(rmBtn[i], "Remove"); rmBtn[i].enabled = nLevels > 1; // the last level stays
if (isArmed(PEND_BOARD, entries[i].title)) setLabel(resetBtn[i], "Confirm"); else setLabel(resetBtn[i], "Reset leaderboard");
}
}
}
void saveUsers(const std::string& okText) { // after any change: write the file and show what happened
if (!app.auth.save()) { say(userMsg, userErr, "The user file could not be saved.", true); return; }
say(userMsg, userErr, okText, false);
}
void changeRole(const User& u) {
cancelPend(); Role next = ROLE_MASTERMIND;
if (u.role == ROLE_MASTERMIND) next = ROLE_CHIEF;
else if (u.role == ROLE_CHIEF) next = ROLE_ADMIN;
if (!app.auth.setRole(u.name, next)) { say(userMsg, userErr, "That change is not allowed.", true); return; }
saveUsers(u.name + " is now " + roleName(next) + "."); refreshUsers();
}
void toggleBan(const User& u) {
cancelPend(); bool on = !u.banned;
if (!app.auth.ban(u.name, on)) { say(userMsg, userErr, "That change is not allowed.", true); return; }
if (on) saveUsers(u.name + " is banned."); else saveUsers(u.name + " can log in again.");
refreshUsers();
}
void deleteUser(const User& u) {
if (!isArmed(PEND_USER, u.name)) { arm(PEND_USER, u.name); syncRows(); return; } // first click only arms the button
std::string name = u.name; cancelPend();
if (!app.auth.removeUser(name)) { say(userMsg, userErr, "That change is not allowed.", true); syncRows(); return; }
saveUsers(name + " was deleted."); refreshUsers();
}
bool fileNameOk(const std::string& f) const { // plain file name inside data/levels, no folders
if (f.empty()) return false;
for (size_t i = 0; i < f.size(); i++) if (f[i] == '/' || f[i] == '\\' || f[i] == ' ') return false;
if (f.find("..") != std::string::npos) return false;
return true;
}
void addLevel() {
cancelPend(); syncRows(); std::string f = fileBox.value;
if (f.empty()) { say(levelMsg, levelErr, "Type the level file name first.", true); return; }
if (!fileNameOk(f)) { say(levelMsg, levelErr, "Use a plain file name from the levels folder.", true); return; }
if (nLevels >= ADM_MAX_LEVELS) { say(levelMsg, levelErr, "The level list is full.", true); return; }
for (int i = 0; i < nLevels; i++) if (entries[i].file == f) { say(levelMsg, levelErr, "That level is already in the list.", true); return; }
std::string err; clearLevel(*probe);
if (!loadLevel(("data/levels/" + f).c_str(), *probe, err)) { say(levelMsg, levelErr, err, true); return; } // the loader's own message
for (int i = 0; i < nLevels; i++) if (entries[i].title == probe->title) { say(levelMsg, levelErr, "A level with that title is already in the list.", true); return; }
entries[nLevels].file = f; entries[nLevels].title = probe->title;
if (!writeLevelIndex(ADM_INDEX, entries, nLevels + 1)) { say(levelMsg, levelErr, "The level list could not be saved.", true); return; }
fileBox.value = ""; say(levelMsg, levelErr, displayName(probe->title) + " was added.", false); clearLevel(*probe); refreshLevels();
}
void removeLevel(int i) {
cancelPend(); syncRows();
if (nLevels <= 1) { say(levelMsg, levelErr, "The last level cannot be removed.", true); return; }
std::string title = entries[i].title;
for (int j = i; j + 1 < nLevels; j++) entries[j] = entries[j + 1]; // close the gap; the level file itself stays on disk
if (!writeLevelIndex(ADM_INDEX, entries, nLevels - 1)) { say(levelMsg, levelErr, "The level list could not be saved.", true); refreshLevels(); return; }
say(levelMsg, levelErr, displayName(title) + " was removed from the list.", false); refreshLevels();
}
void resetBoard(int i) {
if (!isArmed(PEND_BOARD, entries[i].title)) { arm(PEND_BOARD, entries[i].title); syncRows(); return; } // first click only arms the button
std::string title = entries[i].title; cancelPend(); app.board.reset(title);
say(levelMsg, levelErr, "Leaderboard of " + displayName(title) + " was reset.", false); syncRows();
}
void drawUsers(sf::RenderWindow& w) {
drawText(w, app.bold, "Users", ADM_X, 70.f, Theme::SIZE_TITLE, Theme::Text);
drawText(w, app.font, "Name", ADM_X + 4.f, 106.f, Theme::SIZE_SMALL, Theme::TextDim);
drawText(w, app.font, "Role", ADM_X + 230.f, 106.f, Theme::SIZE_SMALL, Theme::TextDim);
drawText(w, app.font, "Status", ADM_X + 370.f, 106.f, Theme::SIZE_SMALL, Theme::TextDim);
sf::RectangleShape rule(sf::Vector2f(780.f, 1.f)); rule.setPosition(ADM_X, ADM_ROW_Y - 3.f); rule.setFillColor(Theme::BoxOutline); w.draw(rule);
for (int i = 0; i < ADM_PAGE; i++) {
int k = page * ADM_PAGE + i; if (k >= nUsers) break;
float y = ADM_ROW_Y + (float)i * ADM_ROW_H; const User& u = users[k];
if (u.name == app.user.name) { // the signed-in admin's own row
sf::RectangleShape bg(sf::Vector2f(780.f, ADM_ROW_H)); bg.setPosition(ADM_X, y); bg.setFillColor(Theme::Panel); w.draw(bg);
sf::RectangleShape bar(sf::Vector2f(3.f, ADM_ROW_H)); bar.setPosition(ADM_X, y); bar.setFillColor(Theme::StartOutline); w.draw(bar);
}
sf::Color nameCol = Theme::Text; if (u.banned) nameCol = Theme::TextDim; // banned users are greyed
drawText(w, app.font, u.name, ADM_X + 4.f, y + 3.f, Theme::SIZE_BODY, nameCol);
drawText(w, app.font, roleName(u.role), ADM_X + 230.f, y + 3.f, Theme::SIZE_BODY, nameCol);
if (u.banned) drawText(w, app.font, "Banned", ADM_X + 370.f, y + 3.f, Theme::SIZE_BODY, Theme::Guard);
else drawText(w, app.font, "Active", ADM_X + 370.f, y + 3.f, Theme::SIZE_BODY, Theme::Text);
roleBtn[i].draw(w); banBtn[i].draw(w); delBtn[i].draw(w);
}
if (nUsers > ADM_PAGE) { // paging only when there is more than one page
prevBtn.enabled = page > 0; nextBtn.enabled = (page + 1) * ADM_PAGE < nUsers;
prevBtn.draw(w); nextBtn.draw(w);
int pages = (nUsers + ADM_PAGE - 1) / ADM_PAGE;
drawText(w, app.font, "Page " + std::to_string(page + 1) + " of " + std::to_string(pages), ADM_X + 180.f, 398.f, Theme::SIZE_SMALL, Theme::TextDim);
}
if (nUsers > ADM_PAGE) drawMsg(w, userMsg, userErr, ADM_X + 330.f, 396.f); // beside the paging row
else drawMsg(w, userMsg, userErr, ADM_X, 396.f);
}
void drawMsg(sf::RenderWindow& w, const std::string& s, bool err, float x, float y) { // one status line, red for errors
if (s.empty()) return;
if (err) drawText(w, app.font, s, x, y, Theme::SIZE_BODY, Theme::Guard); else drawText(w, app.font, s, x, y, Theme::SIZE_BODY, Theme::TextDim);
}
void drawLevels(sf::RenderWindow& w) {
drawText(w, app.bold, "Levels", ADM_X, 450.f, Theme::SIZE_TITLE, Theme::Text);
drawText(w, app.font, "Add level file", ADM_X, 492.f, Theme::SIZE_BODY, Theme::TextDim);
fileBox.draw(w); addBtn.draw(w);
drawMsg(w, levelMsg, levelErr, ADM_X, 524.f);
int shown = nLevels; if (shown > ADM_SHOW_LEVELS) shown = ADM_SHOW_LEVELS;
for (int i = 0; i < shown; i++) {
float y = ADM_LVL_Y + (float)i * ADM_LVL_H;
drawText(w, app.font, displayName(entries[i].title), ADM_X + 4.f, y + 4.f, Theme::SIZE_BODY, Theme::Text);
drawText(w, app.font, entries[i].file, ADM_X + 290.f, y + 7.f, Theme::SIZE_SMALL, Theme::TextDim);
rmBtn[i].draw(w); resetBtn[i].draw(w);
}
}
void drawStats(sf::RenderWindow& w) {
float x = (float)Theme::PANEL_X;
drawText(w, app.bold, "Statistics", x, 70.f, Theme::SIZE_TITLE, Theme::Text);
drawText(w, app.font, "Users: " + std::to_string(nUsers), x, 112.f, Theme::SIZE_BODY, Theme::Text);
int shown = nLevels; if (shown > ADM_SHOW_LEVELS) shown = ADM_SHOW_LEVELS;
for (int i = 0; i < shown; i++) {
float y = 150.f + (float)i * 52.f; int best = 0; std::string bestText = "none yet";
if (app.board.bestScore(entries[i].title, best)) bestText = std::to_string(best);
drawText(w, app.font, displayName(entries[i].title), x, y, Theme::SIZE_BODY, Theme::Text);
drawText(w, app.font, "Runs: " + std::to_string(app.board.runCount(entries[i].title)) + "    Best score: " + bestText, x, y + 24.f, Theme::SIZE_SMALL, Theme::TextDim);
}
}
};

Screen* makeAdminScreen(App& app) { return new AdminScreen(app); }
