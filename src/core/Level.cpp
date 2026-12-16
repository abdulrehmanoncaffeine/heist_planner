// OWNER: M1. Level loader, validator, hop table, key bits, index and level file writing.
// Library use beyond the lab manuals (justified): <fstream>/<sstream> are needed because the guidelines require file handling
// and the manuals never show it. std::string is used as glue only. No STL containers are used.
#include <fstream>
#include <sstream>
#include <cstdlib>
#include "core/Level.h"
#include "ds/LinkedQueue.h"

// Resets every count and frees every list so a Level can be loaded again. O(R + E)
void clearLevel(Level& lv)
{
    lv.title = "";
    lv.maxTicks = 0;
    lv.crackTicks = 0;
    lv.bagCapacity = 0;
    lv.nRooms = 0;
    lv.startRoom = -1;
    lv.vaultRoom = -1;
    lv.exitRoom = -1;
    lv.nGuards = 0;
    lv.nCameras = 0;
    lv.nKeys = 0;
    lv.nItems = 0;
    lv.nLoot = 0;
    for (int i = 0; i < MAX_ROOMS; i++)
    {
        lv.adj[i].clear();
        lv.keyBitAt[i] = 0;
        for (int j = 0; j < MAX_ROOMS; j++)
            lv.hop[i][j] = -1;
    }
    for (int g = 0; g < MAX_GUARDS; g++)
        lv.guards[g].loop.clear();
}

// Reads a level file token by token and remembers the line number of the last token, so errors can name the line.
struct Reader
{
    std::ifstream file;
    std::istringstream words;
    int lineNo;
    int tokLine;
    std::string err;
    int roomsLine, edgesLine, guardsLine, camerasLine, keysLine; // header lines, used by whole-level validation rules

    // Starts before line 1 with no error. O(1)
    Reader() : lineNo(0), tokLine(0), roomsLine(0), edgesLine(0), guardsLine(0), camerasLine(0), keysLine(0) {}

    // Gets the next whitespace-separated token, skipping blank and # lines. O(length of token)
    bool nextToken(std::string& w)
    {
        while (true)
        {
            if (words >> w)
            {
                tokLine = lineNo;
                return true;
            }
            std::string ln;
            if (!std::getline(file, ln))
                return false;
            lineNo++;
            size_t p = ln.find_first_not_of(" \t\r");
            if (p == std::string::npos || ln[p] == '#')
                continue; // blank line or comment
            words.clear(); // reset the end-of-line state before loading the new line
            words.str(ln);
        }
    }

    // Records the first error only, as "line N: message". O(1)
    bool failAt(int line, const std::string& m)
    {
        if (err.empty())
            err = "line " + std::to_string(line) + ": " + m;
        return false;
    }

    // Fails on the line of the last token read. O(1)
    bool fail(const std::string& m)
    {
        return failAt(tokLine, m);
    }

    // Reads a word. O(1)
    bool str(std::string& out)
    {
        if (!nextToken(out))
            return fail("unexpected end of file");
        return true;
    }

    // Reads an integer, rejecting anything that is not a whole number. O(1)
    bool num(int& out)
    {
        std::string s;
        if (!str(s))
            return false;
        char* e;
        long v = strtol(s.c_str(), &e, 10);
        if (*e != 0)
            return fail("expected a number but found " + s);
        if (v < -1000000 || v > 1000000)
            return fail("number out of range: " + s); // keeps the cast to int safe
        out = (int)v;
        return true;
    }

    // Reads a word that must equal k (a section keyword). O(1)
    bool key(const char* k)
    {
        std::string s;
        if (!str(s))
            return false;
        if (s != k)
            return fail(std::string("expected ") + k + " but found " + s);
        return true;
    }
};

// True if a guard may walk a -> b: same room (a pause) or a non-vent corridor (rule 5). O(degree of a)
static bool joined(const Level& lv, int a, int b)
{
    if (a == b)
        return true;
    for (LNode<Edge>* e = lv.adj[a].head(); e != NULL; e = e->next)
        if (e->data.to == b && e->data.kind != E_VENT)
            return true;
    return false;
}

