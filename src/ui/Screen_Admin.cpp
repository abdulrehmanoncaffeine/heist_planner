// Screen_Admin.cpp: the Admin screen (Game Master); user table with role, ban and delete, level index editing, leaderboard reset and statistics
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/Theme.h"
#include "ui/ScreenKit.h"
#include "ds/Sorting.h"
#include "core/Level.h"
#include <string>

static const int ADM_MAX_USERS = 200;       // most users read from the user file
static const int ADM_PAGE = 10;             // user rows per page
static const int ADM_MAX_LEVELS = 32;       // most index entries kept when the index is rewritten
static const int ADM_SHOW_LEVELS = 6;       // level rows drawn on screen
static const float ADM_CONFIRM_TIME = 3.f;  // seconds a Confirm button stays armed
static const float ADM_X = 56.f;            // left edge of the table content
static const float ADM_W = 808.f;           // width of the table content
static const float ADM_ROW_Y = 128.f;       // first user row
static const float ADM_ROW_H = 26.f;        // user row height
static const float ADM_LVL_Y = 538.f;       // first level row
static const float ADM_LVL_H = 26.f;        // level row height
static const char* ADM_INDEX = "data/levels/index.txt"; // level index, relative to the project root

enum PendKind { PEND_NONE, PEND_USER, PEND_BOARD }; // which destructive button is armed

static const char* roleName(Role r) { // names shown for the three roles
if (r == ROLE_ADMIN) return "Game Master";
if (r == ROLE_CHIEF) return "Security Chief";
return "Mastermind";
}

static void setLabel(Button& b, const std::string& s) { b.setText(s); } // the button draws it upper case, centred, in the display font

