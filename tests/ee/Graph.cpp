// How the graph of the path finding is built (docs/PATHFINDING.md): whole maps that are
// made up here, with everything that is found on them, and the graph after some of the
// units have changed. Each side builds its own.
#include "../difftest/Difftest.h"
#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#define private public
#define protected public
#include "../../src/ee/EEAIAStarGraphStorage.h"
#include "../../src/ee/EEAIAStarStorage.h"
#include "../../src/ee/EEAIAStarPathAreaGoal.h"
#include "../../src/ee/EEAIAStarPathSectorGoal.h"
#include "../../src/ee/EEAIGraphPathGoalModifiers.h"
#include "../../src/ee/EEAIPathSector.h"
#include "../../src/ee/UnitClassRows.h"

#include <algorithm>
#undef protected
#undef private

const S32 kMostTiles = 26;                  // both ways
const S32 kUnits = 90;
const S32 kUnitClasses = 9;

typedef std::vector<U2DPoint<S32> > Places;

static Made<EETile> sGround[kMostTiles * kMostTiles];
static RTSTile *sGroundPointers[kMostTiles * kMostTiles];
static Made<EEComplexUnit> sUnits[kUnits];
static U2DPoint<S32> sPlaces[kUnits];
static RTSTileUnit sUnitNodes[kUnits];
static Made<EEUnitClass> sUnitClasses[kUnitClasses];
static Made<EEInfluenceTable> sInfluence;
static Virtuals sUnitVirtuals;
static U16 sSubSectorOf[kMostTiles * kMostTiles];

static RTSTile *TileAt(S32 x, S32 y) { return sMap->GetTile(x, y); }

static void MakeClasses()
{
    struct Row {
        S32 mIndex;
        S32 mType;
        S32 mResource;                      // mField_198
        bool mIsBuilding;                   // mField_37c
        bool mIsWall;
    };
    static const Row sRows[kUnitClasses] = {
        { 238, kClassResource, 3, false, false },       // the three kinds of trees
        { 345, kClassResource, 3, false, false },
        { 400, kClassResource, 3, false, false },
        { 50, 4, 0, true, false },
        { kDock, 4, 0, true, false },
        { kNavalYard, 4, 0, true, false },
        { 60, 4, 0, true, true },
        { 61, kClassGate, 0, false, true },
        { 70, 0, 0, false, false },                     // someone who stands there
    };
    for (S32 i = 0; i < kUnitClasses; i++) {
        sUnitClasses[i].Clear();
        sUnitClasses[i]->mIndex = sRows[i].mIndex;
        sUnitClasses[i]->mClassType = sRows[i].mType;
        sUnitClasses[i]->mField_198 = sRows[i].mResource;
        sUnitClasses[i]->mField_37c = sRows[i].mIsBuilding;
        sUnitClasses[i]->mIsInSet9 = sRows[i].mIsWall;
    }
}

// a patch of the map gets another ground or height
static void MakePatch(Test &t, S32 size)
{
    static const U32 sTerrains[] = { kTerrainDeepWater, kTerrainDeepWater, kTerrainDeepWater, kTerrainShallowWater,
                                     kTerrainShallowWater, kTerrainCliff, 2, 5 };
    S32 width = t.Random(0, size / 2);
    S32 height = t.Random(0, size / 2);
    S32 left = t.Random(0, size - 1);
    S32 top = t.Random(0, size - 1);
    U32 terrain = sTerrains[t.Random(0, 7)];
    bool isHill = t.OneIn(3);
    float level = t.Random(0, 6) * 0.5f;
    for (S32 x = left; x <= left + width; x++) {
        for (S32 y = top; y <= top + height; y++) {
            RTSTile *tile = TileAt(x, y);
            if (tile == NULL || t.OneIn(12))
                continue;
            if (isHill)
                tile->mHeight = level;
            else
                tile->mTerrainType = terrain;
        }
    }
}

// what a unit is, wherever it stands
static void MakeUnit(Test &t, EEComplexUnit *unit, S32 kind)
{
    unit->mClass = sUnitClasses[kind];
    unit->mPlayer = sPlayers[t.Random(0, 2)];
    unit->mHitPoints = t.OneIn(8) ? 0 : 5;
    unit->mResourceAmount = t.OneIn(8) ? 0 : 5;
    unit->mUnknown345 = t.OneIn(12);
}