// Reads "ROOMS n" and n room lines (rules 1 and 9). O(R^2) because of the unique-name check
static bool parseRooms(Reader& r, Level& lv)
{
    int n;
    if (!r.key("ROOMS"))
        return false;
    r.roomsLine = r.tokLine;
    if (!r.num(n))
        return false;
    if (n < 2 || n > MAX_ROOMS)
        return r.fail("ROOMS must be 2 to 64");
    for (int i = 0; i < n; i++)
    {
        int id, x, y;
        std::string name, type;
        if (!r.num(id) || !r.str(name) || !r.str(type) || !r.num(x) || !r.num(y))
            return false;
        if (id != i)
            return r.fail("room ids must run 0, 1, 2 ... in order");
        for (int k = 0; k < i; k++)
            if (lv.rooms[k].name == name)
                return r.fail("duplicate room name " + name);
        if (x < 60 || x > 840 || y < 80 || y > 640)
            return r.fail("room position must be x 60..840 and y 80..640");
        Room& rm = lv.rooms[i];
        rm.id = i;
        rm.name = name;
        rm.x = x;
        rm.y = y;
        if (type == "NORMAL")
            rm.type = R_NORMAL;
        else if (type == "START")
            rm.type = R_START;
        else if (type == "VAULT")
            rm.type = R_VAULT;
        else if (type == "EXIT")
            rm.type = R_EXIT;
        else
            return r.fail("unknown room type " + type);
    }
    lv.nRooms = n;
    return true;
}

// Reads "EDGES m" and m corridor lines; stores each corridor once per direction (rules 3 and 4). O(E * degree)
static bool parseEdges(Reader& r, Level& lv)
{
    int m;
    if (!r.key("EDGES"))
        return false;
    r.edgesLine = r.tokLine;
    if (!r.num(m))
        return false;
    if (m < 0)
        return r.fail("EDGES must not be negative");
    for (int i = 0; i < m; i++)
    {
        int a, b, ticks, noise, risk, keyId;
        std::string kind;
        if (!r.num(a) || !r.num(b) || !r.str(kind) || !r.num(ticks) || !r.num(noise) || !r.num(risk) || !r.num(keyId))
            return false;
        if (a < 0 || b < 0 || a >= lv.nRooms || b >= lv.nRooms || a == b)
            return r.fail("bad corridor endpoints");
        for (LNode<Edge>* e = lv.adj[a].head(); e != NULL; e = e->next)
            if (e->data.to == b)
                return r.fail("two rooms are joined twice");
        EdgeKind k = E_DOOR;
        if (kind == "VENT")
            k = E_VENT;
        else if (kind == "LOCKED")
            k = E_LOCKED;
        else if (kind != "DOOR")
            return r.fail("unknown corridor kind " + kind);
        if (noise < 0 || noise > 3)
            return r.fail("noise must be 0 to 3");
        if (risk < 0)
            return r.fail("risk must not be negative (the planner needs positive costs)"); // ADDITION: negative cost would break Dijkstra
        if (k == E_DOOR && ticks != 1)
            return r.fail("DOOR must take 1 tick");
        if (k == E_LOCKED && (ticks != 1 || keyId < 1 || keyId > MAX_KEYS))
            return r.fail("LOCKED must take 1 tick and have keyId 1 to 3");
        if (k == E_VENT && (ticks != 2 || noise != 0 || keyId != 0))
            return r.fail("VENT must take 2 ticks, noise 0 and keyId 0");
        lv.adj[a].push_back(Edge{b, k, ticks, noise, risk, keyId});
        lv.adj[b].push_back(Edge{a, k, ticks, noise, risk, keyId});
    }
    return true;
}