class AdminScreen : public Screen {
public:
AdminScreen(App& a) : app(a) {
probe = new Level(); // scratch level used to check a file before it is added
float x = ADM_X; const sf::Font& f = app.displaySemi;
for (int i = 0; i < ADM_PAGE; i++) {
float y = ADM_ROW_Y + (float)i * ADM_ROW_H + 2.f;
Kit::style(roleBtn[i], f, "", x + 470.f, y, 120.f, ADM_ROW_H - 4.f, BS_SECONDARY, 15);
Kit::style(banBtn[i], f, "", x + 598.f, y, 80.f, ADM_ROW_H - 4.f, BS_SECONDARY, 15);
Kit::style(delBtn[i], f, "", x + 686.f, y, 80.f, ADM_ROW_H - 4.f, BS_SECONDARY, 15);
}
Kit::style(prevBtn, f, "Previous", x, 392.f, 96.f, 26.f, BS_SECONDARY, 15); Kit::style(nextBtn, f, "Next", x + 104.f, 392.f, 76.f, 26.f, BS_SECONDARY, 15);
fileBox.init(app.mono, x + 150.f, 474.f, 320.f); fileBox.maxLen = 40; fileBox.text.setCharacterSize(15);
Kit::style(addBtn, f, "Add", x + 480.f, 474.f, 96.f, 36.f, BS_PRIMARY, 22); // the one pink action
for (int i = 0; i < ADM_SHOW_LEVELS; i++) {
float y = ADM_LVL_Y + (float)i * ADM_LVL_H + 2.f;
Kit::style(rmBtn[i], f, "", x + 470.f, y, 90.f, ADM_LVL_H - 4.f, BS_SECONDARY, 15);
Kit::style(resetBtn[i], f, "", x + 568.f, y, 170.f, ADM_LVL_H - 4.f, BS_SECONDARY, 15);
}
Kit::initBack(app, backBtn);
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
drawBackdrop(w, app, BD_GRID);
Kit::head(w, app, "Admin", &backBtn);
drawUsers(w); drawLevels(w); drawStats(w);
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
delBtn[i].selected = isArmed(PEND_USER, users[k].name); // an armed button gets the pink outline
if (delBtn[i].selected) setLabel(delBtn[i], "Confirm"); else setLabel(delBtn[i], "Delete");
delBtn[i].enabled = !self;
}
}
for (int i = 0; i < ADM_SHOW_LEVELS; i++) {
if (i < nLevels) {
setLabel(rmBtn[i], "Remove"); rmBtn[i].enabled = nLevels > 1; // the last level stays
resetBtn[i].selected = isArmed(PEND_BOARD, entries[i].title);
if (resetBtn[i].selected) setLabel(resetBtn[i], "Confirm"); else setLabel(resetBtn[i], "Reset leaderboard");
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
Kit::panel(w, 40.f, 72.f, 840.f, 352.f);
Kit::heading(w, app, ADM_X, 82.f, ADM_W, "Users");
const unsigned hs = Theme::SIZE_SMALL - 2;
Kit::put(w, app.mono, "NAME", ADM_X + 12.f, 119.f, hs, Theme::Label);
Kit::put(w, app.mono, "ROLE", ADM_X + 230.f, 119.f, hs, Theme::Label);
Kit::put(w, app.mono, "STATUS", ADM_X + 370.f, 119.f, hs, Theme::Label);
Kit::rule(w, ADM_X, ADM_ROW_Y - 2.f, ADM_W, Theme::PanelBorder);
for (int i = 0; i < ADM_PAGE; i++) {
int k = page * ADM_PAGE + i; if (k >= nUsers) break;
float y = ADM_ROW_Y + (float)i * ADM_ROW_H, cy = y + ADM_ROW_H / 2.f; const User& u = users[k];
if (u.name == app.user.name) { // the signed-in admin's own row
Kit::rect(w, ADM_X, y, ADM_W, ADM_ROW_H, Kit::RowTint); Kit::rect(w, ADM_X, y, 3.f, ADM_ROW_H, Theme::Accent);
}
sf::Color nameCol = Theme::Text; if (u.banned) nameCol = Theme::TextDim; // banned users are greyed
Kit::put(w, app.mono, u.name, ADM_X + 12.f, cy, 15, nameCol);
Kit::put(w, app.mono, upperCase(roleName(u.role)), ADM_X + 230.f, cy, 14, nameCol);
if (u.banned) Kit::put(w, app.mono, "BANNED", ADM_X + 370.f, cy, 14, Theme::Guard);
else Kit::put(w, app.mono, "ACTIVE", ADM_X + 370.f, cy, 14, Theme::Cyan);
roleBtn[i].draw(w); banBtn[i].draw(w); delBtn[i].draw(w);
Kit::rule(w, ADM_X, y + ADM_ROW_H, ADM_W, Kit::Divider); // thin purple divider under each row
}
if (nUsers > ADM_PAGE) { // paging only when there is more than one page
prevBtn.enabled = page > 0; nextBtn.enabled = (page + 1) * ADM_PAGE < nUsers;
prevBtn.draw(w); nextBtn.draw(w);
int pages = (nUsers + ADM_PAGE - 1) / ADM_PAGE;
Kit::put(w, app.mono, "PAGE " + std::to_string(page + 1) + " OF " + std::to_string(pages), ADM_X + 196.f, 405.f, Theme::SIZE_SMALL - 1, Theme::Label);
}
if (nUsers > ADM_PAGE) drawMsg(w, userMsg, userErr, ADM_X + 340.f, 405.f); // beside the paging row
else drawMsg(w, userMsg, userErr, ADM_X, 405.f);
}
void drawMsg(sf::RenderWindow& w, const std::string& s, bool err, float x, float cy) { // one status line, red for errors
if (s.empty()) return;
if (err) Kit::put(w, app.font, s, x, cy, Theme::SIZE_SMALL + 1, Theme::Guard); else Kit::put(w, app.font, s, x, cy, Theme::SIZE_SMALL + 1, Theme::Cyan);
}
void drawLevels(sf::RenderWindow& w) {
Kit::panel(w, 40.f, 434.f, 840.f, 266.f);
Kit::heading(w, app, ADM_X, 444.f, ADM_W, "Levels");
Kit::put(w, app.mono, "ADD LEVEL FILE", ADM_X, 492.f, Theme::SIZE_SMALL - 1, Theme::Label);
fileBox.draw(w); addBtn.draw(w);
drawMsg(w, levelMsg, levelErr, ADM_X, 524.f);
int shown = nLevels; if (shown > ADM_SHOW_LEVELS) shown = ADM_SHOW_LEVELS;
for (int i = 0; i < shown; i++) {
float y = ADM_LVL_Y + (float)i * ADM_LVL_H, cy = y + ADM_LVL_H / 2.f;
Kit::put(w, app.displaySemi, upperCase(displayName(entries[i].title)), ADM_X + 4.f, cy, 19, Theme::Text);
Kit::put(w, app.mono, entries[i].file, ADM_X + 290.f, cy, Theme::SIZE_SMALL - 1, Theme::TextDim);
rmBtn[i].draw(w); resetBtn[i].draw(w);
Kit::rule(w, ADM_X, y + ADM_LVL_H, ADM_W, Kit::Divider); // thin purple divider under each row
}
}
void drawStats(sf::RenderWindow& w) {
float x = (float)Theme::PANEL_X + 16.f, iw = (float)Theme::PANEL_W - 32.f, r = x + iw;
Kit::panel(w, (float)Theme::PANEL_X, 72.f, (float)Theme::PANEL_W, 628.f);
Kit::heading(w, app, x, 86.f, iw, "Statistics");
Kit::put(w, app.mono, "USERS", x, 134.f, Theme::SIZE_SMALL - 1, Theme::Label);
Kit::put(w, app.monoMed, std::to_string(nUsers), r, 134.f, 18, Theme::Cyan, Kit::A_RIGHT);
Kit::rule(w, x, 152.f, iw, Theme::PanelBorder);
int shown = nLevels; if (shown > ADM_SHOW_LEVELS) shown = ADM_SHOW_LEVELS;
for (int i = 0; i < shown; i++) {
float y = 168.f + (float)i * 76.f; int best = 0; std::string bestText = "NONE YET";
if (app.board.bestScore(entries[i].title, best)) bestText = std::to_string(best);
Kit::put(w, app.displaySemi, upperCase(displayName(entries[i].title)), x, y + 12.f, 21, Theme::Text);
Kit::put(w, app.mono, "RUNS", x, y + 38.f, Theme::SIZE_SMALL - 1, Theme::Label); Kit::put(w, app.monoMed, std::to_string(app.board.runCount(entries[i].title)), r, y + 38.f, 15, Theme::Text, Kit::A_RIGHT);
Kit::put(w, app.mono, "BEST SCORE", x, y + 58.f, Theme::SIZE_SMALL - 1, Theme::Label); Kit::put(w, app.monoMed, bestText, r, y + 58.f, 15, Theme::Cyan, Kit::A_RIGHT);
Kit::rule(w, x, y + 72.f, iw, Kit::Divider);
}
}
};

Screen* makeAdminScreen(App& app) { return new AdminScreen(app); }