static void Place(S32 i, S32 x, S32 y)
{
    RTSTile *tile = TileAt(x, y);
    sPlaces[i].SetXY(x, y);
    if (tile != NULL) {
        sUnitNodes[i].mUnit = sUnits[i];
        sUnitNodes[i].mNext = tile->mFirstUnit;
        tile->mFirstUnit = &sUnitNodes[i];
    }
}

static void TakeAway(S32 i)
{
    RTSTile *tile = TileAt(sPlaces[i].GetX(), sPlaces[i].GetY());
    if (tile == NULL)
        return;
    for (RTSTUnitList **at = &tile->mFirstUnit; *at != NULL; at = &(*at)->mNext) {
        if (*at == &sUnitNodes[i]) {
            *at = sUnitNodes[i].mNext;
            return;
        }
    }
}

static void MakeGround(Test &t)
{
    S32 i;
    S32 x;
    S32 y;
    S32 high = t.Random(6, kMostTiles / 2);
    S32 wide = t.Random(6, kMostTiles / 2);
    S32 size = high + wide;

    sMap->mTiles = sGroundPointers;
    sMap->mSize = size;
    sMap->mPlayableHeight = high;
    sMap->mPlayableWidth = wide;
    sMap->mLeftEdge = high - 1;
    sMap->mRightEdge = size - 1 + wide;
    sMap->mMaximumSlope = 1.0f;
    if (t.OneIn(4)) {                       // as if it were larger: then the squares are, too
        static const S32 sHeights[] = { 42, 43, 58, 59, 75, 76, 105, 106, 160, 161, 220, 221 };
        sMap->mPlayableHeight = sHeights[t.Random(0, 11)];
    }
    for (x = 0; x < size; x++) {
        for (y = 0; y < size; y++) {
            RTSTile *tile = sGround[y * size + x];
            sGround[y * size + x].Clear();
            tile->mTerrainType = 2;
            bool isIn = x + y >= sMap->mLeftEdge && x + y <= sMap->mRightEdge && UMAbs(x - y) <= sMap->mPlayableHeight;
            sGroundPointers[y * size + x] = isIn ? tile : NULL;
        }
    }
    for (i = t.Random(0, 9); i > 0; i--)
        MakePatch(t, size);
    for (i = 0; i < 3; i++) {
        sPlayers[i].Clear();
        sPlayers[i]->mPlayerNumber = i;
        EEWorld::DAT_00918300.mPlayers[i] = sPlayers[i];
    }
    S32 count = t.Random(0, kUnits);
    S32 busy = t.Random(0, size - 1);       // more of them than elsewhere
    S32 kinds = t.OneIn(2) ? kUnitClasses - 1 : t.Random(0, 7);
    for (i = 0; i < kUnits; i++) {
        sUnits[i].Clear();
        sUnitVirtuals.Give((EEComplexUnit *)sUnits[i]);
        sUnits[i]->mUnitID = 100 + i / 2;   // some buildings are on more than one tile
        sPlaces[i].SetXY(-1, -1);
        if (i >= count)
            continue;
        MakeUnit(t, sUnits[i], t.OneIn(2) ? t.Random(0, kinds) : kinds);
        x = t.OneIn(2) ? busy + t.Random(-3, 3) : t.Random(0, size - 1);
        y = t.OneIn(2) ? busy + t.Random(-3, 3) : t.Random(0, size - 1);
        if (i % 2 == 1 && t.OneIn(2)) {
            x = sPlaces[i - 1].GetX() + 1;
            y = sPlaces[i - 1].GetY();
            sUnits[i]->mClass = sUnits[i - 1]->mClass;
            sUnits[i]->mPlayer = sUnits[i - 1]->mPlayer;
        }
        Place(i, x, y);
    }
    EEWorld::DAT_00918300.mMap = sMap;
    EEWorld::DAT_00918300.mPlayerCount = t.OneIn(4) ? 5 : 3;
    EEWorld::DAT_00918300.mUnknownd0 = t.OneIn(4) ? 1000 : 999;
    EEWorld::DAT_00918300.mScenarioManager = NULL;
    sInfluence->mTilesPerRegion = 9;
    EEWorld::DAT_00918300.mInfluence = t.OneIn(3) ? NULL : (EEInfluenceTable *)sInfluence;
}

