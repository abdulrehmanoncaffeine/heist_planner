#pragma once
// OWNER: M1. Shared types (CONTRACT, guide section 10.1). Changing anything here needs a message to the group first.
#include <string>
#include "ds/LinkedList.h"
#include "ds/CircularList.h"
const int MAX_ROOMS = 64, MAX_TICKS = 120, TICK_CAP = MAX_TICKS + 8; // planner horizon, and table width with a margin
const int MAX_GUARDS = 8, MAX_CAMERAS = 8, MAX_VIEWS = 8, MAX_VIEW_ROOMS = 16;
const int MAX_KEYS = 3, MAX_MASK = 8, MAX_ITEMS = 16, MAX_LOOT = 16;
const int NOISE_W = 3, EMP_TICKS = 5, DISGUISE_TICKS = 4, ALERT_LIMIT = 3; // planner noise weight, gadget durations, lockdown level

enum RoomType
{
    R_NORMAL,
    R_START,
    R_VAULT,
    R_EXIT
};

enum EdgeKind
{
    E_DOOR,
    E_VENT,
    E_LOCKED
};

enum ActionType
{
    A_WAIT,
    A_MOVE,
    A_CRACK,
    A_EMP,
    A_DISGUISE,
    A_NOISE
};

enum GadgetType
{
    G_EMP,
    G_DISGUISE,
    G_NOISE
};

// arg = target room for MOVE and NOISE, else 0
struct PlayerAction
{
    ActionType type;
    int arg;
};

// x 60..840, y 80..640 (the map viewport)
struct Room
{
    int id;
    std::string name;
    RoomType type;
    int x, y;
};

// One Edge per direction; keyId 0 = no key
struct Edge
{
    int to;
    EdgeKind kind;
    int ticks, noise, risk, keyId;
};

// room ids; the same id twice in a row = a pause
struct GuardDef
{
    CircularList<int> loop;
};

struct CameraDef
{
    int dwell, nViews;
    int viewCount[MAX_VIEWS];
    int viewRooms[MAX_VIEWS][MAX_VIEW_ROOMS];
};

struct KeyDef
{
    int keyId, room;
};

struct ItemDef
{
    GadgetType type;
    int room;
};

struct LootItem
{
    std::string name;
    int value, weight;
};

struct Level
{
    std::string title;
    int maxTicks, crackTicks, bagCapacity;
    int nRooms;
    Room rooms[MAX_ROOMS];
    LinkedList<Edge> adj[MAX_ROOMS];
    int startRoom, vaultRoom, exitRoom;
    int nGuards;
    GuardDef guards[MAX_GUARDS];
    int nCameras;
    CameraDef cameras[MAX_CAMERAS];
    int nKeys;
    KeyDef keys[MAX_KEYS];
    int nItems;
    ItemDef items[MAX_ITEMS];
    int nLoot;
    LootItem loot[MAX_LOOT];
    int hop[MAX_ROOMS][MAX_ROOMS]; // hops over non-vent corridors, -1 = unreachable
    int keyBitAt[MAX_ROOMS];       // key bits lying in each room, 0 if none
};
