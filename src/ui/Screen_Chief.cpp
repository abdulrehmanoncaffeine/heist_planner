// Screen_Chief.cpp: the Security Chief screen; edit guard loops and camera views, test the design against the planner, save it as a level
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/ScreenKit.h"
#include "core/Level.h"
#include "sim/Chief.h"
#include <cmath>
#include <cstdio>
#include <string>
const int MAX_ENTRIES = 12; // level index entries kept (the level select shows 12)
const int MAX_LOOP = 40; // longest loop the editor builds
const int PER_PAGE = 6; // picker buttons per page
const float CP_X = 920.f, CP_Y = 72.f, CP_W = 340.f, CP_H = 572.f; // framed control panel
const float CP_IN = 16.f, CP_HALF = 150.f, CP_GAP = 8.f; // inner margin, half-width button and the gap between two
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
        drawBackdrop(w, app, BD_GRID);
        if (ready()) { buildState(); drawMap(w, app.font, app.level, st, st, 0.f, &app.mono); drawOverlay(w); }
        std::string title = "Security Chief";
        if (ready()) title += ": " + displayName(app.level.title);
        Kit::head(w, app, title, &bBack);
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
        for (int i = 0; i < nShown; i++) pick[i].setText(fit(displayName(entries[shownIdx[i]].title), CP_HALF - 16.f));
    }
    void layoutAll() { // every control sits under the picker, which is only as tall as the entries it shows
        float x = CP_X + CP_IN, x2 = x + CP_HALF + CP_GAP; int rows = (nShown + 1) / 2; if (nEntries > PER_PAGE) rows = 3; if (rows < 1) rows = 1;
        oy = (float)(rows - 3) * 32.f; const sf::Font& f = app.displaySemi;
        for (int i = 0; i < 6; i++) Kit::style(pick[i], f, "", x + (float)(i % 2) * (CP_HALF + CP_GAP), 114.f + (float)(i / 2) * 32.f, CP_HALF, 28.f, BS_SECONDARY, 17);
        Kit::style(bPrev, f, "Previous", x, 178.f, CP_HALF, 28.f, BS_SECONDARY, 17); Kit::style(bNext, f, "Next", x2, 178.f, CP_HALF, 28.f, BS_SECONDARY, 17);
        Kit::style(bGuards, f, "Edit guards", x, 214.f + oy, CP_HALF, 32.f, BS_TAB, 20); Kit::style(bCams, f, "Edit cameras", x2, 214.f + oy, CP_HALF, 32.f, BS_TAB, 20);
        for (int i = 0; i < MAX_GUARDS; i++) Kit::style(sel[i], f, "", x + (float)(i % 4) * 79.f, 256.f + oy + (float)(i / 4) * 34.f, 71.f, 30.f, BS_SECONDARY, 17);
        Kit::style(bClear, f, "Clear loop", x, 330.f + oy, CP_HALF, 32.f, BS_SECONDARY, 19); Kit::style(bLast, f, "Remove last", x2, 330.f + oy, CP_HALF, 32.f, BS_SECONDARY, 19);
        Kit::style(bDwellDn, f, "Dwell -", x, 330.f + oy, CP_HALF, 32.f, BS_SECONDARY, 19); Kit::style(bDwellUp, f, "Dwell +", x2, 330.f + oy, CP_HALF, 32.f, BS_SECONDARY, 19);
        Kit::style(bView, f, "Next view", x, 370.f + oy, CP_HALF, 32.f, BS_SECONDARY, 19);
        Kit::style(bTest, f, "Test", x, 476.f + oy, CP_HALF, 38.f, BS_PRIMARY, 22); bTest.enabled = allOk; // the one pink action
        name.init(app.mono, x, 602.f, 216.f); name.maxLen = 24; name.text.setCharacterSize(14); name.label = "File name (a-z, 0-9, _)";
        Kit::style(bSave, f, "Save", x + 224.f, 602.f, 84.f, 36.f, BS_SECONDARY, 20);
        Kit::initBack(app, bBack);
    }
    std::string fit(const std::string& s, float maxW) { // shorten a label with "..." until it fits the button
        std::string o = s;
        while (o.size() > 1) { sf::Text t(upperCase(o), app.displaySemi, 17); if (t.getLocalBounds().width <= maxW) break; o = o.substr(0, o.size() - 1); while (o.size() > 1 && o[o.size() - 1] == ' ') o = o.substr(0, o.size() - 1); sf::Text t2(upperCase(o + "..."), app.displaySemi, 17); if (t2.getLocalBounds().width <= maxW) return o + "..."; }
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
                sf::Text t(std::to_string(i + 1), app.monoMed, 12); t.setFillColor(Theme::Bg); sf::FloatRect b = t.getLocalBounds();
                t.setPosition(std::floor(c.x - b.width / 2.f - b.left), std::floor(c.y - 9.f)); w.draw(t);
            }
        }
    }
    float wrapText(sf::RenderWindow& w, const std::string& s, float x, float y, unsigned size, sf::Color c, int maxLines, float limit = CP_W - 2.f * CP_IN) { // wraps at limit; returns the y below the text
        float lh = (float)size + 6.f; std::string line; int lines = 0; size_t i = 0;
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
        float x = CP_X + CP_IN, iw = CP_W - 2.f * CP_IN; const Level& L = app.level;
        Kit::panel(w, CP_X, CP_Y, CP_W, CP_H);
        Kit::heading(w, app, x, CP_Y + 12.f, iw, "Level");
        for (int i = 0; i < nShown; i++) { pick[i].selected = ready() && entries[shownIdx[i]].file == app.levelFile; pick[i].draw(w); } // loaded level has the pink outline
        if (nEntries > PER_PAGE) { bPrev.draw(w); bNext.draw(w); }
        if (!ready()) { wrapText(w, "This level could not be opened. " + loadedErr, x, 230.f, Theme::SIZE_BODY, Theme::Guard, 5); return; }
        bGuards.selected = !camMode; bCams.selected = camMode; bGuards.draw(w); bCams.draw(w);
        Kit::rule(w, x, 246.f + oy, iw, Theme::PanelBorder); // line under the two tabs
        if (!camMode) drawGuardPanel(w, x, L); else drawCameraPanel(w, x, L);
        bTest.draw(w);
        if (!allOk) Kit::put(w, app.font, "Fix the loops to test.", x + CP_HALF + 12.f, 495.f + oy, Theme::SIZE_SMALL, Theme::TextDim);
        else if (tested && aiWins) { Kit::put(w, app.displaySemi, "THE AI BEAT YOUR SECURITY", x, 540.f + oy, 20, Theme::Guard); Kit::put(w, app.mono, "IT ESCAPES BY TICK " + std::to_string(endTick) + ".", x, 562.f + oy, Theme::SIZE_SMALL - 1, Theme::TextDim); }
        else if (tested) Kit::put(w, app.displaySemi, "YOUR SECURITY HOLDS", x, 540.f + oy, 20, Theme::Cyan);
        name.draw(w); bSave.draw(w);
    }
    void drawGuardPanel(sf::RenderWindow& w, float x, const Level& L) {
        if (L.nGuards == 0) { Kit::put(w, app.font, "This level has no guards.", x, 270.f + oy, Theme::SIZE_BODY, Theme::TextDim); return; }
        for (int i = 0; i < L.nGuards; i++) { sel[i].setText("Guard " + std::to_string(i + 1)); sel[i].selected = i == selG; sel[i].draw(w); }
        bClear.draw(w); bLast.draw(w);
        const CircularList<int>& lp = L.guards[selG].loop; int n = lp.size(); std::string s;
        if (n == 0) s = "The loop is empty. Click rooms on the map to add stops.";
        else for (int i = 0; i < n; i++) { if (i > 0) s += ", "; s += std::to_string(i + 1) + " " + displayName(L.rooms[lp.at(i)].name); }
        float y = wrapText(w, s, x, 374.f + oy, Theme::SIZE_SMALL + 1, Theme::Text, 3) + 4.f;
        if (loopOk[selG]) Kit::put(w, app.displaySemi, "LOOP IS VALID", x, y + 9.f, 20, Theme::Cyan);
        else wrapText(w, loopMsg[selG], x, y, Theme::SIZE_BODY, Theme::Guard, 2);
        y += 26.f; if (!loopOk[selG]) y += 22.f;
        for (int g = 0; g < L.nGuards && y < 466.f + oy; g++) if (g != selG && !loopOk[g]) { wrapText(w, "Guard " + std::to_string(g + 1) + ": " + loopMsg[g], x, y, Theme::SIZE_SMALL, Theme::Guard, 2); y += 36.f; }
        if (designIssue.size() > 0 && y < 466.f + oy) wrapText(w, designIssue, x, y, Theme::SIZE_SMALL, Theme::Guard, 2);
    }
    void drawCameraPanel(sf::RenderWindow& w, float x, const Level& L) {
        if (L.nCameras == 0) { Kit::put(w, app.font, "This level has no cameras.", x, 270.f + oy, Theme::SIZE_BODY, Theme::TextDim); return; }
        for (int i = 0; i < L.nCameras; i++) { sel[i].setText("Cam " + std::to_string(i + 1)); sel[i].selected = i == selC; sel[i].draw(w); }
        const CameraDef& cd = L.cameras[selC];
        bDwellDn.draw(w); bDwellUp.draw(w); bView.draw(w);
        Kit::put(w, app.mono, "DWELL: " + std::to_string(cd.dwell) + upperCase(dwellUnit(cd.dwell)), x + CP_HALF + CP_GAP, 386.f + oy, Theme::SIZE_SMALL, Theme::Cyan);
        std::string s = "View " + std::to_string(selV + 1) + " of " + std::to_string(cd.nViews) + ": ";
        if (cd.viewCount[selV] == 0) s += "no rooms";
        for (int k = 0; k < cd.viewCount[selV]; k++) { if (k > 0) s += ", "; s += displayName(L.rooms[cd.viewRooms[selV][k]].name); }
        float y = wrapText(w, s, x, 414.f + oy, Theme::SIZE_SMALL + 1, Theme::Text, 3) + 4.f;
        if (designIssue.size() > 0 && y < 466.f + oy) wrapText(w, designIssue, x, y, Theme::SIZE_SMALL, Theme::Guard, 2);
    }
    void drawStrip(sf::RenderWindow& w) {
        sf::RectangleShape bar(sf::Vector2f(1238.f, 44.f)); bar.setPosition(21.f, 657.f); bar.setFillColor(Theme::Panel); bar.setOutlineThickness(1.f); bar.setOutlineColor(Theme::PanelBorder); w.draw(bar); // framed hint strip
        std::string hint = "Click a room to add it to the guard's loop. Backspace removes the last stop.";
        if (camMode) hint = "Click a room to add it to this view or take it out again.";
        Kit::put(w, app.font, hint, 36.f, 679.f, Theme::SIZE_BODY - 1, Theme::TextDim);
        if (saveMsg.size() > 0) { // result of Save, one line at the right end of the strip
            sf::Color c = Theme::Cyan; if (saveErr) c = Theme::Guard; std::string m = saveMsg;
            while (m.size() > 4 && Kit::width(app.font, m, Theme::SIZE_BODY - 1) > 560.f) m = m.substr(0, m.size() - 4) + "..."; // long loader messages are cut
            Kit::put(w, app.font, m, 1244.f, 679.f, Theme::SIZE_BODY - 1, c, Kit::A_RIGHT);
        }
    }
};
Screen* makeChiefScreen(App& app) { return new ChiefScreen(app); }