// --- what a side has found

template <class T>
static void PutNumbers(Test &t, const std::vector<T> &numbers)
{
    t.Put((U32)numbers.size());
    for (U32 i = 0; i < numbers.size(); i++)
        t.Put((U32)numbers[i]);
}

static void PutTiles(Test &t, const Places &tiles)
{
    t.Put((U32)tiles.size());
    for (U32 i = 0; i < tiles.size(); i++)
        t.Put(&tiles[i], 8);
}

static void PutArea(Test &t, EEAIArea *area)
{
    Places tiles;
    area->mTiles.BuildPointList(tiles, true);
    PutTiles(t, tiles);
    t.Put(area->mID);
    t.Put(area->mType);
    t.Put(&area->mRegions, sizeof(area->mRegions));
}

static void PutContinents(Test &t, EEAIContinentManager *manager)
{
    U32 i;
    t.Put((U32)manager->mContinents.size());
    for (i = 0; i < manager->mContinents.size(); i++) {
        EEAIContinent *continent = manager->mContinents[i];
        t.Put(continent != NULL);
        if (continent == NULL)
            continue;
        PutArea(t, continent);
        t.Put((U32)continent->mNumber);
        t.Put((U32)continent->mKind);
        PutTiles(t, continent->mShore);
        PutNumbers(t, continent->mChokePoints);
        PutNumbers(t, continent->mForests);
        PutNumbers(t, continent->mAreas);
        PutNumbers(t, continent->mHills);
        PutNumbers(t, continent->mShipAreas);
        PutNumbers(t, continent->mLandAreas);
    }
    t.Put(manager->mUnknownfc, manager->mContinentCount * manager->mContinentCount);
    t.Put(manager->mTileContinents != NULL);
    if (manager->mTileContinents != NULL)
        t.Put(manager->mTileContinents, manager->mWidth * manager->mHeight * 2);
    t.Put(manager->mWaterTileCount);
    t.Put(manager->mLandTileCount);
    PutTiles(t, manager->mUnknown1c);
    PutTiles(t, manager->mUnknown2c);
    t.Put((U32)manager->mHills.size());
    for (i = 0; i < manager->mHills.size(); i++) {
        t.Put(manager->mHills[i] != NULL);
        if (manager->mHills[i] != NULL) {
            PutArea(t, manager->mHills[i]);
            t.Put((U32)manager->mHills[i]->mContinent);
        }
    }
}

