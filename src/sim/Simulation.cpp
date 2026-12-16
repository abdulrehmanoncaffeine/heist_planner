#include "sim/Simulation.h"

#include <cstring>

// A noise event generated during the current tick.
struct NoiseEvent
{
    int room;
    int loud;
};

// Find a corridor connecting two rooms.
static const Edge* findEdge(const Level& level, int from, int to)
{
    if (from < 0 || from >= level.nRooms ||
        to < 0 || to >= level.nRooms)
        return nullptr;

    for (LNode<Edge>* node = level.adj[from].head();
         node != nullptr;
         node = node->next)
    {
        if (node->data.to == to)
            return &node->data;
    }

    return nullptr;
}

// Add a message to the event feed.
// Keep only the six most recent messages.
void Simulation::pushFeed(const std::string& message)
{
    feed.enqueue(message);

    while (feed.size() > 6)
        feed.dequeue();
}

// Collect keys and gadgets in the player's current room.
void Simulation::collect(int room)
{
    if (lv == nullptr || room < 0 || room >= lv->nRooms)
        return;

    PlayerState& p = st.p;

    // Collect any keys in this room.
    int newKeys = lv->keyBitAt[room] & ~p.keyMask;

    if (newKeys != 0)
        pushFeed("Picked up a keycard");

    p.keyMask |= lv->keyBitAt[room];

    // Collect gadgets that have not already been picked up.
    for (int i = 0; i < lv->nItems; i++)
    {
        if (lv->items[i].room == room &&
            !(p.itemsTaken & (1 << i)))
        {
            p.itemsTaken |= (1 << i);

            int type = lv->items[i].type;

            if (type >= G_EMP && type <= G_NOISE)
            {
                p.gadget[type]++;
                pushFeed("Picked up a gadget");
            }
        }
    }
}

// Start a fresh heist.
void Simulation::reset(const Level& level, int lootValue)
{
    lv = &level;
    bagValue = lootValue;

    while (!feed.empty())
        feed.dequeue();

    // GameState contains only simple runtime values.
    std::memset(&st, 0, sizeof(GameState));

    st.status = S_PLAYING;

    st.p.room = level.startRoom;
    st.p.transitTo = -1;

    // Initialize every guard at the beginning of its patrol.
    for (int i = 0; i < level.nGuards; i++)
    {
        st.g[i].mode = GM_PATROL;
        st.g[i].phase = 0;
        st.g[i].room = level.guards[i].loop.at(0);
    }

    collect(st.p.room);
    refreshForecast();

    pushFeed("Heist started");
}

// Recalculate predicted guard positions from the current tick onward.
void Simulation::refreshForecast()
{
    if (lv == nullptr)
        return;

    for (int i = 0; i < lv->nGuards; i++)
    {
        GuardRuntime guard = st.g[i];

        for (int t = st.tick; t < TICK_CAP; t++)
        {
            fc[i][t] = guard.room;

            if (t + 1 < TICK_CAP)
                advanceGuard(*lv, i, guard, t);
        }
    }
}

// IForecast: number of guards.
int Simulation::nGuards() const
{
    return lv == nullptr ? 0 : lv->nGuards;
}

// IForecast: number of cameras.
int Simulation::nCameras() const
{
    return lv == nullptr ? 0 : lv->nCameras;
}

// IForecast: predicted guard position at a particular tick.
int Simulation::guardRoomAt(int guard, int tick) const
{
    if (lv == nullptr ||
        guard < 0 || guard >= lv->nGuards ||
        tick < st.tick || tick >= TICK_CAP)
        return -1;

    return fc[guard][tick];
}

// IForecast: check whether a camera watches a room at a particular tick.
bool Simulation::cameraCovers(int camera, int room, int tick) const
{
    if (lv == nullptr ||
        camera < 0 || camera >= lv->nCameras ||
        room < 0 || room >= lv->nRooms ||
        tick < 0 || tick < st.empUntil)
        return false;

    const CameraDef& cd = lv->cameras[camera];

    if (cd.dwell <= 0 || cd.nViews <= 0)
        return false;

    int view = (tick / cd.dwell) % cd.nViews;

    for (int i = 0; i < cd.viewCount[view]; i++)
    {
        if (cd.viewRooms[view][i] == room)
            return true;
    }

    return false;
}

