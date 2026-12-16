
#pragma once

#include <string>

#include "core/Types.h"
#include "core/Forecast.h"
#include "ds/ArrayQueue.h"

// Overall state of a heist run.
enum GameStatus
{
    S_PLAYING,
    S_WON,
    S_CAUGHT,
    S_LOCKDOWN,
    S_TIMEOUT
};

// What a guard is currently doing.
enum GuardMode
{
    GM_PATROL,
    GM_INVESTIGATE,
    GM_RETURN
};

// Runtime state of the player.
// All fields are simple values so GameState can be reset safely.
struct PlayerState
{
    int room;
    int transitTo;
    int transitLeft;

    int crackLeft;
    int cracked;

    int keyMask;
    int itemsTaken;
    int gadget[3];

    int disguiseUntil;
};

// Runtime state of one guard.
struct GuardRuntime
{
    int room;
    int phase;
    GuardMode mode;

    int path[MAX_ROOMS];
    int pathLen;
    int pathPos;

    int lingerLeft;
    int leaveIdx;
};

// Complete runtime state of a heist.
struct GameState
{
    int tick;
    GameStatus status;

    PlayerState p;
    GuardRuntime g[MAX_GUARDS];

    int alert;
    int alertsRaised;
    int empUntil;

    int lootValue;
    int score;
};

// Simulation implements the forecast interface used by M1's planner.
class Simulation : public IForecast
{
public:
    // The level is referenced, never copied.
    const Level* lv;

    // Current game state.
    GameState st;

    // Most recent event messages.
    ArrayQueue<std::string> feed;

    // Value of the loot available in the vault.
    int bagValue;

    // Predicted guard positions from the current tick onward.
    int fc[MAX_GUARDS][TICK_CAP];

    Simulation()
        : lv(NULL), feed(8), bagValue(0)
    {
    }

    // Start a fresh run using the given level and loot value.
    void reset(const Level& level, int lootValue);

    // Recalculate future guard positions.
    void refreshForecast();

    // IForecast implementation.
    int nGuards() const override;
    int nCameras() const override;
    int guardRoomAt(int guard, int tick) const override;
    bool cameraCovers(int camera, int room, int tick) const override;

    // Advance the game by one tick using the player's action.
    // Returns false if the action was illegal.
    bool step(const PlayerAction& action);

    // Add a message to the short event feed.
    void pushFeed(const std::string& message);

    // Collect keys and gadgets in the specified room.
    void collect(int room);
};

// Guard/pathfinding helpers implemented in Guards.cpp.
int bfsPath(const Level& lv, int from, int to, int* out);
void advanceGuard(const Level& lv, int guardIndex,
                  GuardRuntime& guard, int now);
void hearNoise(const Level& lv, int guardIndex,
               GuardRuntime& guard, int now, int noiseRoom);

// Security Chief helpers (guide section 14 step 6). Test-build stand-in until M2 adds them.
#include "core/Planner.h"
struct ChiefResult { bool aiWins; Plan plan; int costToBeat; };
bool validateLoop(const Level& lv, int guardIndex, std::string& err);
ChiefResult testDesign(const Level& lv);
