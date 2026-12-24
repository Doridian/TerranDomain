// The probes in the path finding (docs/PATHFINDING.md, docs/HOOK.md,
// config/ee/probes.tsv): what is asked of it, what each tick's work is, and
// where the units are.

#include <windows.h>
#include "../hook.h"
#include "../../src/lle/LLEApi.h"

// Only what the probes read, with the evidence in docs/PATHFINDING.md.
class EEPhysicsClock {
public:
    U32 mUnknown0[0x34];
    U32 mNow;                   // +0xd0: the game's time, ms
};

class EEPlayer;
struct EEUnitState {
    U32 mUnknown0[9];
    U32 mState;                 // +0x24
};

struct EEUnitGoalPlace {        // EEUnitGoal and what derives from it
    U32 mVtable;
    unsigned char mUnknown4, mKind;     // +5: 1 a place, 2 an attack, ...
    unsigned short mUnknown6;
    U32 mUnknown8[4];
    int mAttempts;              // +0x18
};

class EEUnitClass {
public:
    U32 mUnknown0[0x10c];
    float mSpeed;               // +0x430
    U32 mUnknown434[0x10];
    float mRadius;              // +0x474
    U32 mUnknown478[0x10];
    int mId;                    // +0x4b8: a row of dbfamily's kinds
};

class EEComplexUnit {
public:
    U32 mUnknown0[6];
    EEPlayer *mPlayer;          // +0x18
    int mX, mY;                 // +0x1c: its tile
    U32 mNumber;                // +0x24
    U32 mUnknown28;
    EEUnitClass *mClass;        // +0x2c
    U32 mUnknown30[0x17];
    int mWaypoints;             // +0x8c
    U32 mUnknown90[0x2b];
    float mPositionX;           // +0x13c
    U32 mUnknown140[3];
    float mPositionY;           // +0x14c
    U32 mUnknown150[0x26];
    EEUnitState *mState;        // +0x1e8
    U32 mUnknown1ec;
    EEUnitGoalPlace *mGoal;     // +0x1f0
    U32 mUnknown1f4[0x15];
    float mBlocked;             // +0x248: ms
    U32 mUnknown24c[6];
    int mOrder;                 // +0x264
    U32 mUnknown268[0x32];
    short mResult;              // +0x330
};

struct EEObject {               // what a player's list holds
    U32 mUnknown0[3];
    EEObject *mNext;            // +0xc
    U32 mUnknown10[7];
    EEUnitClass *mClass;        // +0x2c
    EEComplexUnit *mUnit;       // +0x30
};

class EEPlayer {
public:
    U32 mUnknown0[0x114];
    EEObject *mObjects;         // +0x450
    U32 mUnknown454[2];
    U32 mNumber;                // +0x45c
};

struct EEPathMachine {
    U32 mUnknown0[6];
    int mExpanded;              // +0x18: nodes in its last turn
};

struct EEPathManagerNode {
    U32 mUnknown0[2];
    int mGoalX, mGoalY;         // +8
    EEPathMachine *mTiles;      // +0x10
    EEPathMachine *mGraph;      // +0x14
    U32 mUnknown18;
    EEComplexUnit *mUnit;       // +0x1c
    U32 mUnknown20[4];
    int mTurns;                 // +0x30
};

struct Tile { int x, y; };

class EEPathQueue {             // the deque both queues are
public:
    void FUN_00402314(EEPathManagerNode **node);
    void probe_tiles_again(EEPathManagerNode **node);
    void probe_graph_again(EEPathManagerNode **node);
};

class EEPathManager {
public:
    void FUN_004a396b();
    void FUN_004a1aff(EEComplexUnit *unit, Tile *from, Tile *to, char urgent, int cap,
                      char graph, void *modifier);
    bool FUN_004a151c(EEComplexUnit *unit);
    bool FUN_004a14ce(EEComplexUnit *unit);
    void FUN_004a327e(EEPathManagerNode *node);
    void FUN_004a2a4c(EEPathManagerNode *node);
    void FUN_004a1e11(EEComplexUnit *unit, void *map, int kind, Tile *from, Tile *to,
                      void *points, int cap, int one, char *found);
    void probe_tick();
    void probe_request(EEComplexUnit *unit, Tile *from, Tile *to, char urgent, int cap,
                       char graph, void *modifier);
    void probe_tiles_done(EEPathManagerNode *node);
    void probe_graph_done(EEPathManagerNode *node);
    void probe_around(EEComplexUnit *unit, void *map, int kind, Tile *from, Tile *to,
                      void *points, int cap, int one, char *found);

private:
    U32 mUnknown0[0x1b];
    int mTileQueue;             // +0x6c
    U32 mUnknown70[4];
    int mGraphQueue;            // +0x80
};

extern EEPhysicsClock *gPhysicsThread;
extern EEPlayer *DAT_00918374[];
extern U32 DAT_009183cc;

static int gTileNodes, gGraphNodes, gTilesDone, gGraphDone, gRequests, gAtOnce, gAround, gAroundNone;
static int gMostTileNodes, gMostGraphNodes, gMostTurns, gTicks, gMicroseconds, gMostMicroseconds;
static U32 gNextSummary, gNextUnits;

static LONG Clock()
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.LowPart;
}

static void Spent(LONG start)
{
    LARGE_INTEGER frequency;
    LONG ticks = Clock() - start;
    QueryPerformanceFrequency(&frequency);
    gMicroseconds += MulDiv(ticks, 1000000, frequency.LowPart);
}

static void Count(EEPathMachine *machine, int *total)
{
    if (machine)
        *total += machine->mExpanded;
}

