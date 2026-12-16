#pragma once
// OWNER: M1. The danger map seen[room][tick] and the static forecast (CONTRACT, guide sections 10.3 and 13 step 3).
#include "core/Types.h"
#include "core/Forecast.h"

// Forecast from the patrol loops alone (phase 0, no EMP). Used for tests, benchmarks and Security Chief mode.
class StaticForecast : public IForecast
{
    const Level& lv;

public:
    // Keeps a reference to the level; nothing is copied. O(1)
    StaticForecast(const Level& l) : lv(l) {}

    // Number of guards in the level. O(1)
    int nGuards() const
    {
        return lv.nGuards;
    }

    // Number of cameras in the level. O(1)
    int nCameras() const
    {
        return lv.nCameras;
    }

    // Guard g stands in loop[tick mod length]. O(loop length)
    int guardRoomAt(int g, int t) const
    {
        return lv.guards[g].loop.at(t);
    }

    // Active camera view is (tick div dwell) mod views; true if 'room' is in it. O(view rooms)
    bool cameraCovers(int c, int room, int t) const
    {
        const CameraDef& cd = lv.cameras[c];
        int v = (t / cd.dwell) % cd.nViews;
        for (int i = 0; i < cd.viewCount[v]; i++)
            if (cd.viewRooms[v][i] == room)
                return true;
        return false;
    }
};

struct DangerMap
{
    bool seen[MAX_ROOMS][TICK_CAP]; // a guard stands in the room, or an active camera watches it, at that tick
    int gpos[MAX_GUARDS][TICK_CAP]; // room of each guard at each tick, -1 before fromTick
    int nGuards;
    void build(const Level& lv, const IForecast& f, int fromTick);
    bool crosses(int a, int b, int t) const;                      // swap rule: a guard walks b to a between t and t+1
    bool heard(const Level& lv, int room, int loud, int t) const; // some guard at tick t is within 'loud' hops of 'room'
};

// Prints the danger map as a grid (X = unsafe, . = safe) for ticks 0..toTick-1; the debugging format of guide section 19.2.
void printDanger(const Level& lv, const DangerMap& dm, int toTick);
