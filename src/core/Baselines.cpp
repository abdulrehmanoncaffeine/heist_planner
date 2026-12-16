// OWNER: M1. The two baselines behind the Compare button, and firstCatchTick.
#include "core/Planner.h"
#include "ds/LinkedQueue.h"
#include "ds/MinHeap.h"

// Heap entry for the static Dijkstra
struct RoomItem
{
    int cost, room;

    bool operator<(const RoomItem& o) const
    {
        return cost < o.cost;
    }
};

// Static cost of crossing one corridor: ticks + NOISE_W * noise + risk. O(1)
static int edgeCost(const Edge& e)
{
    return e.ticks + NOISE_W * e.noise + e.risk;
}

// Copies the parent chain from 'to' back to the start room into path (start -> to). Returns the room count, 0 if unreachable. O(R)
static int pathFromParents(const int* parent, bool reached, int to, int* path)
{
    if (!reached)
        return 0;
    int tmp[MAX_ROOMS], n = 0;
    for (int v = to; v != -1; v = parent[v])
        tmp[n++] = v; // the start room is the only room whose parent is -1
    for (int i = 0; i < n; i++)
        path[i] = tmp[n - 1 - i];
    return n;
}

// Fewest corridors from 'from' to 'to' over every corridor kind (BFS with a linked queue). O(R + E)
static int legBFS(const Level& lv, int from, int to, int* path)
{
    int parent[MAX_ROOMS];
    bool visited[MAX_ROOMS];
    for (int i = 0; i < lv.nRooms; i++)
    {
        parent[i] = -1;
        visited[i] = false;
    }
    LinkedQueue<int> q;
    visited[from] = true;
    q.enqueue(from);
    while (!q.empty())
    {
        int u = q.dequeue();
        for (LNode<Edge>* e = lv.adj[u].head(); e != NULL; e = e->next)
            if (!visited[e->data.to])
            {
                visited[e->data.to] = true;
                parent[e->data.to] = u;
                q.enqueue(e->data.to);
            }
    }
    return pathFromParents(parent, visited[to], to, path);
}

// Lowest static cost from 'from' to 'to' (Dijkstra with the heap, stale entries skipped). O((R + E) log R)
static int legDijkstra(const Level& lv, int from, int to, int* path)
{
    int dist[MAX_ROOMS], parent[MAX_ROOMS];
    for (int i = 0; i < lv.nRooms; i++)
    {
        dist[i] = 1000000000;
        parent[i] = -1;
    }
    MinHeap<RoomItem> pq;
    dist[from] = 0;
    pq.push(RoomItem{0, from});
    while (!pq.empty())
    {
        RoomItem c = pq.pop();
        if (c.cost > dist[c.room])
            continue;
        for (LNode<Edge>* e = lv.adj[c.room].head(); e != NULL; e = e->next)
        {
            int nc = c.cost + edgeCost(e->data);
            if (nc < dist[e->data.to])
            {
                dist[e->data.to] = nc;
                parent[e->data.to] = c.room;
                pq.push(RoomItem{nc, e->data.to});
            }
        }
    }
    return pathFromParents(parent, dist[to] < 1000000000, to, path);
}

// Appends one MOVE step per corridor of 'path', advancing t by each corridor's ticks and adding its static cost. False if the plan array would overflow. O(n * degree)
static bool addMoves(Plan& p, const Level& lv, const int* path, int n, int& t)
{
    for (int i = 1; i < n; i++)
    {
        if (p.nSteps >= MAX_TICKS + 4)
            return false;
        int ticks = 1, cost = 1;
        for (LNode<Edge>* e = lv.adj[path[i - 1]].head(); e != NULL; e = e->next)
            if (e->data.to == path[i])
            {
                ticks = e->data.ticks;
                cost = edgeCost(e->data);
            }
        p.steps[p.nSteps++] = PlanStep{t, A_MOVE, path[i]};
        t += ticks;
        p.totalCost += cost;
    }
    return true;
}