static void PutGraph(Test &t, EEAIContinentManager *manager)
{
    U32 i;
    t.Put((U32)manager->mAreas.size());
    for (i = 0; i < manager->mAreas.size(); i++) {
        EEAIPathArea *area = manager->mAreas[i];
        t.Put(area != NULL);
        if (area == NULL)
            continue;
        PutArea(t, area);
        PutNumbers(t, area->mSectors);
        t.Put((U32)area->mContinent);
        t.Put((U32)area->mID);
        t.Put(area->mKind);
        t.Put(area->mUnitID);
        t.Put((U32)area->mShipArea);
        t.Put((U32)area->mLandArea);
    }
    t.Put((U32)manager->mForests.size());
    for (i = 0; i < manager->mForests.size(); i++) {
        EEAIForest *forest = manager->mForests[i];
        t.Put(forest != NULL);
        if (forest == NULL)
            continue;
        PutArea(t, forest);
        t.Put(forest->mTreeKind);
        t.Put(forest->mTreeCounts, sizeof(forest->mTreeCounts));
        t.Put((U32)forest->mContinent);
        t.Put((U32)forest->mNumber);
    }
    t.Put((U32)manager->mChokePoints.size());
    for (i = 0; i < manager->mChokePoints.size(); i++) {
        EEAIChokePoint *chokePoint = manager->mChokePoints[i];
        t.Put(chokePoint != NULL);
        if (chokePoint == NULL)
            continue;
        PutArea(t, chokePoint);
        PutNumbers(t, chokePoint->mUnknown68);
        t.Put(chokePoint->mNumber);
        t.Put((U32)chokePoint->mContinent);
    }
    t.Put((U32)manager->mSectors.size());
    for (i = 0; i < manager->mSectors.size(); i++) {
        EEAIPathSector *sector = manager->mSectors[i];
        t.Put(sector != NULL);
        if (sector == NULL)
            continue;
        std::map<U16, EEAIPathSubSector *>::iterator at;
        for (at = sector->mSubSectors.begin(); at != sector->mSubSectors.end(); ++at)
            t.Put((U32)(*at).first);
        t.Put((U32)sector->mContinents.size());
        for (U32 j = 0; j < sector->mContinents.size(); j++)
            t.Put((U32)sector->mContinents[j]->mNumber);
        PutNumbers(t, sector->mAreas);
        t.Put(&sector->mTiles, sizeof(sector->mTiles));
        t.Put(&sector->mPlace, sizeof(sector->mPlace));
        t.Put((U32)sector->mNumber);
    }
    t.Put((U32)manager->mSubSectors.size());
    for (i = 0; i < manager->mSubSectors.size(); i++) {
        EEAIPathSubSector *subSector = manager->mSubSectors[i];
        t.Put(subSector != NULL);
        if (subSector == NULL)
            continue;
        Places tiles;
        subSector->mTiles.BuildPointList(tiles, true);
        PutTiles(t, tiles);
        t.Put((U32)subSector->mNeighbours.size());
        for (U32 j = 0; j < subSector->mNeighbours.size(); j++)
            t.Put((U32)subSector->mNeighbours[j]->mID);
        std::multimap<U16, SubSectorPair>::iterator at;
        for (at = subSector->mBetween.begin(); at != subSector->mBetween.end(); ++at) {
            t.Put((U32)(*at).first);
            t.Put((*at).second.first != NULL ? (S32)(*at).second.first->mID : -1);
            t.Put((*at).second.second != NULL ? (S32)(*at).second.second->mID : -1);
        }
        t.Put(&subSector->mCenter, sizeof(subSector->mCenter));
        t.Put(subSector->mSector != NULL ? (S32)subSector->mSector->mNumber : -1);
        t.Put(subSector->mTileCount);
        t.Put((U32)subSector->mContinent);
        t.Put((U32)subSector->mArea);
        t.Put((U32)subSector->mID);
        t.Put(subSector->mKind);
        t.Put(subSector->mPlayer);
        t.Put(subSector->mUnknown5c);
    }
    PutNumbers(t, manager->mFreeSubSectorIDs);
    PutNumbers(t, manager->mFreeAreaIDs);
    t.Put(manager->mAreasByID.size());
    t.Put(manager->mChangedTiles.size());
    t.Put(&manager->mSectorRegions.mSize, sizeof(manager->mSectorRegions) - 4);
    t.Put(manager->mState);
    t.Put(manager->mLastID);
    t.Put((U32)manager->mNextAreaID);
    t.Put((U32)manager->mLastSubSectorID);
    t.Put(manager->mUnknown114);
    t.Put(manager->mUnknown118);
    for (S32 x = 0; x < sMap->mSize; x++)
        for (S32 y = 0; y < sMap->mSize; y++)
            if (TileAt(x, y) != NULL)
                t.Put(TileAt(x, y)->mUnknown14);
}

// some units come, go, die or change
static void ChangeUnits(Test &t, Places &changed)
{
    S32 size = sMap->mSize;
    S32 x = t.Random(0, size - 1);
    S32 y = t.Random(0, size - 1);
    for (S32 count = t.Random(1, 9); count > 0; count--) {
        S32 i = t.Random(0, kUnits - 1);
        if (t.OneIn(4) && sPlaces[i].GetX() >= 0) {
            x = sPlaces[i].GetX();          // go on from there
            y = sPlaces[i].GetY();
        }
        changed.push_back(sPlaces[i]);
        TakeAway(i);
        sPlaces[i].SetXY(-1, -1);
        if (!t.OneIn(3)) {
            x += t.Random(-1, 1);
            y += t.Random(-1, 1);
            // trees don't come back
            MakeUnit(t, sUnits[i], t.OneIn(6) ? t.Random(0, 2) : t.Random(3, 7));
            Place(i, x, y);
        }
        changed.push_back(sPlaces[i]);
    }
    for (S32 j = changed.size() - 1; j >= 0; j--)
        if (TileAt(changed[j].GetX(), changed[j].GetY()) == NULL)
            changed.erase(changed.begin() + j);
}

