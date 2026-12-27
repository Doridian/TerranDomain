// The path finder (docs/PATHFINDING.md): whole searches, on random maps and
// graphs, with the original's machine and with ours. The ways, the nodes looked at
// and their costs have to be the same. What a tile lets through and costs comes from
// a modifier of the test's, so no units are needed.
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#define protected public
#include "../../src/ee/EEAIAStarBoundedPathGoal.h"
#include "../../src/ee/EEAIAStarGraphMachine.h"
#include "../../src/ee/EEAIAStarMachine.h"
#include "../../src/ee/EEAIAStarPathGraphGoal.h"
#include "../../src/ee/EEAIAStarPathfindingGoal.h"
#include "../../src/ee/EEAIPathSector.h"
#include "../../src/ee/EEActiveGroup.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/UnitAIWords.h"
#include "../../src/ee/EEAIPathSubSector.h"
#include "../../src/ee/EEPathManager.h"
#undef protected
#undef private

// the map, both ways. Always the same: a machine that is used again on a map of another
// size clears its grid by what it looked at on the old one, and writes outside of it
const S32 kPathSize = 32;
const S32 kMostNodes = 120;

static Made<EEMap> sPathMap;
static Made<RTSTile> sPathTiles[kPathSize * kPathSize];
static RTSTile *sPathTilePointers[kPathSize * kPathSize];
static bool sIsBlocked[kPathSize][kPathSize];
static U32 sCosts[kPathSize][kPathSize];

template <class TBase>
class TestModifier : public TBase {
public:
    TestModifier() : TBase(NULL) {}
    virtual U32 FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y)
    {
        return (fromX == x || fromY == y ? 10 : 14) + sCosts[x][y];
    }
    virtual bool FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd) { return tile != NULL && !sIsBlocked[x][y]; }
};

// a constructor of the original's or ours
static void Make(Test &t, const char *constructor, void *object, U32 id, U32 argument)
{
    void (__fastcall *make)(void *, int, U32, U32);
    t.Find(constructor, make);
    make(object, 0, id, argument);
}

static void MakePathMap(Test &t)
{
    S32 size = t.OneIn(4) ? t.Random(2, 8) : kPathSize;     // of the part that isn't blocked
    S32 density = t.Random(0, 6);           // how much is in the way
    S32 dear = t.Random(1, 8);
    sPathMap->mSize = kPathSize;
    sPathMap->mTiles = sPathTilePointers;
    for (S32 x = 0; x < kPathSize; x++) {
        for (S32 y = 0; y < kPathSize; y++) {
            sPathTilePointers[x * kPathSize + y] = sPathTiles[x * kPathSize + y];
            sIsBlocked[x][y] = x >= size || y >= size || t.Random(1, 10) <= density;
            sCosts[x][y] = t.OneIn(dear) ? t.Random(0, 3) * 50 : 0;
        }
    }
}

static void PutPlaces(Test &t, const std::vector<GE3DPoint> &way)
{
    t.Put((U32)way.size());
    for (U32 i = 0; i < way.size(); i++)
        t.Put(&way[i], sizeof(GE3DPoint));
}

static void PutTiles(Test &t, const std::vector<U2DPoint<S32> > &tiles)
{
    t.Put((U32)tiles.size());
    for (U32 i = 0; i < tiles.size(); i++)
        t.Put(&tiles[i], sizeof(tiles[i]));
}

static void PutNodes(Test &t, const EEAIAStarNode *node)
{
    for (; node != NULL; node = node->mNext) {
        t.Put(node->mX);
        t.Put(node->mY);
        t.Put(node->mCost);
        t.Put(node->mEstimate);
        t.Put(node->mTotal);
        t.Put(node->mParent != NULL ? node->mParent->mX * 1000 + node->mParent->mY : -1);
    }
    t.Put(-2);
}

template <class TMachine>
static void PutSearch(Test &t, TMachine *machine)
{
    t.Put(machine->mSteps);
    t.Put(machine->mTurns);
    t.Put(&machine->mTarget, sizeof(machine->mTarget));
    t.Put(machine->mGoal.mIsPartial);
    std::vector<GE3DPoint> places;
    std::vector<U2DPoint<S32> > way;
    std::vector<U2DPoint<S32> > tiles;
    machine->FUN_004a4357(places);
    PutPlaces(t, places);
    machine->FUN_004a4335(way, tiles);
    PutTiles(t, way);
    PutTiles(t, tiles);
}