// Reads "GUARDS g" and each patrol loop; checks rule 5 (every consecutive pair, including last to first, is connected). O(sum of loop lengths * degree)
static bool parseGuards(Reader& r, Level& lv)
{
    int g;
    if (!r.key("GUARDS"))
        return false;
    r.guardsLine = r.tokLine;
    if (!r.num(g))
        return false;
    if (g < 0 || g > MAX_GUARDS)
        return r.fail("GUARDS must be 0 to 8");
    for (int i = 0; i < g; i++)
    {
        int id, len;
        if (!r.num(id) || !r.num(len))
            return false;
        if (id != i)
            return r.fail("guard ids must run 0, 1, 2 ... in order");
        if (len < 2)
            return r.fail("a loop needs at least 2 rooms");
        int first = -1, prev = -1;
        for (int k = 0; k < len; k++)
        {
            int room;
            if (!r.num(room))
                return false;
            if (room < 0 || room >= lv.nRooms)
                return r.fail("loop room does not exist");
            if (k > 0 && !joined(lv, prev, room))
                return r.fail("guard " + std::to_string(i) + " loop " + std::to_string(prev) + "->" + std::to_string(room) + " not connected");
            if (k == 0)
                first = room;
            lv.guards[i].loop.push_back(room);
            prev = room;
        }
        if (!joined(lv, prev, first))
            return r.fail("guard " + std::to_string(i) + " loop " + std::to_string(prev) + "->" + std::to_string(first) + " not connected");
    }
    lv.nGuards = g;
    return true;
}

// Reads "CAMERAS c" and each camera: id, dwell, view count, then each view as a room list (rule 6). O(total view rooms)
static bool parseCameras(Reader& r, Level& lv)
{
    int c;
    if (!r.key("CAMERAS"))
        return false;
    r.camerasLine = r.tokLine;
    if (!r.num(c))
        return false;
    if (c < 0 || c > MAX_CAMERAS)
        return r.fail("CAMERAS must be 0 to 8");
    for (int i = 0; i < c; i++)
    {
        int id, dwell, nViews;
        if (!r.num(id) || !r.num(dwell) || !r.num(nViews))
            return false;
        if (id != i)
            return r.fail("camera ids must run 0, 1, 2 ... in order");
        if (dwell < 1)
            return r.fail("camera dwell must be at least 1");
        if (nViews < 1 || nViews > MAX_VIEWS)
            return r.fail("a camera needs 1 to 8 views");
        CameraDef& cd = lv.cameras[i];
        cd.dwell = dwell;
        cd.nViews = nViews;
        for (int v = 0; v < nViews; v++)
        {
            int k;
            if (!r.num(k))
                return false;
            if (k < 0 || k > MAX_VIEW_ROOMS)
                return r.fail("a view covers 0 to 16 rooms");
            cd.viewCount[v] = k;
            for (int j = 0; j < k; j++)
            {
                int room;
                if (!r.num(room))
                    return false;
                if (room < 0 || room >= lv.nRooms)
                    return r.fail("view room does not exist");
                cd.viewRooms[v][j] = room;
            }
        }
    }
    lv.nCameras = c;
    return true;
}

// Reads "KEYS k" and each key (keyId room), then checks rule 7: every LOCKED corridor's key exists. O(k + E)
static bool parseKeys(Reader& r, Level& lv)
{
    int k;
    if (!r.key("KEYS"))
        return false;
    r.keysLine = r.tokLine;
    if (!r.num(k))
        return false;
    if (k < 0 || k > MAX_KEYS)
        return r.fail("KEYS must be 0 to 3");
    for (int i = 0; i < k; i++)
    {
        int keyId, room;
        if (!r.num(keyId) || !r.num(room))
            return false;
        if (keyId < 1 || keyId > MAX_KEYS)
            return r.fail("keyId must be 1 to 3");
        if (room < 0 || room >= lv.nRooms)
            return r.fail("key room does not exist");
        lv.keys[i] = KeyDef{keyId, room};
    }
    lv.nKeys = k;
    for (int a = 0; a < lv.nRooms; a++)
        for (LNode<Edge>* e = lv.adj[a].head(); e != NULL; e = e->next)
        {
            if (e->data.kind != E_LOCKED)
                continue;
            bool found = false;
            for (int i = 0; i < k; i++)
                if (lv.keys[i].keyId == e->data.keyId)
                    found = true;
            if (!found)
                return r.failAt(r.keysLine, "a LOCKED corridor needs key " + std::to_string(e->data.keyId) + " but KEYS does not list it");
        }
    return true;
}

