// Screen_Chief.cpp: the Security Chief screen; edit guard loops and camera views, test the design against the planner, save it as a level
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "core/Level.h"
#include <cmath>
#include <cstdio>
#include <string>
const int MAX_ENTRIES = 12; // level index entries kept (the level select shows 12)
const int MAX_LOOP = 40; // longest loop the editor builds
const int PER_PAGE = 6; // picker buttons per page
class ChiefScreen : public Screen {
public:
    ChiefScreen(App& a) : app(a) {
        for (int i = 0; i < MAX_LOOT; i++) route[i] = 0;
        layoutAll();
    }
    void onEnter() override {
        std::string err; nEntries = readLevelIndex("data/levels/index.txt", entries, MAX_ENTRIES); page = 0;
        if (app.levelLoaded) app.loadLevelFile(app.levelFile, err); // start from the file, not from old unsaved edits
        else if (nEntries > 0) app.loadLevelFile(entries[0].file, err);
        loadedErr = err; resetEditor(); layoutPicker();
    }
    void handle(const sf::Event& e) override {
        if (bBack.clicked(e)) { leave(); return; }
        bool pass = true; // only letters, digits and underscore are allowed in a file name
        if (e.type == sf::Event::TextEntered) { unsigned c = e.text.unicode; bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; if (c >= 32 && !ok) pass = false; }
        if (pass) name.handle(e);
        if (nEntries > PER_PAGE) {
            int per = PER_PAGE - 2, pages = (nEntries + per - 1) / per;
            if (bPrev.clicked(e)) { page = (page + pages - 1) % pages; layoutPicker(); return; }
            if (bNext.clicked(e)) { page = (page + 1) % pages; layoutPicker(); return; }
        }
        for (int i = 0; i < nShown; i++) if (pick[i].clicked(e)) { choose(i); return; }
        if (!ready()) return;
        Level& L = app.level;
        if (bGuards.clicked(e)) { camMode = false; return; }
        if (bCams.clicked(e)) { camMode = true; return; }
        if (!camMode) {
            for (int i = 0; i < L.nGuards; i++) if (sel[i].clicked(e)) { selG = i; return; }
            if (bClear.clicked(e)) { clearLoop(); return; }
            if (bLast.clicked(e)) { removeLast(); return; }
        } else {
            for (int i = 0; i < L.nCameras; i++) if (sel[i].clicked(e)) { selC = i; selV = 0; return; }
            if (L.nCameras > 0) {
                CameraDef& cd = L.cameras[selC];
                if (bDwellDn.clicked(e)) { if (cd.dwell > 1) cd.dwell--; edited(); return; }
                if (bDwellUp.clicked(e)) { if (cd.dwell < 20) cd.dwell++; edited(); return; }
                if (bView.clicked(e)) { selV = (selV + 1) % cd.nViews; return; }
            }
        }
        if (bTest.clicked(e)) { runTest(); return; }
        if (bSave.clicked(e)) { save(); return; }
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::BackSpace && !name.focus && !camMode) { removeLast(); return; }
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) clickMap((float)e.mouseButton.x, (float)e.mouseButton.y);
    }
    void update(float dt) override { (void)dt; } // nothing here moves
    void draw(sf::RenderWindow& w) override {
        if (ready()) { buildState(); drawMap(w, app.font, app.level, st, st, 0.f); drawOverlay(w); }
        std::string title = "Security Chief";
        if (ready()) title += ": " + displayName(app.level.title);
        drawTopBar(w, app, title, "");
        drawPanel(w); drawStrip(w);
    }