static void SearchTiles(Test &t)
{
    static U32 rooms[2][(sizeof(TileMachine) + 3) / 4];
    static TestModifier<EEAIPathGoalModifierBase> modifier;
    void *tested;
    t.Function(tested);
    TileMachine *machine = (TileMachine *)rooms[t.IsOriginal()];
    Make(t, "??0?$EEAIAStarMachine@VEEAIAStarStorage@@VEEAIAStarPathfindingGoal@@VEEMap@@@@QAE@KPAVEEMap@@@Z",
         machine, 1, (U32)(EEMap *)sPathMap);
    while (t.Case(4000)) {
        MakePathMap(t);
        S32 last = kPathSize - 1;
        machine->FUN_004a431b();
        machine->mNoCorners = t.OneIn(2);
        machine->FUN_004a43c4(t.Random(0, last), t.Random(0, last));
        machine->FUN_004a4394(t.Random(0, last), t.Random(0, last));
        machine->FUN_004a4387(t.OneIn(3) ? t.Random(1, 60) : -1);
        machine->FUN_004a43b7(t.OneIn(3) ? t.Random(1, 30) : -1);
        machine->mGoal.FUN_0041d662(&modifier);
        S32 turns = 0;
        do {
            machine->FUN_004a4fe1();
            PutNodes(t, machine->mCheapest);
            for (S32 i = 0; i < machine->mHashSize; i++) {
                PutNodes(t, machine->mOpenByHash[i]);
                PutNodes(t, machine->mClosedByHash[i]);
            }
        } while (machine->mIsRunning && ++turns < 200);
        PutSearch(t, machine);
        std::vector<GE3DPoint> places;
        std::vector<U2DPoint<S32> > tiles;
        machine->FUN_004a4366(places, tiles);
        PutTiles(t, tiles);
        t.Put(machine->mStates, machine->mWidth * machine->mHeight);
    }
}

DIFFTEST(AddOpen, "EEAIAStarStorage::FUN_0041f876") { SearchTiles(t); }
DIFFTEST(FirstOfWay, "EEAIAStarStorage::FUN_0041f9f2") { SearchTiles(t); }
DIFFTEST(NearestClosed, "EEAIAStarStorage::FUN_0041fd53") { SearchTiles(t); }
DIFFTEST(NearestOpen, "EEAIAStarStorage::FUN_0041fe7e") { SearchTiles(t); }
DIFFTEST(CheapestOpen, "EEAIAStarStorage::FUN_00420030") { SearchTiles(t); }
DIFFTEST(MakeGrids, "EEAIAStarStorage::FUN_00414cae") { SearchTiles(t); }
DIFFTEST(IntoCheapest, "EEAIAStarStorage::FUN_00420385") { SearchTiles(t); }
DIFFTEST(WayAsPlaces, "EEAIAStarPathfindingGoal::FUN_0041ce5f") { SearchTiles(t); }

DIFFTEST(BoundedWayAsPlaces, "EEAIAStarBoundedPathGoal::FUN_0041ce5f")
{
    static U32 rooms[2][(sizeof(BoundedMachine) + 3) / 4];
    static TestModifier<EEAIBoundedPathGoalModifierBase> *modifier;
    void *tested;
    t.Function(tested);
    BoundedMachine *machine = (BoundedMachine *)rooms[t.IsOriginal()];
    Make(t, "??0?$EEAIAStarMachine@VEEAIAStarBoundedStorage@@VEEAIAStarBoundedPathGoal@@VEEMap@@@@QAE@KPAVEEMap@@@Z",
         machine, 1, (U32)(EEMap *)sPathMap);
    while (t.Case(4000)) {
        MakePathMap(t);
        S32 last = kPathSize - 1;
        machine->FUN_004a431b();
        machine->mNoCorners = t.OneIn(2);
        machine->FUN_004a43c4(t.Random(0, last), t.Random(0, last));
        machine->FUN_004a4394(t.Random(0, last), t.Random(0, last));
        machine->FUN_004a4387(t.OneIn(3) ? t.Random(1, 60) : -1);
        S32 left = t.Random(0, last);
        S32 top = t.Random(0, last);
        U2DRectangle<S32> bounds;
        bounds.SetLeft(left);
        bounds.SetTop(top);
        bounds.SetRight(t.Random(left, last));
        bounds.SetBottom(t.Random(top, last));
        machine->mGoal.mBounds = bounds;
        modifier = new TestModifier<EEAIBoundedPathGoalModifierBase>;
        machine->mGoal.FUN_0041d662(modifier);
        machine->FUN_004a4fe1();
        PutSearch(t, machine);
    }
}