// Builds start -> vault -> crack -> exit using BFS or Dijkstra legs. O(leg cost)
static Plan buildStaticPlan(const Level& lv, int room0, int t0, int cracked0, bool useDijkstra)
{
    Plan p;
    p.ok = false;
    p.nSteps = 0;
    p.totalCost = 0;
    p.endTick = -1;
    if (room0 < 0 || room0 >= lv.nRooms)
        return p;
    int path[MAX_ROOMS], n, t = t0, cur = room0;
    if (cracked0 == 0)
    {
        if (useDijkstra)
            n = legDijkstra(lv, cur, lv.vaultRoom, path);
        else
            n = legBFS(lv, cur, lv.vaultRoom, path);
        if (n == 0 || !addMoves(p, lv, path, n, t) || p.nSteps >= MAX_TICKS + 4)
            return p;
        cur = lv.vaultRoom;
        p.steps[p.nSteps++] = PlanStep{t, A_CRACK, cur};
        t += lv.crackTicks;
        p.totalCost += lv.crackTicks;
    }
    if (useDijkstra)
        n = legDijkstra(lv, cur, lv.exitRoom, path);
    else
        n = legBFS(lv, cur, lv.exitRoom, path);
    if (n == 0 || !addMoves(p, lv, path, n, t))
        return p;
    p.ok = true;
    p.endTick = t;
    return p;
}

// Plain BFS baseline: fewest rooms, ignores time, guards, cameras and keys. O(R + E)
Plan planBFS(const Level& lv, int room0, int t0, int cracked0)
{
    return buildStaticPlan(lv, room0, t0, cracked0, false);
}

// Plain Dijkstra baseline: lowest static cost, ignores time, guards, cameras and keys. O((R + E) log R)
Plan planPlainDijkstra(const Level& lv, int room0, int t0, int cracked0)
{
    return buildStaticPlan(lv, room0, t0, cracked0, true);
}

// Replays a plan and returns the first tick where a rule breaks (danger at arrival or during the crack, swap rule, noise heard,
// locked door, missing corridor, crack outside the vault, running past maxTicks), or -1 if the plan is safe. O(steps * (G + degree))
int firstCatchTick(const Level& lv, const DangerMap& dm, const Plan& p, int room0, int t0, int mask0)
{
    if (room0 < 0 || room0 >= lv.nRooms || t0 < 0 || t0 > lv.maxTicks)
        return t0; // invalid start: nothing can be checked
    int room = room0, t = t0, mask = mask0;
    for (int i = 0; i < p.nSteps; i++)
    {
        const PlanStep& s = p.steps[i];
        if (s.act == A_WAIT)
        {
            t++;
            if (t > lv.maxTicks)
                return t; // out of time (also keeps every index inside the danger map)
            if (dm.seen[room][t])
                return t;
        }
        else if (s.act == A_MOVE)
        {
            const Edge* e = NULL;
            for (LNode<Edge>* n = lv.adj[room].head(); n != NULL; n = n->next)
                if (n->data.to == s.toRoom)
                    e = &n->data;
            if (e == NULL)
                return t; // no such corridor
            if (e->kind == E_LOCKED && !(mask & (1 << (e->keyId - 1))))
                return t; // locked and no key
            int nt = t + e->ticks;
            if (nt > lv.maxTicks)
                return lv.maxTicks + 1; // out of time
            if (dm.seen[s.toRoom][nt])
                return nt;
            if (e->ticks == 1 && dm.crosses(room, s.toRoom, t))
                return t + 1;
            if (e->noise > 0 && dm.heard(lv, s.toRoom, e->noise, nt))
                return nt;
            room = s.toRoom;
            t = nt;
            mask |= lv.keyBitAt[room];
        }
        else if (s.act == A_CRACK)
        {
            if (room != lv.vaultRoom)
                return t; // cracking is only possible in the vault
            if (t + lv.crackTicks > lv.maxTicks)
                return lv.maxTicks + 1; // out of time
            for (int k = 1; k <= lv.crackTicks; k++)
                if (dm.seen[room][t + k])
                    return t + k;
            t += lv.crackTicks;
        }
    }
    return -1;
}