private:
    App& app;
    LevelEntry entries[MAX_ENTRIES]; int nEntries = 0, page = 0, nShown = 0, shownIdx[PER_PAGE]; // index and the picker page
    Button pick[6], bGuards, bCams, sel[MAX_GUARDS], bClear, bLast, bDwellDn, bDwellUp, bView, bTest, bSave, bBack, bPrev, bNext; TextBox name;
    float oy = 0.f; // how far the controls moved up because the picker is short
    bool camMode = false; int selG = 0, selC = 0, selV = 0; // what the clicks edit
    GameState st; // static picture of the level for the map
    bool tested = false, aiWins = false; int route[MAX_TICKS + 8], nRoute = 0, endTick = 0; // result of the last Test
    std::string loopMsg[MAX_GUARDS]; bool loopOk[MAX_GUARDS]; bool allOk = true; std::string designIssue; // live checks
    std::string saveMsg, loadedErr; bool saveErr = false;
    bool ready() const { return app.levelLoaded; }
    void resetEditor() { camMode = false; selG = 0; selC = 0; selV = 0; tested = false; nRoute = 0; saveMsg = ""; saveErr = false; if (ready()) { checkAll(); name.value = ""; } }
    void leave() { std::string err; if (app.levelFile.size() > 0) app.loadLevelFile(app.levelFile, err); app.back(); } // play must not see unsaved edits
    void layoutPicker() { // buttons for the current page of the index; a long list gets Previous and Next in the last row
        int per = PER_PAGE; if (nEntries > PER_PAGE) per = PER_PAGE - 2;
        int first = page * per; nShown = 0;
        for (int i = first; i < nEntries && nShown < per; i++) { shownIdx[nShown] = i; nShown++; }
        layoutAll();
        for (int i = 0; i < nShown; i++) { pick[i].setText(fit(displayName(entries[shownIdx[i]].title), 142.f)); pick[i].label.setCharacterSize(16); pick[i].label.setPosition(pick[i].box.getPosition().x + 12.f, pick[i].box.getPosition().y + 5.f); }
    }
    void layoutAll() { // every control sits under the picker, which is only as tall as the entries it shows
        float x = (float)Theme::PANEL_X; int rows = (nShown + 1) / 2; if (nEntries > PER_PAGE) rows = 3; if (rows < 1) rows = 1;
        oy = (float)(rows - 3) * 32.f;
        for (int i = 0; i < 6; i++) pick[i].init(app.font, "", x + (float)(i % 2) * 174.f, 72.f + (float)(i / 2) * 32.f, 166.f, 28.f);
        bPrev.init(app.font, "Previous", x, 136.f, 166.f, 28.f); bNext.init(app.font, "Next", x + 174.f, 136.f, 166.f, 28.f);
        bGuards.init(app.font, "Edit guards", x, 176.f + oy, 166.f, 34.f); bCams.init(app.font, "Edit cameras", x + 174.f, 176.f + oy, 166.f, 34.f);
        for (int i = 0; i < MAX_GUARDS; i++) sel[i].init(app.font, "", x + (float)(i % 4) * 87.f, 220.f + oy + (float)(i / 4) * 34.f, 79.f, 30.f);
        bClear.init(app.font, "Clear loop", x, 296.f + oy, 166.f, 34.f); bLast.init(app.font, "Remove last", x + 174.f, 296.f + oy, 166.f, 34.f);
        bDwellDn.init(app.font, "Dwell -", x, 296.f + oy, 166.f, 34.f); bDwellUp.init(app.font, "Dwell +", x + 174.f, 296.f + oy, 166.f, 34.f);
        bView.init(app.font, "Next view", x, 338.f + oy, 166.f, 34.f);
        bTest.init(app.font, "Test", x, 440.f + oy, 166.f, 38.f); bTest.enabled = allOk;
        name.init(app.font, x, 578.f, 200.f); name.maxLen = 24;
        bSave.init(app.font, "Save", x + 208.f, 578.f, 132.f, 36.f);
        bBack.init(app.font, "Back", x, 668.f, 166.f, 38.f);
    }
    std::string fit(const std::string& s, float maxW) { // shorten a label with "..." until it fits the button
        std::string o = s;
        while (o.size() > 1) { sf::Text t(o, app.font, 16); if (t.getLocalBounds().width <= maxW) break; o = o.substr(0, o.size() - 1); while (o.size() > 1 && o[o.size() - 1] == ' ') o = o.substr(0, o.size() - 1); sf::Text t2(o + "...", app.font, 16); if (t2.getLocalBounds().width <= maxW) return o + "..."; }
        return o;
    }
    void choose(int i) { // load another level from the index
        std::string err; app.loadLevelFile(entries[shownIdx[i]].file, err); loadedErr = err; resetEditor();
    }
    int guardRoom(int g) const { const Level& L = app.level; if (L.guards[g].loop.size() > 0) return L.guards[g].loop.at(0); return L.startRoom; }
    void buildState() { // everyone at the first stop of the loop, the player at the start
        const Level& L = app.level; st = GameState(); st.p.room = L.startRoom; st.p.transitTo = -1;
        for (int i = 0; i < L.nGuards; i++) st.g[i].room = guardRoom(i);
    }
    void checkAll() { // validateLoop for every guard plus the start-room rules the level file demands
        Level& L = app.level; allOk = true; designIssue = "";
        for (int g = 0; g < L.nGuards; g++) {
            std::string err; loopOk[g] = validateLoop(L, g, err); loopMsg[g] = err;
            if (!loopOk[g]) allOk = false;
            else if (guardRoom(g) == L.startRoom && designIssue.size() == 0) designIssue = "Guard " + std::to_string(g + 1) + " starts in the start room.";
        }
        for (int c = 0; c < L.nCameras && designIssue.size() == 0; c++) {
            const CameraDef& cd = L.cameras[c];
            for (int k = 0; k < cd.viewCount[0]; k++) if (cd.viewRooms[0][k] == L.startRoom) designIssue = "Camera " + std::to_string(c + 1) + " sees the start room at first.";
        }
        bTest.enabled = allOk; // Test needs every loop valid
    }
    static std::string dwellUnit(int n) { if (n == 1) return " tick"; return " ticks"; } // plain plural
    void edited() { tested = false; nRoute = 0; saveMsg = ""; checkAll(); } // any change makes the old test result stale
    void clearLoop() { if (app.level.nGuards == 0) return; app.level.guards[selG].loop.clear(); edited(); }
    void removeLast() { // the circular list has no remove, so rebuild it without the last stop
        if (app.level.nGuards == 0) return;
        CircularList<int>& lp = app.level.guards[selG].loop; int n = lp.size(); if (n == 0) return;
        int buf[MAX_LOOP + 2]; if (n > MAX_LOOP + 1) n = MAX_LOOP + 1;
        for (int i = 0; i < n; i++) buf[i] = lp.at(i);
        lp.clear(); for (int i = 0; i + 1 < n; i++) lp.push_back(buf[i]);
        edited();
    }
    int roomAt(float mx, float my) const { // room whose box holds the point, or -1
        const Level& L = app.level; if (mx >= (float)Theme::MAP_W || my < (float)Theme::TOP_H || my >= (float)Theme::MAP_BOTTOM) return -1;
        for (int r = 0; r < L.nRooms; r++) { sf::Vector2f p = roomPos(L, r); if (std::fabs(mx - p.x) <= 48.f && std::fabs(my - p.y) <= 26.f) return r; }
        return -1;
    }
    void clickMap(float mx, float my) {
        Level& L = app.level; int r = roomAt(mx, my); if (r < 0) return;
        if (!camMode) {
            if (L.nGuards == 0) return;
            CircularList<int>& lp = L.guards[selG].loop; if (lp.size() >= MAX_LOOP) return;
            lp.push_back(r); edited(); return;
        }
        if (L.nCameras == 0) return;
        CameraDef& cd = L.cameras[selC]; int* vr = cd.viewRooms[selV]; int& n = cd.viewCount[selV];
        for (int k = 0; k < n; k++) if (vr[k] == r) { for (int j = k; j + 1 < n; j++) vr[j] = vr[j + 1]; n--; edited(); return; } // already in the view: take it out
        if (n < MAX_VIEW_ROOMS) { vr[n] = r; n++; edited(); }
    }
    void runTest() {
        if (!allOk) return;
        ChiefResult r = testDesign(app.level); tested = true; aiWins = r.aiWins; nRoute = 0; endTick = r.plan.endTick;
        if (!aiWins) return;
        route[nRoute++] = app.level.startRoom; // the route as rooms, starting where the player starts
        for (int i = 0; i < r.plan.nSteps && nRoute < MAX_TICKS + 8; i++) if (r.plan.steps[i].act == A_MOVE) route[nRoute++] = r.plan.steps[i].toRoom;
    }
    bool nameOk(std::string& why) const {
        if (name.value.size() == 0) { why = "Type a name for the level."; return false; }
        std::string low = name.value; for (size_t i = 0; i < low.size(); i++) if (low[i] >= 'A' && low[i] <= 'Z') low[i] = (char)(low[i] - 'A' + 'a');
        if (low == "tutorial" || low == "level1" || low == "index") { why = "That name belongs to a built-in level."; return false; }
        return true;
    }
    void save() {
        saveErr = true; saveMsg = ""; std::string why;
        if (!allOk) { saveMsg = "Fix the invalid loops first."; return; }
        if (designIssue.size() > 0) { saveMsg = designIssue; return; }
        if (!nameOk(why)) { saveMsg = why; return; }
        LevelEntry list[MAX_ENTRIES]; int n = readLevelIndex("data/levels/index.txt", list, MAX_ENTRIES); std::string file = name.value + ".txt"; int at = -1;
        for (int i = 0; i < n; i++) if (list[i].file == file) at = i;
        if (at < 0 && n >= MAX_ENTRIES) { saveMsg = "The level list is full."; return; }
        std::string path = "data/levels/" + file; std::string oldTitle = app.level.title; app.level.title = name.value; // a new title keeps the leaderboard of the original apart
        if (!saveLevel(path.c_str(), app.level)) { app.level.title = oldTitle; saveMsg = "The file could not be written."; return; }
        Level* check = new Level(); std::string err; bool good = loadLevel(path.c_str(), *check, err); delete check; // read it back the way the game will
        if (!good) { std::remove(path.c_str()); app.level.title = oldTitle; saveMsg = "The level did not pass the file check: " + err; return; }
        if (at < 0) { at = n; n++; }
        list[at].file = file; list[at].title = name.value;
        if (!writeLevelIndex("data/levels/index.txt", list, n)) { saveMsg = "The level list could not be written."; return; }
        nEntries = readLevelIndex("data/levels/index.txt", entries, MAX_ENTRIES); layoutPicker();
        saveErr = false; saveMsg = "Saved as " + file + ".";
    }
    // ---- drawing ----
    static void seg(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b, float thick, sf::Color c) { // thick line as a rotated rectangle
        sf::Vector2f d = b - a; float len = std::sqrt(d.x * d.x + d.y * d.y); if (len < 0.5f) return;
        sf::RectangleShape r(sf::Vector2f(len, thick)); r.setOrigin(0.f, thick / 2.f); r.setPosition(a); r.setRotation(std::atan2(d.y, d.x) * 57.29578f); r.setFillColor(c); w.draw(r);
    }
    static void arrow(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b, sf::Color c) { // small head in the middle of a segment, shows the walking direction
        sf::Vector2f d = b - a; float len = std::sqrt(d.x * d.x + d.y * d.y); if (len < 1.f) return;
        sf::Vector2f u = d / len, nrm(-u.y, u.x), m = a + d * 0.5f;
        sf::ConvexShape t(3); t.setPoint(0, m + u * 7.f); t.setPoint(1, m - u * 5.f + nrm * 6.f); t.setPoint(2, m - u * 5.f - nrm * 6.f); t.setFillColor(c); w.draw(t);
    }
    void drawBtn(sf::RenderWindow& w, Button& b, bool selected) { bool h = b.hot; if (selected) b.hot = true; b.draw(w); b.hot = h; } // selected = drawn in the hover colour
    void drawOverlay(sf::RenderWindow& w) {
        const Level& L = app.level;
        if (tested && aiWins) { // the AI's route, drawn first so the loop stays readable above it
            for (int i = 0; i + 1 < nRoute; i++) seg(w, roomPos(L, route[i]), roomPos(L, route[i + 1]), 6.f, Theme::RouteStealth);
            for (int i = 0; i < nRoute; i++) { sf::CircleShape c(5.f); c.setOrigin(5.f, 5.f); c.setPosition(roomPos(L, route[i])); c.setFillColor(Theme::RouteStealth); w.draw(c); }
        }
        if (L.nCameras > 0) { // views of the selected camera: the view being edited is thick, the others thin
            const CameraDef& cd = L.cameras[selC];
            for (int v = 0; v < cd.nViews; v++) for (int k = 0; k < cd.viewCount[v]; k++) {
                bool cur = (v == selV); float grow = 5.f; if (cur && camMode) grow = 8.f;
                sf::RectangleShape box(sf::Vector2f(96.f + grow * 2.f, 52.f + grow * 2.f)); box.setOrigin(48.f + grow, 26.f + grow); box.setPosition(roomPos(L, cd.viewRooms[v][k]));
                box.setFillColor(sf::Color::Transparent); box.setOutlineThickness(2.f); sf::Color c = Theme::Camera; if (!cur) c.a = 110;
                box.setOutlineColor(c); w.draw(box);
            }
        }
        if (L.nGuards > 0) { // the selected guard's loop with arrows and stop numbers
            const CircularList<int>& lp = L.guards[selG].loop; int n = lp.size();
            if (n >= 2) for (int i = 0; i < n; i++) {
                int a = lp.at(i), b = lp.at(i + 1); if (a == b) continue;
                sf::Vector2f pa = roomPos(L, a), pb = roomPos(L, b), dd = pb - pa; float dl = std::sqrt(dd.x * dd.x + dd.y * dd.y);
                sf::Vector2f side(-dd.y / dl * 4.f, dd.x / dl * 4.f); pa += side; pb += side; // shift right of the walking direction so going back over a corridor stays visible
                seg(w, pa, pb, 3.f, Theme::Guard); arrow(w, pa, pb, Theme::Guard);
            }
            for (int i = 0; i < n; i++) { // number on each stop; a room visited again gets the next slot to the right
                int r = lp.at(i), occ = 0; for (int j = 0; j < i; j++) if (lp.at(j) == r) occ++;
                sf::Vector2f p = roomPos(L, r); sf::Vector2f c(p.x - 12.f + (float)occ * 17.f, p.y + 13.f);
                sf::CircleShape dot(8.f); dot.setOrigin(8.f, 8.f); dot.setPosition(c); dot.setFillColor(Theme::Guard); w.draw(dot);
                sf::Text t(std::to_string(i + 1), app.bold, 12); t.setFillColor(Theme::Bg); sf::FloatRect b = t.getLocalBounds();
                t.setPosition(std::floor(c.x - b.width / 2.f - b.left), std::floor(c.y - 9.f)); w.draw(t);
            }
        }
    }
    float wrapText(sf::RenderWindow& w, const std::string& s, float x, float y, unsigned size, sf::Color c, int maxLines) { // wraps at the panel width; returns the y below the text
        float lh = (float)size + 6.f, limit = (float)Theme::PANEL_W; std::string line; int lines = 0; size_t i = 0;
        while (i <= s.size()) {
            size_t j = s.find(' ', i); if (j == std::string::npos) j = s.size();
            std::string word = s.substr(i, j - i); std::string tryLine = line; if (tryLine.size() > 0) tryLine += " "; tryLine += word;
            sf::Text t(tryLine, app.font, size);
            if (t.getLocalBounds().width > limit && line.size() > 0) {
                if (lines + 1 >= maxLines) { drawText(w, app.font, line + " ...", x, y, size, c); return y + lh; }
                drawText(w, app.font, line, x, y, size, c); y += lh; lines++; line = word;
            } else line = tryLine;
            i = j + 1;
        }
        if (line.size() > 0) { drawText(w, app.font, line, x, y, size, c); y += lh; }
        return y;
    }
    void drawPanel(sf::RenderWindow& w) {
        float x = (float)Theme::PANEL_X; const Level& L = app.level;
        sf::RectangleShape bg(sf::Vector2f((float)(Theme::WIN_W - Theme::MAP_W), (float)(Theme::MAP_BOTTOM - Theme::TOP_H))); bg.setPosition((float)Theme::MAP_W, (float)Theme::TOP_H); bg.setFillColor(Theme::Panel); w.draw(bg);
        for (int i = 0; i < nShown; i++) drawBtn(w, pick[i], ready() && entries[shownIdx[i]].file == app.levelFile);
        if (nEntries > PER_PAGE) { drawBtn(w, bPrev, false); drawBtn(w, bNext, false); }
        if (!ready()) { wrapText(w, "This level could not be opened. " + loadedErr, x, 190.f, Theme::SIZE_BODY, Theme::Guard, 5); return; }
        drawBtn(w, bGuards, !camMode); drawBtn(w, bCams, camMode);
        if (!camMode) drawGuardPanel(w, x, L); else drawCameraPanel(w, x, L);
        drawBtn(w, bTest, false);
        if (!allOk) drawText(w, app.font, "Fix the loops to test.", x + 176.f, 450.f + oy, Theme::SIZE_SMALL, Theme::TextDim);
        else if (tested && aiWins) { drawText(w, app.bold, "The AI beat your security", x, 490.f + oy, Theme::SIZE_BODY, Theme::Guard); drawText(w, app.font, "It escapes by tick " + std::to_string(endTick) + ".", x, 516.f + oy, Theme::SIZE_BODY, Theme::TextDim); }
        else if (tested) drawText(w, app.bold, "Your security holds", x, 490.f + oy, Theme::SIZE_BODY, Theme::RouteStealth);
        drawText(w, app.font, "File name (letters, digits, underscore)", x, 556.f, Theme::SIZE_SMALL, Theme::TextDim);
        name.draw(w); drawBtn(w, bSave, false);
        if (saveMsg.size() > 0) { sf::Color c = Theme::RouteStealth; if (saveErr) c = Theme::Guard; wrapText(w, saveMsg, x, 620.f, Theme::SIZE_SMALL, c, 2); }
    }
    void drawGuardPanel(sf::RenderWindow& w, float x, const Level& L) {
        if (L.nGuards == 0) { drawText(w, app.font, "This level has no guards.", x, 226.f + oy, Theme::SIZE_BODY, Theme::TextDim); return; }
        for (int i = 0; i < L.nGuards; i++) { sel[i].setText("Guard " + std::to_string(i + 1)); drawBtn(w, sel[i], i == selG); }
        drawBtn(w, bClear, false); drawBtn(w, bLast, false);
        const CircularList<int>& lp = L.guards[selG].loop; int n = lp.size(); std::string s;
        if (n == 0) s = "The loop is empty. Click rooms on the map to add stops.";
        else for (int i = 0; i < n; i++) { if (i > 0) s += ", "; s += std::to_string(i + 1) + " " + displayName(L.rooms[lp.at(i)].name); }
        float y = wrapText(w, s, x, 342.f + oy, Theme::SIZE_SMALL + 1, Theme::Text, 3) + 4.f;
        if (loopOk[selG]) drawText(w, app.bold, "Loop is valid", x, y, Theme::SIZE_BODY, Theme::RouteStealth);
        else wrapText(w, loopMsg[selG], x, y, Theme::SIZE_BODY, Theme::Guard, 2);
        y += 26.f; if (!loopOk[selG]) y += 22.f;
        for (int g = 0; g < L.nGuards && y < 440.f; g++) if (g != selG && !loopOk[g]) { wrapText(w, "Guard " + std::to_string(g + 1) + ": " + loopMsg[g], x, y, Theme::SIZE_SMALL, Theme::Guard, 2); y += 36.f; }
        if (designIssue.size() > 0 && y < 440.f) wrapText(w, designIssue, x, y, Theme::SIZE_SMALL, Theme::Guard, 2);
    }
    void drawCameraPanel(sf::RenderWindow& w, float x, const Level& L) {
        if (L.nCameras == 0) { drawText(w, app.font, "This level has no cameras.", x, 226.f + oy, Theme::SIZE_BODY, Theme::TextDim); return; }
        for (int i = 0; i < L.nCameras; i++) { sel[i].setText("Cam " + std::to_string(i + 1)); drawBtn(w, sel[i], i == selC); }
        const CameraDef& cd = L.cameras[selC];
        drawBtn(w, bDwellDn, false); drawBtn(w, bDwellUp, false); drawBtn(w, bView, false);
        drawText(w, app.bold, "Dwell: " + std::to_string(cd.dwell) + dwellUnit(cd.dwell), x + 176.f, 345.f + oy, Theme::SIZE_BODY, Theme::Text);
        std::string s = "View " + std::to_string(selV + 1) + " of " + std::to_string(cd.nViews) + ": ";
        if (cd.viewCount[selV] == 0) s += "no rooms";
        for (int k = 0; k < cd.viewCount[selV]; k++) { if (k > 0) s += ", "; s += displayName(L.rooms[cd.viewRooms[selV][k]].name); }
        float y = wrapText(w, s, x, 384.f + oy, Theme::SIZE_SMALL + 1, Theme::Text, 3) + 4.f;
        if (designIssue.size() > 0 && y < 440.f) wrapText(w, designIssue, x, y, Theme::SIZE_SMALL, Theme::Guard, 2);
    }
    void drawStrip(sf::RenderWindow& w) {
        sf::RectangleShape bar(sf::Vector2f((float)Theme::WIN_W, (float)(Theme::WIN_H - Theme::STRIP_Y))); bar.setPosition(0.f, (float)Theme::STRIP_Y); bar.setFillColor(Theme::Panel); w.draw(bar);
        sf::RectangleShape line(sf::Vector2f((float)Theme::WIN_W, 1.f)); line.setPosition(0.f, (float)Theme::STRIP_Y); line.setFillColor(Theme::BoxOutline); w.draw(line);
        std::string hint = "Click a room to add it to the guard's loop. Backspace removes the last stop.";
        if (camMode) hint = "Click a room to add it to this view or take it out again.";
        drawText(w, app.font, hint, 24.f, 680.f, Theme::SIZE_BODY, Theme::TextDim);
        drawBtn(w, bBack, false);
    }
};
Screen* makeChiefScreen(App& app) { return new ChiefScreen(app); }