static Made<EEAIPathSubSector> sSubSectors[kMostNodes];
static Made<EEAIPathSector> sSectors[kMostNodes];

static void PutGraphNodes(Test &t, const EEAIAStarGraphNode *node)
{
    for (; node != NULL; node = node->mNext) {
        t.Put(node->mID);
        t.Put(node->mCost);
        t.Put(node->mTotal);
        t.Put(node->mParent != NULL ? node->mParent->mID : -1);
    }
    t.Put(-2);
}

static void SearchGraph(Test &t)
{
    static U32 rooms[2][(sizeof(GraphMachine) + 3) / 4];
    void *tested;
    t.Function(tested);
    GraphMachine *machine = (GraphMachine *)rooms[t.IsOriginal()];
    Make(t, "??0?$EEAIAStarGraphMachine@VEEAIAStarGraphStorage@@VEEAIAStarPathGraphGoal@@VEEAIPathSubSector@@@@QAE@KK@Z",
         machine, 1, kMostNodes);
    while (t.Case(6000)) {
        S32 i;
        S32 count = t.Random(1, kMostNodes);
        S32 size = t.Random(1, 12);
        S32 kinds = t.Random(1, 6);
        for (i = 0; i < count; i++) {
            sSectors[i]->mPlace.SetXY(t.Random(0, size), t.Random(0, size));
            sSubSectors[i]->mID = i;
            sSubSectors[i]->mKind = t.Random(0, kinds);
            sSubSectors[i]->mSector = sSectors[t.Random(0, count - 1)];
        }
        S32 links = count * t.Random(0, 4);
        for (i = 0; i < links; i++) {
            S32 from = t.Random(0, count - 1);
            S32 to = t.OneIn(4) ? t.Random(0, count - 1) : (from + t.Random(1, 5)) % count;
            if (from == to)             // the game's never are, and the original crashes on them
                continue;
            sSubSectors[from]->mNeighbours.push_back(sSubSectors[to]);
            sSubSectors[to]->mNeighbours.push_back(sSubSectors[from]);
        }
        machine->FUN_004a441d();
        EEAIPathSubSector *start = sSubSectors[t.Random(0, count - 1)];
        EEAIPathSubSector *goal = sSubSectors[t.Random(0, count - 1)];
        machine->mGoal.mStartSubSector = start;
        machine->mGoal.mGoalSubSector = goal;
        for (i = 0; i <= kinds; i++)
            machine->mGoal.mPassable.mIsPassable[i] = !t.OneIn(4);
        machine->FUN_004a4499(start->mSector->mPlace, start->mID);
        machine->FUN_004a4470(goal->mSector->mPlace, goal->mID);
        machine->FUN_004a4463(t.OneIn(3) ? t.Random(1, 60) : -1);
        machine->FUN_004a448c(t.OneIn(3) ? t.Random(1, 30) : -1);
        S32 turns = 0;
        do {
            machine->FUN_004a505e();
            PutGraphNodes(t, machine->mCheapest);
            PutGraphNodes(t, machine->mClosed);
            for (i = 0; i < machine->mHashSize; i++)
                PutGraphNodes(t, machine->mOpenByHash[i]);
        } while (machine->mIsRunning && ++turns < 200);
        t.Put(machine->mSteps);
        t.Put(machine->mTargetID);
        t.Put(machine->mGoal.mIsPartial);
        std::vector<S32> way;
        std::vector<S32> again;
        std::vector<U2DPoint<S32> > places;
        machine->FUN_004a4446(way);
        machine->FUN_004a4433(places, again);
        t.Put((U32)way.size());
        for (U32 j = 0; j < way.size(); j++)
            t.Put(way[j]);
        t.Put((U32)again.size());
        for (U32 k = 0; k < again.size(); k++)
            t.Put(again[k]);
        PutTiles(t, places);
        typedef std::vector<EEAIPathSubSector *> Neighbours;
        for (i = 0; i < count; i++) {           // both sides use them
            sSubSectors[i]->mNeighbours.~Neighbours();
            sSubSectors[i].Clear();
        }
    }
}

