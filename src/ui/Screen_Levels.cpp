// Screen_Levels.cpp: the level select; one bracketed card per level with its best score and a Start button
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "ui/ScreenKit.h"
#include "core/Level.h"
#include "systems/Scores.h"
#include <string>
#include <cstdio>

const int MAX_LEVELS = 12; // cards read from the index
const int CARDS_PER_ROW = 3; // grid columns
const float GRID_X = 60.f, GRID_Y = 132.f; // top-left of the first card
const float CARD_W = 360.f, CARD_H = 176.f, GAP_X = 40.f, GAP_Y = 30.f; // card size and gaps

class LevelsScreen : public Screen {
public:
    LevelsScreen(App& a) : app(a) {
        Kit::initBack(app, back);
    }
    void onEnter() override { // re-read the index and scores so new levels and results show
        nLevels = readLevelIndex("data/levels/index.txt", entries, MAX_LEVELS); // index: file and level title
        app.board.load("data/scores.txt"); // same file App::init reads
        errMsg.clear();
        for (int i = 0; i < nLevels; i++) {
            float x = cardX(i), y = cardY(i);
            Kit::style(starts[i], app.displaySemi, "Start", x + 20.f, y + CARD_H - 18.f - 38.f, CARD_W - 40.f, 38.f, BS_PRIMARY, 22); // full card width, the one pink action
            int score = 0;
            hasScore[i] = app.board.bestScore(entries[i].title, score); // scores are keyed by the level title
            best[i] = score;
        }
    }
    void handle(const sf::Event& e) override {
        if (back.clicked(e)) { app.back(); return; }
        for (int i = 0; i < nLevels; i++) if (starts[i].clicked(e)) { startLevel(i); return; }
    }
    void update(float dt) override { (void)dt; } // the level list has no animation
    void draw(sf::RenderWindow& w) override {
        drawBackdrop(w, app, BD_GRID);
        Kit::head(w, app, "Choose a level", &back);
        Kit::heading(w, app, GRID_X, 84.f, 3.f * CARD_W + 2.f * GAP_X, "Select a mission");
        for (int i = 0; i < nLevels; i++) {
            float x = cardX(i), y = cardY(i);
            Kit::panel(w, x, y, CARD_W, CARD_H); // bracketed card
            char num[16]; std::snprintf(num, sizeof num, "LEVEL %02d", i + 1);
            Kit::put(w, app.mono, num, x + 20.f, y + 30.f, Theme::SIZE_SMALL - 1, Theme::Label);
            unsigned size = 32; std::string name = upperCase(displayName(entries[i].title)); // shrink long names to the card
            while (size > 18 && Kit::width(app.display, name, size) > CARD_W - 40.f) size--;
            Kit::put(w, app.display, name, x + 20.f, y + 62.f, size, Theme::Text);
            Kit::rule(w, x + 20.f, y + 84.f, CARD_W - 40.f, Kit::Divider);
            if (hasScore[i]) {
                Kit::put(w, app.mono, "BEST SCORE", x + 20.f, y + 100.f, Theme::SIZE_SMALL - 1, Theme::Label);
                Kit::put(w, app.monoMed, std::to_string(best[i]), x + CARD_W - 20.f, y + 100.f, 18, Theme::Cyan, Kit::A_RIGHT); // number in mono, cyan
            } else Kit::put(w, app.mono, "NO SCORE YET", x + 20.f, y + 100.f, Theme::SIZE_SMALL - 1, Theme::Label);
            starts[i].draw(w);
        }
        if (errMsg.size() > 0) Kit::put(w, app.font, errMsg, GRID_X, errorY() + 8.f, Theme::SIZE_BODY, Theme::Guard); // load error in red
    }
private:
    App& app;
    LevelEntry entries[MAX_LEVELS]; int nLevels = 0; // index contents
    Button starts[MAX_LEVELS]; Button back; // Start per card, Back top right
    bool hasScore[MAX_LEVELS] = {}; int best[MAX_LEVELS] = {}; // best score per level, cached in onEnter
    std::string errMsg; // shown under the cards when a level fails to load
    float cardX(int i) const { return GRID_X + (float)(i % CARDS_PER_ROW) * (CARD_W + GAP_X); } // column from index
    float cardY(int i) const { return GRID_Y + (float)(i / CARDS_PER_ROW) * (CARD_H + GAP_Y); } // row from index
    float errorY() const { // just under the last row of cards
        int rows = (nLevels + CARDS_PER_ROW - 1) / CARDS_PER_ROW;
        if (rows < 1) rows = 1;
        return GRID_Y + (float)rows * (CARD_H + GAP_Y) - GAP_Y + 10.f;
    }
    void startLevel(int i) {
        std::string err;
        if (app.loadLevelFile(entries[i].file, err)) { errMsg.clear(); app.go(SC_PLAN); } // level now in app.level
        else errMsg = err; // loader message, e.g. "line 12: ..."
    }
};

Screen* makeLevelsScreen(App& app) { return new LevelsScreen(app); }
