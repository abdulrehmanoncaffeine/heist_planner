// OWNER: M1. Builds the danger map from any IForecast.
#include <iostream>
#include "core/DangerMap.h"

// Fills seen and gpos for every tick from fromTick up to TICK_CAP. O((G + C*R) * T) plus the forecast's own cost
void DangerMap::build(const Level& lv, const IForecast& f, int fromTick)
{
    nGuards = f.nGuards();
    for (int r = 0; r < MAX_ROOMS; r++)
        for (int t = 0; t < TICK_CAP; t++)
            seen[r][t] = false;
    for (int g = 0; g < MAX_GUARDS; g++)
        for (int t = 0; t < TICK_CAP; t++)
            gpos[g][t] = -1;
    for (int g = 0; g < nGuards; g++)
        for (int t = fromTick; t < TICK_CAP; t++)
        {
            int r = f.guardRoomAt(g, t);
            gpos[g][t] = r;
            if (r >= 0)
                seen[r][t] = true;
        }
    for (int c = 0; c < f.nCameras(); c++)
        for (int t = fromTick; t < TICK_CAP; t++)
            for (int r = 0; r < lv.nRooms; r++)
                if (f.cameraCovers(c, r, t))
                    seen[r][t] = true;
}

// Swap rule: true if a guard stands in b at tick t and in a at tick t+1 (the player walking a -> b would meet it in the corridor). O(G)
bool DangerMap::crosses(int a, int b, int t) const
{
    for (int g = 0; g < nGuards; g++)
        if (gpos[g][t] == b && gpos[g][t + 1] == a)
            return true;
    return false;
}

// True if some guard at tick t is within 'loud' hops of 'room' (it would hear a noise made there). O(G)
bool DangerMap::heard(const Level& lv, int room, int loud, int t) const
{
    for (int g = 0; g < nGuards; g++)
    {
        int gr = gpos[g][t];
        if (gr >= 0 && lv.hop[gr][room] >= 0 && lv.hop[gr][room] <= loud)
            return true;
    }
    return false;
}

// Prints the grid of guide section 19.2. O(R * toTick)
void printDanger(const Level& lv, const DangerMap& dm, int toTick)
{
    if (toTick > TICK_CAP)
        toTick = TICK_CAP;
    size_t w = 4;
    for (int r = 0; r < lv.nRooms; r++)
        if (lv.rooms[r].name.size() > w)
            w = lv.rooms[r].name.size();
    std::cout << "tick" << std::string(w - 4, ' ');
    for (int t = 0; t < toTick; t++)
        std::cout << " " << t;
    std::cout << "\n";
    for (int r = 0; r < lv.nRooms; r++)
    {
        std::cout << lv.rooms[r].name << std::string(w - lv.rooms[r].name.size(), ' ');
        for (int t = 0; t < toTick; t++)
        {
            if (dm.seen[r][t])
                std::cout << " X";
            else
                std::cout << " .";
            if (t >= 10)
                std::cout << " ";
        }
        std::cout << "\n";
    }
}