DIFFTEST(FreeGraphNodes, "EEAIAStarGraphStorage::FUN_0041a4e1") { SearchGraph(t); }
DIFFTEST(NearestOpenGraph, "EEAIAStarGraphStorage::FUN_0041a8be") { SearchGraph(t); }
DIFFTEST(CheapestOpenGraph, "EEAIAStarGraphStorage::FUN_0041aa52") { SearchGraph(t); }
DIFFTEST(IntoCheapestGraph, "EEAIAStarGraphStorage::FUN_0041aca8") { SearchGraph(t); }
DIFFTEST(GraphWay, "EEAIAStarPathGraphGoal::FUN_0041e421") { SearchGraph(t); }
DIFFTEST(GraphWayAndPlaces, "EEAIAStarPathGraphGoal::FUN_0041e48d") { SearchGraph(t); }

// ---- what a step costs a ship ----

static Made<EEAIAStarPathfindingGoal> sGoal;
static Made<EEActiveGroup> sGroups[2];
static Made<EETechTree> sTechTree;
static Made<RTSRegionTable<EEComplexUnit *> > sRegions;
static RTSRegion<EEComplexUnit *> sRegionUnits[(kSize + 1) * (kSize + 1)];

static U32 sGroupVirtuals[0x40];
static U32 sMemberCount;

static U32 __fastcall CountMembers(EEActiveGroup *) { return sMemberCount; }

static void MakeShips(Test &t)
{
    S32 i;
    MakeWorld(t);
    for (i = 0; i < kSize * kSize; i++) {
        sTiles[i]->mFirstUnit = NULL;
        sTiles[i]->mUnknown14 = t.OneIn(4) ? t.Random(-30, 30) : 0;
        sTiles[i]->mTerrainType = t.OneIn(5) ? t.Random(0, 12) : t.OneIn(2) ? 1 : 10;
    }
    for (i = 0; i < 0x40; i++)
        sGroupVirtuals[i] = (U32)CountMembers;
    sMemberCount = t.Random(0, 3);
    for (i = 0; i < 2; i++) {
        sGroups[i].Clear();
        *(U32 **)(EEActiveGroup *)sGroups[i] = sGroupVirtuals;
    }
    for (i = 0; i < 3; i++)
        sPlayers[i]->mTechTree = sTechTree;
    sTechTree->mCurrentEpoch = t.Random(8, 12);
    sRegions->mRegions = sRegionUnits;
    sRegions->mTilesPerRegion = t.Random(1, 4);
    sRegions->mWidth = sRegions->mHeight = kSize / sRegions->mTilesPerRegion + 1;
    sMap->mUnitRegions = sRegions;
    // most of them near each other
    S32 x = t.Random(1, kSize - 2);
    S32 y = t.Random(1, kSize - 2);
    for (i = 0; i < kThings; i++) {
        EEComplexUnit *unit = sThings[i];
        S32 atX = t.OneIn(5) ? t.Random(0, kSize - 1) : x + t.Random(-1, 1);
        S32 atY = t.OneIn(5) ? t.Random(0, kSize - 1) : y + t.Random(-1, 1);
        RTSTile *tile = sTiles[atX * kSize + atY];
        sNodes[i].mUnit = unit;
        sNodes[i].mNext = tile->mFirstUnit;
        tile->mFirstUnit = &sNodes[i];
        unit->mTile = tile;
        unit->mTileX = atX;
        unit->mTileY = atY;
        unit->mVelocity = t.OneIn(4) ? 1.0f : 0.0f;
        unit->mActiveGroup = t.OneIn(2) ? NULL : (EEActiveGroup *)sGroups[t.Random(0, 1)];
        unit->mUnknown2dc = t.Random(0, 2);
        unit->mUnknown320 = t.Random(0, 100000);
        sClasses[i]->mTerrain = t.OneIn(5) ? 0 : kUnitOnWater;
        sClasses[i]->mField_208 = !t.OneIn(5);
        sClasses[i]->mClassType = t.OneIn(4) ? kClassSubmergedNaval : 1;
        sClasses[i]->mIndex = t.OneIn(4) ? t.Random(0x7e, 0x7f) : 7;
        sClasses[i]->mInnerCollisionSphere = t.Random(1, 3) * 0.5f;
        if (!t.OneIn(5))
            sRegionUnits[atX / sRegions->mTilesPerRegion * sRegions->mHeight + atY / sRegions->mTilesPerRegion].mUnits.push_back(unit);
    }
}