// Reads "ITEMS k" and each gadget pickup (type room). O(k)
static bool parseItems(Reader& r, Level& lv)
{
    int k;
    if (!r.key("ITEMS") || !r.num(k))
        return false;
    if (k < 0 || k > MAX_ITEMS)
        return r.fail("ITEMS must be 0 to 16");
    for (int i = 0; i < k; i++)
    {
        std::string type;
        int room;
        if (!r.str(type) || !r.num(room))
            return false;
        if (type == "EMP")
            lv.items[i].type = G_EMP;
        else if (type == "DISGUISE")
            lv.items[i].type = G_DISGUISE;
        else if (type == "NOISE")
            lv.items[i].type = G_NOISE;
        else
            return r.fail("unknown gadget type " + type);
        if (room < 0 || room >= lv.nRooms)
            return r.fail("item room does not exist");
        lv.items[i].room = room;
    }
    lv.nItems = k;
    return true;
}

// Reads "LOOT n capacity" and each loot line (name value weight). O(n)
static bool parseLoot(Reader& r, Level& lv)
{
    int n, cap;
    if (!r.key("LOOT") || !r.num(n) || !r.num(cap))
        return false;
    if (n < 0 || n > MAX_LOOT)
        return r.fail("LOOT must be 0 to 16 items");
    if (cap < 0)
        return r.fail("bag capacity must not be negative");
    for (int i = 0; i < n; i++)
    {
        std::string name;
        int value, weight;
        if (!r.str(name) || !r.num(value) || !r.num(weight))
            return false;
        if (value < 0 || weight < 1)
            return r.fail("loot needs value >= 0 and weight >= 1"); // ADDITION: weight 0 would break greedy ordering
        lv.loot[i] = LootItem{name, value, weight};
    }
    lv.nLoot = n;
    lv.bagCapacity = cap;
    return true;
}

// Rules that need the whole level: one START/VAULT/EXIT (2), start safe at tick 0 (8), vault and exit reachable (10). O(R + E + C * rooms)
static bool validateWhole(Reader& r, Level& lv)
{
    int nStart = 0, nVault = 0, nExit = 0;
    for (int i = 0; i < lv.nRooms; i++)
    {
        if (lv.rooms[i].type == R_START)
        {
            nStart++;
            lv.startRoom = i;
        }
        if (lv.rooms[i].type == R_VAULT)
        {
            nVault++;
            lv.vaultRoom = i;
        }
        if (lv.rooms[i].type == R_EXIT)
        {
            nExit++;
            lv.exitRoom = i;
        }
    }
    if (nStart != 1 || nVault != 1 || nExit != 1)
        return r.failAt(r.roomsLine, "need exactly one START, one VAULT and one EXIT room");
    for (int g = 0; g < lv.nGuards; g++)
        if (lv.guards[g].loop.at(0) == lv.startRoom)
            return r.failAt(r.guardsLine, "the start room is occupied by guard " + std::to_string(g) + " at tick 0");
    for (int c = 0; c < lv.nCameras; c++)
        for (int j = 0; j < lv.cameras[c].viewCount[0]; j++)
            if (lv.cameras[c].viewRooms[0][j] == lv.startRoom)
                return r.failAt(r.camerasLine, "the start room is covered by camera " + std::to_string(c) + " at tick 0");
    bool seen[MAX_ROOMS];
    for (int i = 0; i < lv.nRooms; i++)
        seen[i] = false;
    LinkedQueue<int> q;
    seen[lv.startRoom] = true;
    q.enqueue(lv.startRoom);
    while (!q.empty())
    {
        int u = q.dequeue();
        for (LNode<Edge>* e = lv.adj[u].head(); e != NULL; e = e->next)
            if (!seen[e->data.to])
            {
                seen[e->data.to] = true;
                q.enqueue(e->data.to);
            }
    }
    if (!seen[lv.vaultRoom] || !seen[lv.exitRoom])
        return r.failAt(r.edgesLine, "the vault and the exit must both be reachable from the start");
    return true;
}