// lle's pool of runs of tiles, which both sides take from, gets all the chunks that it
// will need: what a side allocates is compared
struct PoolFiller {
    PoolFiller();
};
static PoolFiller sPoolFiller;              // before the tests, whose blocks are counted

PoolFiller::PoolFiller()
{
    U2DSparseArrayPointContainer container;
    Places tiles;
    for (S32 x = 0; x < 100; x++)
        for (S32 y = 0; y < 400; y++)
            tiles.push_back(U2DPoint<S32>(x, y * 2));
    container.Create(tiles);
}

// probe: what else a test does with the graph, before it's forgotten
static void BuildGraph(Test &t, void (*probe)(Test &, EEAIContinentManager *) = NULL)
{
    EEAIContinentManager *manager;
    void (EEAIContinentManager::*start)(RTSMap *);
    void (EEAIContinentManager::*build)(RTSMap *);
    void (EEAIContinentManager::*note)(Places &);
    bool (EEAIContinentManager::*update)();
    void (*forget)();
    void *tested;

    t.Function(tested);
    t.Find("DAT_00917bc8", manager);
    t.Find("EEAIContinentManager::FUN_00426a47", start);
    t.Find("EEAIContinentManager::FUN_00427d42", build);
    t.Find("EEAIContinentManager::FUN_00422db6", note);
    t.Find("EEAIContinentManager::FUN_004278c3", update);
    t.Find("EEAIContinentManager::FUN_00422af4", forget);
    sUnitVirtuals.Copy("EEComplexUnit::vftable", 0xa0);
    MakeClasses();
    while (t.Case(150)) {
        MakeGround(t);
        (manager->*start)(sMap);
        PutContinents(t, manager);
        (manager->*build)(sMap);
        PutContinents(t, manager);
        PutGraph(t, manager);
        for (S32 i = t.Random(0, 3); i > 0; i--) {
            Places changed;
            ChangeUnits(t, changed);
            (manager->*note)(changed);
            if (t.OneIn(2)) {               // it's never there after a map is made
                for (U32 x = 0; x < manager->mWidth; x++)
                    for (U32 y = 0; y < manager->mHeight; y++)
                        sSubSectorOf[x * manager->mWidth + y] = manager->FUN_0042c557(x, y);
                manager->mTileSubSectors = sSubSectorOf;
            }
            for (S32 turn = 0; turn < 12; turn++)
                if ((manager->*update)())
                    break;
            if (manager->mTileSubSectors != NULL)
                t.Put(sSubSectorOf, manager->mWidth * manager->mHeight * 2);
            manager->mTileSubSectors = NULL;
            PutGraph(t, manager);
        }
        if (probe != NULL)
            probe(t, manager);
        forget();
    }
}

// a tile that exists, often where the last one was
static U2DPoint<S32> RandomTileOnMap(Test &t, U2DPoint<S32> &last)
{
    for (;;) {
        S32 x = t.OneIn(2) ? last.GetX() + t.Random(-1, 1) : t.Random(0, sMap->mSize - 1);
        S32 y = t.OneIn(2) ? last.GetY() + t.Random(-1, 1) : t.Random(0, sMap->mSize - 1);
        if (TileAt(x, y) != NULL) {
            last.SetXY(x, y);
            return last;
        }
        last.SetXY(t.Random(0, sMap->mSize - 1), t.Random(0, sMap->mSize - 1));
    }
}

static S32 UnitIDOn(Test &t, const U2DPoint<S32> &tile)
{
    RTSTUnitList *first = TileAt(tile.GetX(), tile.GetY())->mFirstUnit;
    if (first == NULL || t.OneIn(4))
        return -1;
    return first->mNext != NULL && t.OneIn(2) ? first->mNext->mUnit->mUnitID : first->mUnit->mUnitID;
}