// the lists again as they were: the other side uses them too
static void FreeRegions()
{
    typedef std::vector<EEComplexUnit *> Units;
    for (S32 i = 0; i < (kSize + 1) * (kSize + 1); i++) {
        sRegionUnits[i].mUnits.~Units();
        memset(&sRegionUnits[i], 0, sizeof(Units));
    }
}

static void CostShip(Test &t)
{
    U32 (EEAIPathGoalModifierBase::*cost)(S32, S32, S32, S32);
    static Made<EEAIBPGModifierSea> modifier;
    t.Function(cost);
    while (t.Case(40000)) {
        MakeShips(t);
        sGoal->mUnit = sThings[0];
        sGoal->mAvoidsShips = !t.OneIn(4);
        sGoal->mUnknown72 = t.OneIn(4);
        sGoal->mNearGoal.SetLeft(t.Random(0, kSize));
        sGoal->mNearGoal.SetTop(t.Random(0, kSize));
        sGoal->mNearGoal.SetRight(t.Random(0, kSize));
        sGoal->mNearGoal.SetBottom(t.Random(0, kSize));
        modifier->mGoal = (EEAIAStarPathfindingGoal *)sGoal;
        S32 x = t.OneIn(4) ? t.Random(0, kSize - 1) : sThings[1]->mTileX;
        S32 y = t.OneIn(4) ? t.Random(0, kSize - 1) : sThings[1]->mTileY;
        t.Put((modifier->*cost)(x + t.Random(-1, 1), y + t.Random(-1, 1), x, y));
        FreeRegions();
    }
}

DIFFTEST(CostShip, "EEAIPathGoalModifierSea::FUN_00414b77") { CostShip(t); }
DIFFTEST(CostShipBounded, "EEAIBPGModifierSea::FUN_00414b77") { CostShip(t); }

static Test *sRun;

static void PlaceShip(EEComplexUnit *unit, std::vector<U2DPoint<S32> > &tiles, float more)
{
    sRun->Put(unit->mClass->mInnerCollisionSphere);
    sRun->Put(more);
    for (S32 count = sRun->Random(0, 5); count > 0; count--)
        tiles.push_back(U2DPoint<S32>(sRun->Random(0, 3), sRun->Random(0, 3)));
}

DIFFTEST(BlockShip, "Class_0041d812::FUN_0041d920")
{
    bool (Class_0041d812::*block)(EEComplexUnit *);
    t.Function(block);
    sRun = &t;
    Replace(t, "FUN_0063305a", PlaceShip);
    while (t.Case(20000)) {
        MakeShips(t);
        std::vector<U2DPoint<S32> > known;
        for (S32 count = t.Random(0, 6); count > 0; count--)
            known.push_back(U2DPoint<S32>(t.Random(0, 3), t.Random(0, 3)));
        Class_0041d812 finder(sThings[0], known, U2DPoint<S32>(t.Random(0, 3), t.Random(0, 3)), t.OneIn(2), t.OneIn(2));
        t.Put((finder.*block)(sThings[1]));
        PutTiles(t, finder.mTiles);
        FreeRegions();
    }
}