// Advance the simulation by one tick.
bool Simulation::step(const PlayerAction& action)
{
    if (lv == nullptr || st.status != S_PLAYING)
        return false;

    const Level& level = *lv;
    PlayerState& p = st.p;

    int t = st.tick;
    bool legal = true;

    int to = -1;
    int fromRoom = p.room;
    int moveTicks = 0;
    int moveNoise = 0;
    int arrived = -1;

    // Remember guard positions before they move.
    int previousGuardRoom[MAX_GUARDS];

    for (int i = 0; i < level.nGuards; i++)
        previousGuardRoom[i] = st.g[i].room;

    // Noise generated during this tick.
    ArrayQueue<NoiseEvent> noiseQueue(8);

    // -------------------------------------------------
    // 1. Start a new player action if not already busy.
    // -------------------------------------------------

    if (p.transitLeft == 0 && p.crackLeft == 0)
    {
        if (action.type == A_MOVE)
        {
            const Edge* edge = findEdge(level, p.room, action.arg);

            // Locked corridors require their corresponding key.
            if (edge != nullptr && edge->kind == E_LOCKED)
            {
                int keyId = edge->keyId;

                if (keyId < 1 || keyId > MAX_KEYS ||
                    !(p.keyMask & (1 << (keyId - 1))))
                    edge = nullptr;
            }

            if (edge == nullptr || edge->ticks < 1)
            {
                legal = false;
            }
            else
            {
                to = action.arg;
                moveTicks = edge->ticks;
                moveNoise = edge->noise;
            }
        }
        else if (action.type == A_CRACK)
        {
            if (p.room == level.vaultRoom && !p.cracked &&
                level.crackTicks > 0)
            {
                p.crackLeft = level.crackTicks;
            }
            else
            {
                legal = false;
            }
        }
        else if (action.type == A_EMP)
        {
            if (p.gadget[G_EMP] > 0)
            {
                p.gadget[G_EMP]--;

                st.empUntil = t + 1 + EMP_TICKS;

                pushFeed("EMP: cameras are down");
            }
            else
            {
                legal = false;
            }
        }
        else if (action.type == A_DISGUISE)
        {
            if (p.gadget[G_DISGUISE] > 0)
            {
                p.gadget[G_DISGUISE]--;

                p.disguiseUntil = t + 1 + DISGUISE_TICKS;

                pushFeed("Disguise on");
            }
            else
            {
                legal = false;
            }
        }
        else if (action.type == A_NOISE)
        {
            bool inRange =
                action.arg >= 0 &&
                action.arg < level.nRooms &&
                level.hop[p.room][action.arg] >= 0 &&
                level.hop[p.room][action.arg] <= 2;

            if (p.gadget[G_NOISE] > 0 && inRange)
            {
                p.gadget[G_NOISE]--;

                noiseQueue.enqueue(NoiseEvent{action.arg, 3});
            }
            else
            {
                legal = false;
            }
        }
        else if (action.type != A_WAIT)
        {
            legal = false;
        }
    }

    // -------------------------------------------------
    // 2. Progress vault cracking.
    // -------------------------------------------------

    if (p.crackLeft > 0)
    {
        p.crackLeft--;

        if (p.crackLeft == 0)
        {
            p.cracked = 1;
            st.lootValue = bagValue;

            pushFeed("Vault cracked");
        }
    }

    // -------------------------------------------------
    // 3. Progress vent travel or normal movement.
    // -------------------------------------------------

    if (p.transitLeft > 0)
    {
        p.transitLeft--;

        if (p.transitLeft == 0)
            arrived = p.transitTo;
    }
    else if (to >= 0)
    {
        if (moveTicks > 1)
        {
            p.transitTo = to;
            p.transitLeft = moveTicks - 1;
        }
        else
        {
            arrived = to;
        }
    }

    // -------------------------------------------------
    // 4. Move all guards forward by one tick.
    // -------------------------------------------------

    for (int i = 0; i < level.nGuards; i++)
        advanceGuard(level, i, st.g[i], t);

    // Advance the global clock.
    st.tick = t + 1;

    // -------------------------------------------------
    // 5. Handle player arrival and collect items.
    // -------------------------------------------------

    if (arrived >= 0)
    {
        p.room = arrived;

        collect(arrived);

        // Corridors can generate noise when traversed.
        if (moveNoise > 0)
            noiseQueue.enqueue(NoiseEvent{arrived, moveNoise});
    }

    // -------------------------------------------------
    // 6. Process noise and trigger guard investigations.
    // -------------------------------------------------

    while (!noiseQueue.empty())
    {
        NoiseEvent event = noiseQueue.dequeue();

        bool someoneHeard = false;

        for (int i = 0; i < level.nGuards; i++)
        {
            int distance = level.hop[st.g[i].room][event.room];

            if (distance >= 0 &&
                distance <= event.loud &&
                st.g[i].mode == GM_PATROL)
            {
                hearNoise(level, i, st.g[i],
                          st.tick, event.room);

                someoneHeard = true;
            }
        }

        if (someoneHeard)
            pushFeed("A guard heard something");
    }

    // -------------------------------------------------
    // 7. Resolve guard detection.
    // -------------------------------------------------

    bool inTransit = p.transitLeft > 0;
    bool disguised = st.tick < p.disguiseUntil;

    if (!inTransit && !disguised)
    {
        for (int i = 0; i < level.nGuards; i++)
        {
            // Same-room detection.
            if (st.g[i].room == p.room)
                st.status = S_CAUGHT;

            // Swap detection: player and guard cross paths.
            if (arrived >= 0 &&
                moveTicks == 1 &&
                previousGuardRoom[i] == arrived &&
                st.g[i].room == fromRoom)
            {
                st.status = S_CAUGHT;
            }
        }

        if (st.status == S_CAUGHT)
            pushFeed("Caught by a guard");
    }

    // -------------------------------------------------
    // 8. Resolve camera detection and lockdown.
    // -------------------------------------------------

    if (st.status == S_PLAYING && !inTransit)
    {
        for (int c = 0; c < level.nCameras; c++)
        {
            if (cameraCovers(c, p.room, st.tick))
            {
                st.alert++;
                st.alertsRaised++;

                pushFeed("A camera spotted you");

                // One alert increase per tick.
                break;
            }
        }

        if (st.alert >= ALERT_LIMIT)
        {
            st.status = S_LOCKDOWN;
            pushFeed("Lockdown!");
        }
    }

    // -------------------------------------------------
    // 9. Check victory or timeout.
    // -------------------------------------------------

    if (st.status == S_PLAYING &&
        p.room == level.exitRoom &&
        p.cracked &&
        p.transitLeft == 0)
    {
        st.status = S_WON;

        st.score = st.lootValue
                   - 5 * st.tick
                   - 100 * st.alertsRaised;

        if (st.alertsRaised == 0)
            st.score += 200;

        pushFeed("Escaped!");
    }
    else if (st.status == S_PLAYING &&
             st.tick >= level.maxTicks)
    {
        st.status = S_TIMEOUT;
        pushFeed("Time ran out");
    }

    // Update the planner's view of future guard positions.
    refreshForecast();

    return legal;
}