static void ProbeAreaTile(Test &t, EEAIContinentManager *manager)
{
    U2DPoint<S32> last(0, 0);
    static S32 values[kMostTiles * kMostTiles];
    bool (EEAIAStarPathAreaGoal::*belongs)(S32, S32, bool);
    t.Function(belongs);
    S32 i;
    for (i = 0; i < kMostTiles * kMostTiles; i++)
        values[i] = t.OneIn(2) ? 0 : t.Random(-2, 2);
    manager->mUnknownf0 = values;
    for (i = 0; i < 150; i++) {
        EEAIAStarPathAreaGoal goal;
        U2DPoint<S32> tile = RandomTileOnMap(t, last);
        EEAIContinent *continent = manager->FUN_0041c537(tile.GetX(), tile.GetY());
        goal.mMap = sMap;
        goal.mBounds.SetTopLeft(tile);
        goal.mBounds.SetBottomRight(tile);
        if (!t.OneIn(6) && continent != NULL) {
            goal.mContinent = t.OneIn(9) ? (U16)1 : continent->mNumber;
            goal.mContinentKind = t.OneIn(9) ? (unsigned char)t.Random(1, 4) : (unsigned char)continent->mKind;
        }
        goal.mAreaKind = t.Random(0, 15);
        goal.mUnitID = UnitIDOn(t, tile);
        goal.mPlayerNumber = t.Random(0, 2);
        goal.mNextForest = 7;
        t.Put((goal.*belongs)(tile.GetX(), tile.GetY(), false));
        t.Put(&goal.mBounds, sizeof(goal.mBounds));
        t.Put(goal.mUnitID);
        t.Put(goal.mPlayerNumber);
        t.Put(goal.mCount);
        t.Put(goal.mTreeCount1);
        t.Put(goal.mTreeCount2);
        t.Put(goal.mTreeCount3);
        t.Put((U32)goal.mContinent);
        t.Put((U32)goal.mContinentKind);
        t.Put((U32)goal.mForest);
        t.Put(goal.mAreaKind);
    }
    manager->mUnknownf0 = NULL;
}

static void ProbeSectorTile(Test &t, EEAIContinentManager *manager)
{
    U2DPoint<S32> last(0, 0);
    bool (EEAIAStarPathSectorGoal::*belongs)(RTSTile *, S32, S32, bool);
    t.Function(belongs);
    S32 i;
    for (i = 0; i < sMap->mSize * sMap->mSize; i++)
        sGround[i]->mUnknown14 = t.OneIn(2) ? 0 : (signed char)t.Random(-2, 2);
    for (i = 0; i < 150; i++) {
        EEAIAStarPathSectorGoal goal;
        U2DPoint<S32> tile = RandomTileOnMap(t, last);
        EEAIContinent *continent = manager->FUN_0041c537(tile.GetX(), tile.GetY());
        if (continent == NULL)
            continue;
        goal.mMap = sMap;
        goal.mContinent = t.OneIn(9) ? (U16)1 : continent->mNumber;
        goal.mContinentKind = t.OneIn(9) ? (unsigned char)t.Random(1, 4) : (unsigned char)continent->mKind;
        goal.mAreaKind = t.Random(0, 15);
        goal.mUnitID = UnitIDOn(t, tile);
        goal.mPlayerNumber = t.Random(0, 2);
        goal.mSectorBounds.SetTop(tile.GetY() - (t.OneIn(6) ? -1 : t.Random(0, 1)));
        goal.mSectorBounds.SetLeft(tile.GetX() - (t.OneIn(6) ? -1 : t.Random(0, 1)));
        goal.mSectorBounds.SetBottom(tile.GetY() + (t.OneIn(6) ? -1 : t.Random(0, 1)));
        goal.mSectorBounds.SetRight(tile.GetX() + (t.OneIn(6) ? -1 : t.Random(0, 1)));
        t.Put((goal.*belongs)(NULL, tile.GetX(), tile.GetY(), false));
        PutTiles(t, goal.mChangedTiles);
    }
}

