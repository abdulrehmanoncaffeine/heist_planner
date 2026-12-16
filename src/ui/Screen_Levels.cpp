// Screen_Levels.cpp: the level select; one card per level with its best score and a Start button
#include "ui/App.h"
#include "ui/Screens.h"
#include "ui/Renderer.h"
#include "ui/Widgets.h"
#include "core/Level.h"
#include "systems/Scores.h"
#include <string>

const int MAX_LEVELS = 12; // cards read from the index
const int CARDS_PER_ROW = 3; // grid columns
const float GRID_X = 80.f, GRID_Y = 120.f; // top-left of the first card
const float CARD_W = 360.f, CARD_H = 150.f, GAP_X = 40.f, GAP_Y = 30.f; // card size and gaps

class LevelsScreen : public Screen {
public:
    LevelsScreen(App& a) : app(a) {
        back.init(app.font, "Back", 80.f, 650.f, 160.f, 40.f);
    }
    void onEnter() override { // re-read the index and scores so new levels and results show
        nLevels = readLevelIndex("data/levels/index.txt", entries, MAX_LEVELS); // index: file and level title
        app.board.load("data/scores.txt"); // same file App::init reads
        errMsg.clear();
        for (int i = 0; i < nLevels; i++) {
            float x = cardX(i), y = cardY(i);
            starts[i].init(app.font, "Start", x + 20.f, y + CARD_H - 16.f - 40.f, 120.f, 40.f); // inside the card, bottom left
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
        drawTopBar(w, app, "Choose a level", "");
        for (int i = 0; i < nLevels; i++) {
            float x = cardX(i), y = cardY(i);
            sf::RectangleShape card(sf::Vector2f(CARD_W, CARD_H));
            card.setPosition(x, y); card.setFillColor(Theme::Panel);
            card.setOutlineThickness(1.f); card.setOutlineColor(Theme::BoxOutline); // flat card, 1px outline
            w.draw(card);
            drawText(w, app.bold, displayName(entries[i].title), x + 20.f, y + 18.f, 22, Theme::Text);
            std::string line = "No score yet";
            if (hasScore[i]) line = "Best score: " + std::to_string(best[i]); // plain text, no extra styling
            drawText(w, app.font, line, x + 20.f, y + 56.f, Theme::SIZE_BODY, Theme::TextDim);
            starts[i].draw(w);
        }
        back.draw(w);
        if (errMsg.size() > 0) drawText(w, app.font, errMsg, GRID_X, errorY(), Theme::SIZE_BODY, Theme::Guard); // load error in red
    }
private:
    App& app;
    LevelEntry entries[MAX_LEVELS]; int nLevels = 0; // index contents
    Button starts[MAX_LEVELS]; Button back; // Start per card, Back bottom-left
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