// In place of the push that puts a search that isn't done at its queue's end.
void EEPathQueue::probe_tiles_again(EEPathManagerNode **node)
{
    Count((*node)->mTiles, &gTileNodes);
    FUN_00402314(node);
}

void EEPathQueue::probe_graph_again(EEPathManagerNode **node)
{
    Count((*node)->mGraph, &gGraphNodes);
    FUN_00402314(node);
}

// In place of the calls that hand over a search's path.
void EEPathManager::probe_tiles_done(EEPathManagerNode *node)
{
    Count(node->mTiles, &gTileNodes);
    ++gTilesDone;
    if (node->mTurns > gMostTurns)
        gMostTurns = node->mTurns;
    FUN_004a327e(node);
}

void EEPathManager::probe_graph_done(EEPathManagerNode *node)
{
    Count(node->mGraph, &gGraphNodes);
    ++gGraphDone;
    FUN_004a2a4c(node);
}

// In place of the class's call for a path to the unit's goal: ee:006224d0. A
// line for each, with the waypoints the quick search gave at once.
void EEPathManager::probe_request(EEComplexUnit *unit, Tile *from, Tile *to, char urgent,
                                  int cap, char graph, void *modifier)
{
    char line[192];
    Tile goal = *to;
    LONG start = Clock();
    FUN_004a1aff(unit, from, to, urgent, cap, graph, modifier);
    Spent(start);
    ++gRequests;
    bool atonce = FUN_004a151c(unit) && !FUN_004a14ce(unit);    // nothing left in the queues
    if (atonce)
        ++gAtOnce;
    wsprintfA(line, "path\t%lu\t%lu\t%lu\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\r\n", gPhysicsThread->mNow,
              unit->mPlayer->mNumber, unit->mNumber & 0xffffff, unit->mClass->mId, unit->mX, unit->mY,
              goal.x, goal.y, unit->mGoal ? unit->mGoal->mAttempts : -1, unit->mWaypoints, atonce);
    trace_write(line);
}

// In place of the call of the search around an obstacle: ee:006230e8.
void EEPathManager::probe_around(EEComplexUnit *unit, void *map, int kind, Tile *from, Tile *to,
                                 void *points, int cap, int one, char *found)
{
    char line[128];
    LONG start = Clock();
    Tile goal = *to;
    FUN_004a1e11(unit, map, kind, from, to, points, cap, one, found);
    Spent(start);
    ++gAround;
    U32 *vector = (U32 *)points;        // std::vector: +4 its first, +8 its end
    int count = vector[1] ? (vector[2] - vector[1]) / 12 : 0;
    if (count < 2)
        ++gAroundNone;
    wsprintfA(line, "around\t%lu\t%lu\t%lu\t%d\t%d\t%d\t%d\t%d\t%d\r\n", gPhysicsThread->mNow,
              unit->mPlayer->mNumber, unit->mNumber & 0xffffff, unit->mX, unit->mY, goal.x, goal.y,
              count, unit->mResult);
    trace_write(line);
}

static void WriteUnits(U32 now)
{
    char line[192];
    for (U32 p = 0; p < DAT_009183cc; ++p) {
        if (!DAT_00918374[p])
            continue;
        for (EEObject *object = DAT_00918374[p]->mObjects; object; object = object->mNext) {
            EEComplexUnit *unit = object->mUnit;
            if (!unit || !unit->mClass || unit->mClass->mSpeed <= 0 || unit->mX < 0 || !unit->mGoal)
                continue;
            wsprintfA(line, "unit\t%lu\t%lu\t%lu\t%d\t%d\t%d\t%lu\t%d\t%d\t%lu\t%d\t%d\r\n", now, p,
                      unit->mNumber & 0xffffff, unit->mClass->mId,
                      (int)(unit->mPositionX * 100), (int)(unit->mPositionY * 100),
                      unit->mState ? unit->mState->mState : 0, unit->mOrder, unit->mWaypoints,
                      (U32)unit->mBlocked, unit->mResult, unit->mGoal->mKind);
            trace_write(line);
        }
    }
}

// In place of the call that does a tick's searches: ee:00546d56. A line every
// second of the game's time for all of it, and every half second one for each
// unit that has a goal.
void EEPathManager::probe_tick()
{
    char line[256];
    U32 now = gPhysicsThread->mNow;
    int tiles = gTileNodes, graph = gGraphNodes, before = gMicroseconds;
    LONG start = Clock();
    FUN_004a396b();
    Spent(start);
    ++gTicks;
    if (gTileNodes - tiles > gMostTileNodes)
        gMostTileNodes = gTileNodes - tiles;
    if (gGraphNodes - graph > gMostGraphNodes)
        gMostGraphNodes = gGraphNodes - graph;
    if (gMicroseconds - before > gMostMicroseconds)
        gMostMicroseconds = gMicroseconds - before;

    if (now >= gNextUnits || gNextUnits > now + 500) {
        gNextUnits = now + 500;
        WriteUnits(now);
    }
    if (now >= gNextSummary || gNextSummary > now + 1000) {
        gNextSummary = now + 1000;
        wsprintfA(line, "paths\t%lu\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\r\n",
                  now, gTicks, mTileQueue, mGraphQueue, gRequests, gAtOnce, gTilesDone, gGraphDone,
                  gTileNodes, gGraphNodes, gMostTileNodes, gMostGraphNodes, gMostTurns, gAround,
                  gAroundNone, gMicroseconds, gMostMicroseconds);
        trace_write(line);
        gTicks = gRequests = gAtOnce = gTilesDone = gGraphDone = gTileNodes = gGraphNodes = 0;
        gMostTileNodes = gMostGraphNodes = gMostTurns = gAround = gAroundNone = 0;
        gMicroseconds = gMostMicroseconds = 0;
    }
}