// which ship or land area is beside a tile, with numbers that tell which was looked at
static void ProbeShipOrLand(Test &t, EEAIContinentManager *manager)
{
    U2DPoint<S32> last(0, 0);
    U16 (EEAIContinentManager::*find)(S32, const U2DPoint<S32> &, S32);
    static const S32 sKinds[] = { kPathAreaLand, kPathAreaDeepWater, kPathAreaCliff, kPathAreaForest, kPathAreaOutside };
    t.Function(find);
    S32 i;
    for (i = 0; i < 150; i++) {
        for (S32 j = i % 10 == 0 ? manager->mAreas.size() - 1 : -1; j >= 0; j--) {
            if (manager->mAreas[j] != NULL) {
                manager->mAreas[j]->mShipArea = 1000 + j;
                manager->mAreas[j]->mLandArea = 2000 + j;
                manager->mAreas[j]->mKind = sKinds[t.Random(0, 4)];
            }
        }
        U2DPoint<S32> tile = RandomTileOnMap(t, last);
        if (t.OneIn(9))
            tile.SetXY(t.Random(-2, sMap->mSize), t.Random(-2, sMap->mSize));
        t.Put((U32)(manager->*find)(t.OneIn(9) ? 0 : t.Random(1, 2), tile, sKinds[t.Random(0, 4)]));
    }
}

// (VC6's vectors have no swap)
static void Exchange(std::vector<U2DPoint<S32> > &points, std::vector<U2DPoint<S32> > &other)
{
    char held[sizeof(points)];
    memcpy(held, &points, sizeof(points));
    memcpy(&points, &other, sizeof(points));
    memcpy(&other, held, sizeof(points));
}

// the cliffs and shores that make a tile dear, with shores as dense as no map has them
static void ProbeShores(Test &t, EEAIContinentManager *manager)
{
    static S32 values[kMostTiles * kMostTiles];
    void (EEAIContinentManager::*fill)(bool);
    t.Function(fill);
    std::vector<U2DPoint<S32> > shores;
    std::vector<U2DPoint<S32> > others;
    Exchange(shores, manager->mUnknown1c);
    Exchange(others, manager->mUnknown2c);
    for (S32 i = 0; i < 4; i++) {
        S32 x, y;
        S32 sparse = t.Random(1, 4);
        manager->mUnknown1c.clear();
        manager->mUnknown2c.clear();
        for (x = -1; x <= sMap->mSize; x++) {
            for (y = -1; y <= sMap->mSize; y++) {
                if (t.OneIn(sparse))
                    manager->mUnknown1c.push_back(U2DPoint<S32>(x, y));
                if (i % 4 != 3 && t.OneIn(sparse))
                    manager->mUnknown2c.push_back(U2DPoint<S32>(x, y));
                RTSTile *tile = TileAt(x, y);
                if (tile != NULL)
                    tile->mUnknown14 = 5;
            }
        }
        std::sort(manager->mUnknown1c.begin(), manager->mUnknown1c.end());
        std::sort(manager->mUnknown2c.begin(), manager->mUnknown2c.end());
        memset(values, 0, sizeof(values));
        manager->mUnknownf0 = values;
        (manager->*fill)(i % 4 != 1);
        manager->mUnknownf0 = NULL;
        t.Put((U32)manager->mUnknown2c.size());
        t.Put(values, sizeof(values));
        for (x = 0; x < sMap->mSize; x++)
            for (y = 0; y < sMap->mSize; y++)
                if (TileAt(x, y) != NULL)
                    t.Put((S32)TileAt(x, y)->mUnknown14);
    }
    Exchange(shores, manager->mUnknown1c);
    Exchange(others, manager->mUnknown2c);
}

static void ProbeFoundAreas(Test &t, EEAIContinentManager *manager)
{
    void (EEAIAStarPathAreaGoal::*give)();
    static EEAIPathArea *areas[kMostTiles * kMostTiles];
    S32 x, y;
    t.Function(give);
    for (x = 0; x < sMap->mSize; x++)
        for (y = 0; y < sMap->mSize; y++)
            areas[x * sMap->mSize + y] = manager->FUN_00425f16(U2DPoint<S32>(x, y));
    for (S32 i = 0; i < 6; i++) {
        U2DPoint<S32> last(0, 0);
        EEAIAStarPathAreaGoal goal;
        goal.mMap = sMap;
        goal.mWhat = t.OneIn(2) ? (U32)EEAIAStarPathAreaGoal::kFindShipAreas : (U32)EEAIAStarPathAreaGoal::kFindLandAreas;
        goal.mNumber = (U16)t.Random(1, 9);
        goal.mTileAreas = areas;
        goal.mWidth = sMap->mSize;
        for (S32 j = t.Random(0, 20); j > 0; j--) {
            U2DPoint<S32> tile = RandomTileOnMap(t, last);
            if (manager->FUN_00425f16(tile) != NULL)
                goal.mTiles.push_back(tile);
        }
        (goal.*give)();
    }
    PutContinents(t, manager);
    PutGraph(t, manager);
}

