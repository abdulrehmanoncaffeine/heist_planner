// OWNER: M1. Time-expanded Dijkstra planner.
// Idea: the search runs on states (room, tick, keyMask, cracked) instead of rooms, so waiting, hiding and detouring become ordinary edges.
// Outside the lab manuals (justified): a binary heap (MinHeap, own code) as the frontier; a bit mask for the keycards held.
// A plain "int*" block indexed by arithmetic is used for the state tables (lab 1, section 1.3.2.1: single pointer method).
#include <iostream>
#include "core/Planner.h"
#include "ds/MinHeap.h"

const int INF = 1000000000;

// Heap entry: smaller cost first
struct PQItem
{
    int cost, room, t, mask, cr;

    bool operator<(const PQItem& o) const
    {
        return cost < o.cost;
    }
};

// How we reached a state; how: 0 wait, 1 move, 2 crack, -1 start
struct Prev
{
    short room, t, mask, cr, how;
};

// Search tables and heap for one planStealth call.
struct Search
{
    int* dist;
    Prev* prv;
    int nTicks, maxTicks;
    MinHeap<PQItem> pq;

    // Flat index of state (r, t, m, c). O(1)
    int idx(int r, int t, int m, int c) const
    {
        return ((r * nTicks + t) * MAX_MASK + m) * 2 + c;
    }

    // If state (r,t,m,c) is reachable more cheaply through 'from', records it and pushes it on the heap. O(log S)
    void relax(const PQItem& from, int r, int t, int m, int c, int cost, short how)
    {
        if (t > maxTicks)
            return;
        int i = idx(r, t, m, c);
        if (cost < dist[i])
        {
            dist[i] = cost;
            prv[i] = Prev{(short)from.room, (short)from.t, (short)from.mask, (short)from.cr, how};
            pq.push(PQItem{cost, r, t, m, c});
        }
    }
};

// Tries the three transitions (wait, move, crack) from state s and relaxes every legal new state. O((degree + 2) log S)
static void expand(const Level& lv, const DangerMap& dm, Search& sr, const PQItem& s)
{
    if (!dm.seen[s.room][s.t + 1])
        sr.relax(s, s.room, s.t + 1, s.mask, s.cr, s.cost + 1, 0); // wait
    // Move
    for (LNode<Edge>* n = lv.adj[s.room].head(); n != NULL; n = n->next)
    {
        const Edge& e = n->data;
        int nt = s.t + e.ticks;
        if (e.kind == E_LOCKED && !(s.mask & (1 << (e.keyId - 1))))
            continue; // no key for this door
        if (nt > lv.maxTicks || dm.seen[e.to][nt])
            continue; // guard or camera at arrival (vent: middle tick is invisible)
        if (e.ticks == 1 && dm.crosses(s.room, e.to, s.t))
            continue; // swap rule
        if (e.noise > 0 && dm.heard(lv, e.to, e.noise, nt))
            continue; // a guard would hear it
        sr.relax(s, e.to, nt, s.mask | lv.keyBitAt[e.to], s.cr, s.cost + e.ticks + NOISE_W * e.noise + e.risk, 1);
    }
    // Crack: vault must stay safe for the whole window
    if (s.room == lv.vaultRoom && s.cr == 0 && s.t + lv.crackTicks <= lv.maxTicks)
    {
        bool safe = true;
        for (int k = 1; k <= lv.crackTicks; k++)
            if (dm.seen[s.room][s.t + k])
                safe = false;
        if (safe)
            sr.relax(s, s.room, s.t + lv.crackTicks, s.mask, 1, s.cost + lv.crackTicks, 2);
    }
}

// Finds the cheapest safe schedule from (room0, t0, mask0, cracked0) to the exit with the vault cracked. O(S (d + 2) log S), S = R (T+1) 8 * 2
Plan planStealth(const Level& lv, const DangerMap& dm, int room0, int t0, int mask0, int cracked0)
{
    Plan best;
    best.ok = false;
    best.nSteps = 0;
    best.totalCost = 0;
    best.endTick = -1;
    if (room0 < 0 || room0 >= lv.nRooms || t0 < 0 || t0 > lv.maxTicks || mask0 < 0 || mask0 >= MAX_MASK || (cracked0 != 0 && cracked0 != 1))
        return best; // impossible start state
    if (dm.seen[room0][t0])
        return best; // already standing in danger
    Search sr;
    sr.nTicks = lv.maxTicks + 1;
    sr.maxTicks = lv.maxTicks;
    int total = lv.nRooms * sr.nTicks * MAX_MASK * 2;
    sr.dist = new int[total];
    sr.prv = new Prev[total];
    for (int i = 0; i < total; i++)
        sr.dist[i] = INF; // reset the table on every call
    int s0 = sr.idx(room0, t0, mask0, cracked0);
    sr.dist[s0] = 0;
    sr.prv[s0].how = -1;
    sr.pq.push(PQItem{0, room0, t0, mask0, cracked0});
    PQItem goal;
    bool found = false;
    while (!sr.pq.empty())
    {
        PQItem s = sr.pq.pop();
        if (s.cost > sr.dist[sr.idx(s.room, s.t, s.mask, s.cr)])
            continue; // stale heap entry
        // The first goal popped is optimal
        if (s.room == lv.exitRoom && s.cr == 1)
        {
            goal = s;
            found = true;
            break;
        }
        expand(lv, dm, sr, s);
    }
    // Walk prev from the goal back to the start, then reverse
    if (found)
    {
        PlanStep rev[MAX_TICKS + 4];
        int n = 0;
        PQItem cur = goal;
        while (!(cur.room == room0 && cur.t == t0 && cur.mask == mask0 && cur.cr == cracked0))
        {
            Prev p = sr.prv[sr.idx(cur.room, cur.t, cur.mask, cur.cr)];
            ActionType act = A_CRACK; // how == 2
            if (p.how == 0)
                act = A_WAIT;
            else if (p.how == 1)
                act = A_MOVE;
            rev[n++] = PlanStep{p.t, act, cur.room}; // the step starts at the previous tick and ends in cur.room (same room for WAIT and CRACK)
            cur = PQItem{0, p.room, p.t, p.mask, p.cr};
        }
        for (int i = 0; i < n; i++)
            best.steps[i] = rev[n - 1 - i];
        best.nSteps = n;
        best.ok = true;
        best.totalCost = goal.cost;
        best.endTick = goal.t;
    }
    delete[] sr.dist;
    delete[] sr.prv;
    return best;
}

// Prints a plan in the console format of guide section 5. O(steps)
void printPlan(const Level& lv, const Plan& p)
{
    if (!p.ok)
    {
        std::cout << "NO SAFE ROUTE" << std::endl;
        return;
    }
    std::cout << "PLAN OK cost=" << p.totalCost << " endTick=" << p.endTick << std::endl;
    for (int i = 0; i < p.nSteps; i++)
    {
        std::cout << "t" << p.steps[i].tick << " ";
        if (p.steps[i].act == A_WAIT)
            std::cout << "WAIT";
        else if (p.steps[i].act == A_MOVE)
            std::cout << "MOVE -> " << lv.rooms[p.steps[i].toRoom].name;
        else
            std::cout << "CRACK";
        std::cout << std::endl;
    }
}