// Loads a level: tokenises, parses every section in order, validates, then fills hop and key tables. O(R(R + E)) because of computeHops
bool loadLevel(const char* path, Level& lv, std::string& err)
{
    clearLevel(lv);
    err = "";
    Reader r;
    r.file.open(path);
    if (!r.file)
    {
        err = std::string("cannot open ") + path;
        return false;
    }
    bool ok = r.key("LEVEL") && r.str(lv.title);
    ok = ok && r.key("MAXTICKS") && r.num(lv.maxTicks);
    if (ok && (lv.maxTicks < 1 || lv.maxTicks > MAX_TICKS))
        ok = r.fail("MAXTICKS must be 1 to 120");
    ok = ok && r.key("CRACK") && r.num(lv.crackTicks);
    if (ok && lv.crackTicks < 1)
        ok = r.fail("CRACK must be at least 1");
    ok = ok && parseRooms(r, lv) && parseEdges(r, lv) && parseGuards(r, lv) && parseCameras(r, lv) && parseKeys(r, lv) && parseItems(r, lv) && parseLoot(r, lv) && r.key("END");
    ok = ok && validateWhole(r, lv);
    if (!ok)
    {
        err = r.err;
        if (err.empty())
            err = "invalid level";
        return false;
    }
    computeHops(lv);
    computeKeyBits(lv);
    return true;
}

// BFS from every room over non-vent corridors; hop[s][v] = corridors between s and v, or -1. O(R(R + E)) time, O(R) extra space
void computeHops(Level& lv)
{
    for (int s = 0; s < lv.nRooms; s++)
    {
        for (int i = 0; i < lv.nRooms; i++)
            lv.hop[s][i] = -1;
        LinkedQueue<int> q;
        lv.hop[s][s] = 0;
        q.enqueue(s);
        while (!q.empty())
        {
            int u = q.dequeue();
            for (LNode<Edge>* e = lv.adj[u].head(); e != NULL; e = e->next)
            {
                if (e->data.kind == E_VENT || lv.hop[s][e->data.to] != -1)
                    continue; // guards and sound ignore vents
                lv.hop[s][e->data.to] = lv.hop[s][u] + 1;
                q.enqueue(e->data.to);
            }
        }
    }
}

// Sets keyBitAt[room] to the OR of 1 << (keyId - 1) for every key lying in that room. O(R + K)
void computeKeyBits(Level& lv)
{
    for (int i = 0; i < MAX_ROOMS; i++)
        lv.keyBitAt[i] = 0;
    for (int i = 0; i < lv.nKeys; i++)
        lv.keyBitAt[lv.keys[i].room] |= 1 << (lv.keys[i].keyId - 1); // key k is bit k-1
}

// Reads index.txt (one "file title" pair per line). O(lines)
int readLevelIndex(const char* path, LevelEntry* out, int max)
{
    std::ifstream f(path);
    if (!f)
        return 0;
    std::string ln;
    int n = 0;
    while (n < max && std::getline(f, ln))
    {
        size_t p = ln.find_first_not_of(" \t\r");
        if (p == std::string::npos || ln[p] == '#')
            continue;
        std::istringstream ss(ln);
        std::string file, title;
        if (!(ss >> file))
            continue;
        if (!(ss >> title))
            title = file;
        out[n].file = file;
        out[n].title = title;
        n++;
    }
    return n;
}