DIFFTEST(GraphNearestObstacle, "FUN_00420844") { BuildGraph(t); }
DIFFTEST(GraphIsObstacle, "FUN_00420a98") { BuildGraph(t); }
DIFFTEST(GraphAreaTile, "EEAIAStarPathAreaGoal::FUN_0041d4a0") { BuildGraph(t, ProbeAreaTile); }
DIFFTEST(GraphAreaEnd, "EEAIAStarPathAreaGoal::FUN_0041b627") { BuildGraph(t); }
DIFFTEST(GraphAreaNeighbours, "EEAIAStarPathAreaGoal::FUN_0041b8a6") { BuildGraph(t, ProbeFoundAreas); }
DIFFTEST(GraphSectorTile, "EEAIAStarPathSectorGoal::FUN_0041ec45") { BuildGraph(t, ProbeSectorTile); }
DIFFTEST(GraphShore, "EEAIContinentManager::FUN_00422fa3") { BuildGraph(t); }
DIFFTEST(GraphNeighbour, "EEAIContinentManager::FUN_00423255") { BuildGraph(t); }
DIFFTEST(GraphShores, "EEAIContinentManager::FUN_004235f0") { BuildGraph(t); }
DIFFTEST(GraphNeighbours, "EEAIContinentManager::FUN_00424ddd") { BuildGraph(t); }
DIFFTEST(GraphShipOrLand, "EEAIContinentManager::FUN_00425219") { BuildGraph(t, ProbeShipOrLand); }
DIFFTEST(GraphCliffs, "EEAIContinentManager::FUN_00426577") { BuildGraph(t, ProbeShores); }
DIFFTEST(GraphChangedTile, "EEAIContinentManager::FUN_00426abd") { BuildGraph(t); }
DIFFTEST(GraphUpdate, "EEAIContinentManager::FUN_004278c3") { BuildGraph(t); }

// what a step costs that keeps clear of the enemies
DIFFTEST(AvoidingEnemies, "EEAIGPModifierEnemyAvoidance::FUN_00414b89")
{
    S32 (EEAIGPModifierEnemyAvoidance::*getCost)(EEAIAStarGraphNode *, EEAIPathSubSector *);
    static Made<EEAIGPModifierEnemyAvoidance> modifier;
    static Made<EEAIAStarGraphNode> node;
    static Made<EEAIPathSubSector> subSectors[2];
    static Made<EEAIPathSector> sectors[2];
    RTSRegion<std::pair<U32, S32> > regions[16];

    t.Function(getCost);
    EEInfluenceTable *table = sInfluence;
    EEWorld::DAT_00918300.mInfluence = table;
    table->mWidth = 4;
    table->mHeight = 4;
    table->mRegions = regions;
    table->mUnknown18 = 3;
    while (t.Case(5000)) {
        S32 i;
        table->mTilesPerRegion = t.Random(1, 9);
        for (i = 0; i < 16; i++) {
            regions[i].mUnits.resize(4);
            for (S32 j = 0; j < 4; j++)
                regions[i].mUnits[j] = std::make_pair((U32)j, t.OneIn(8) ? t.Random(-2, 5) : 0);
        }
        for (i = 0; i < 3; i++) {
            sPlayers[i].Clear();
            sPlayers[i]->mPlayerNumber = i;
            for (S32 j = 0; j < 3; j++)
                sPlayers[i]->mIsEnemy[j] = t.OneIn(2);
            EEWorld::DAT_00918300.mPlayers[i] = sPlayers[i];
        }
        for (i = 0; i < 2; i++) {
            sectors[i]->mPlace.SetXY(t.Random(0, 2), t.Random(0, 2));
            subSectors[i]->mSector = sectors[t.Random(0, 1)];
            subSectors[i]->mCenter.SetXY(t.Random(0, 40), t.Random(0, 40));
        }
        node->mSubSector = subSectors[0];
        modifier->mPlayer = t.Random(0, 2);
        t.Put((((EEAIGPModifierEnemyAvoidance *)modifier)->*getCost)(node, subSectors[1]));
    }
}
