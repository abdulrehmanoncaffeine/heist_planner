#include "sim/Simulation.h"
#include "ds/LinkedQueue.h"

// Find the shortest path between two rooms using BFS.
// Vents are excluded because guards cannot travel through them.
// Returns the number of rooms in the path, or 0 if unreachable.
int bfsPath(const Level& lv, int from, int to, int* out)
{
    if (out == nullptr ||
        from < 0 || from >= lv.nRooms ||
        to < 0 || to >= lv.nRooms)
        return 0;

    int parent[MAX_ROOMS];

    for (int i = 0; i < lv.nRooms; i++)
        parent[i] = -2;

    LinkedQueue<int> q;

    q.enqueue(from);
    parent[from] = -1;

    while (!q.empty())
    {
        int u = q.dequeue();

        if (u == to)
            break;

        for (LNode<Edge>* e = lv.adj[u].head();
             e != nullptr;
             e = e->next)
        {
            int v = e->data.to;

            if (e->data.kind == E_VENT || parent[v] != -2)
                continue;

            parent[v] = u;
            q.enqueue(v);
        }
    }

    if (parent[to] == -2)
        return 0;

    int temp[MAX_ROOMS];
    int count = 0;

    for (int v = to; v != -1; v = parent[v])
        temp[count++] = v;

    for (int i = 0; i < count; i++)
        out[i] = temp[count - 1 - i];

    return count;
}

// Move a guard forward by one simulation tick.
void advanceGuard(const Level& lv, int guardIndex,
                  GuardRuntime& g, int now)
{
    const CircularList<int>& loop = lv.guards[guardIndex].loop;
    int n = loop.size();

    if (n <= 0)
        return;

    // Normal patrol movement.
    if (g.mode == GM_PATROL)
    {
        g.room = loop.at(now + 1 + g.phase);
        return;
    }

    // Continue investigating the noise location.
    if (g.mode == GM_INVESTIGATE)
    {
        if (g.pathPos < g.pathLen - 1)
        {
            g.pathPos++;
            g.room = g.path[g.pathPos];
            return;
        }

        // Stay at the investigation location for two ticks.
        if (g.lingerLeft > 0)
        {
            g.lingerLeft--;
            return;
        }

        // Investigation finished. Calculate the return path.
        g.pathLen = bfsPath(lv, g.room,
                            loop.at(g.leaveIdx), g.path);

        g.pathPos = 0;
        g.mode = GM_RETURN;

        // Start walking back on the next tick.
        return;
    }

    // Walk back to the patrol loop.
    if (g.mode == GM_RETURN)
    {
        if (g.pathLen <= 0)
        {
            g.mode = GM_PATROL;
            g.phase = 0;
            return;
        }

        if (g.pathPos < g.pathLen - 1)
        {
            g.pathPos++;
            g.room = g.path[g.pathPos];
        }

        // Once back on the loop, resume its correct position.
        if (g.pathPos >= g.pathLen - 1)
        {
            g.mode = GM_PATROL;
            g.phase = (((g.leaveIdx - (now + 1)) % n) + n) % n;
        }
    }
}

// A guard hears noise and leaves its patrol to investigate.
void hearNoise(const Level& lv, int guardIndex,
               GuardRuntime& g, int now, int noiseRoom)
{
    // Guards already investigating or returning ignore new noise.
    if (g.mode != GM_PATROL)
        return;

    int n = lv.guards[guardIndex].loop.size();

    if (n <= 0)
        return;

    // Remember where the guard should resume its patrol.
    g.leaveIdx = (((now + g.phase) % n) + n) % n;

    // Calculate the shortest route to the noise.
    g.pathLen = bfsPath(lv, g.room, noiseRoom, g.path);
    g.pathPos = 0;

    if (g.pathLen == 0)
        return;

    g.mode = GM_INVESTIGATE;
    g.lingerLeft = 2;
}