// Writes index.txt. O(n)
bool writeLevelIndex(const char* path, const LevelEntry* in, int n)
{
    std::ofstream f(path);
    if (!f)
        return false;
    for (int i = 0; i < n; i++)
        f << in[i].file << " " << in[i].title << "\n";
    return true;
}

// Room type as written in the file. O(1)
static const char* roomTypeName(RoomType t)
{
    if (t == R_START)
        return "START";
    if (t == R_VAULT)
        return "VAULT";
    if (t == R_EXIT)
        return "EXIT";
    return "NORMAL";
}

// Corridor kind as written in the file. O(1)
static const char* edgeKindName(EdgeKind k)
{
    if (k == E_VENT)
        return "VENT";
    if (k == E_LOCKED)
        return "LOCKED";
    return "DOOR";
}

// Gadget type as written in the file. O(1)
static const char* gadgetName(GadgetType g)
{
    if (g == G_DISGUISE)
        return "DISGUISE";
    if (g == G_NOISE)
        return "NOISE";
    return "EMP";
}

// Writes a level in the file format of guide section 10.6; each corridor is written once (a < b). O(R + E + loops)
bool saveLevel(const char* path, const Level& lv)
{
    std::ofstream f(path);
    if (!f)
        return false;
    f << "LEVEL " << lv.title << "\nMAXTICKS " << lv.maxTicks << "\nCRACK " << lv.crackTicks << "\n";
    f << "ROOMS " << lv.nRooms << "\n";
    for (int i = 0; i < lv.nRooms; i++)
        f << lv.rooms[i].id << " " << lv.rooms[i].name << " " << roomTypeName(lv.rooms[i].type) << " " << lv.rooms[i].x << " " << lv.rooms[i].y << "\n";
    int m = 0;
    for (int a = 0; a < lv.nRooms; a++)
        for (LNode<Edge>* e = lv.adj[a].head(); e != NULL; e = e->next)
            if (a < e->data.to)
                m++;
    f << "EDGES " << m << "\n";
    for (int a = 0; a < lv.nRooms; a++)
        for (LNode<Edge>* e = lv.adj[a].head(); e != NULL; e = e->next)
        {
            if (a > e->data.to)
                continue;
            f << a << " " << e->data.to << " " << edgeKindName(e->data.kind) << " " << e->data.ticks << " " << e->data.noise << " " << e->data.risk << " " << e->data.keyId << "\n";
        }
    f << "GUARDS " << lv.nGuards << "\n";
    for (int g = 0; g < lv.nGuards; g++)
    {
        int len = lv.guards[g].loop.size();
        f << g << " " << len;
        for (int k = 0; k < len; k++)
            f << " " << lv.guards[g].loop.at(k);
        f << "\n";
    }
    f << "CAMERAS " << lv.nCameras << "\n";
    for (int c = 0; c < lv.nCameras; c++)
    {
        const CameraDef& cd = lv.cameras[c];
        f << c << " " << cd.dwell << " " << cd.nViews;
        for (int v = 0; v < cd.nViews; v++)
        {
            f << " " << cd.viewCount[v];
            for (int j = 0; j < cd.viewCount[v]; j++)
                f << " " << cd.viewRooms[v][j];
        }
        f << "\n";
    }
    f << "KEYS " << lv.nKeys << "\n";
    for (int i = 0; i < lv.nKeys; i++)
        f << lv.keys[i].keyId << " " << lv.keys[i].room << "\n";
    f << "ITEMS " << lv.nItems << "\n";
    for (int i = 0; i < lv.nItems; i++)
        f << gadgetName(lv.items[i].type) << " " << lv.items[i].room << "\n";
    f << "LOOT " << lv.nLoot << " " << lv.bagCapacity << "\n";
    for (int i = 0; i < lv.nLoot; i++)
        f << lv.loot[i].name << " " << lv.loot[i].value << " " << lv.loot[i].weight << "\n";
    f << "END\n";
    return f.good();
}
