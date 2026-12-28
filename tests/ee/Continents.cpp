// Continents and what else the path finding divides the map into: the functions
// that don't match byte for byte. docs/PATHFINDING.md.
#define protected public
#include "../../src/lle/U2DConvexHull.h"
#undef protected
#include "Watch.h"

#define private public
#define protected public
#include "../../src/ee/EEAIForest.h"
#include "../../src/ee/EEAIPathSubSector.h"
#include "../../src/ee/EEUCGate.h"
#include "../../src/ee/EEUnitAction.h"
#undef protected
#undef private

typedef std::vector<U2DPoint<S32> > Tiles;

const S32 kContinents = 5;

static U16 sContinentOf[kSize * kSize];
static bool sConnected[kContinents * kContinents];
static EEAIContinent *sContinents[kContinents];     // the first is none
static EEAIPathArea *sAreas[4];
static Virtuals sContinentVirtuals;

static EEAIContinent *__fastcall ContinentOf(EEAIContinentManager *, int, U32 x, U32 y)
{
    return x < kSize && y < kSize ? sContinents[sContinentOf[x * kSize + y]] : NULL;
}

static EEAIContinent *__fastcall ContinentAt(EEAIContinentManager *, int, const U2DPoint<S32> &tile)
{
    return ContinentOf(NULL, 0, tile.GetX(), tile.GetY());
}

static EEAIPathArea *__fastcall AreaAt(EEAIContinentManager *, int, const U2DPoint<S32> &tile)
{
    return tile.GetX() * 5 % 7 == 0 ? NULL : sAreas[(tile.GetX() * 3 + tile.GetY()) % 4];
}

static U16 __fastcall ShipsAt(EEAIContinentManager *, int, const U2DPoint<S32> &tile, S32 which)
{
    sTest->Put(&tile, 8);
    sTest->Put(which);
    EEAIPathArea *area = AreaAt(NULL, 0, tile);
    return area != NULL ? area->mShipArea : (U16)0;
}

static S32 AnyNumber(S32 first, S32 last, URandom &)
{
    sTest->Put(first);
    sTest->Put(last);
    return sTest->Random(first, last);
}

static U2DPoint<S32> RandomTile(Test &t, S32 low, S32 high) { return U2DPoint<S32>(t.Random(low, high), t.Random(low, high)); }

static void SetUp(Test &t)
{
    sTest = &t;
    for (S32 i = 1; i < kContinents; i++)
        sContinents[i] = new EEAIContinent;
    for (S32 j = 0; j < 4; j++)
        sAreas[j] = new EEAIPathArea;
    ((U32 *)&DAT_00917bc8.mContinents)[1] = (U32)sContinents;
    ((U32 *)&DAT_00917bc8.mContinents)[2] = (U32)(sContinents + kContinents);
    ((U32 *)&DAT_00917bc8.mContinents)[3] = (U32)(sContinents + kContinents);
    DAT_00917bc8.mTileContinents = sContinentOf;
    DAT_00917bc8.mUnknownfc = sConnected;
    DAT_00917bc8.mContinentCount = kContinents;
    DAT_00917bc8.mWidth = kSize;
    DAT_00917bc8.mHeight = kSize;
}

// Vectors of a manager that are lent to it must not be freed
static void PutBack()
{
    ((U32 *)&DAT_00917bc8.mContinents)[1] = 0;
    DAT_00917bc8.mTileContinents = NULL;
    DAT_00917bc8.mUnknownfc = NULL;
}

static void MakeContinents(Test &t)
{
    S32 i;
    MakeWorld(t);
    for (i = 0; i < kSize * kSize; i++)
        sContinentOf[i] = (U16)t.Random(0, kContinents - 1);
    for (i = 0; i < kContinents * kContinents; i++)
        sConnected[i] = !t.OneIn(3);
    for (i = 1; i < kContinents; i++) {
        sContinents[i]->mNumber = (U16)i;
        sContinents[i]->mKind = (unsigned char)t.Random(1, 4);
    }
    for (i = 0; i < 4; i++)
        sAreas[i]->mShipArea = (U16)t.Random(0, 3);
}

static void PutTiles(Test &t, const Tiles &tiles)
{
    t.Put(tiles.size());
    for (U32 i = 0; i < tiles.size(); i++)
        t.Put(&tiles[i], 8);
}

static S32 NumberOf(EEAIContinent *continent) { return continent == NULL ? -1 : continent->mNumber; }

DIFFTEST(ManagerStarts, "EEAIContinentManager::EEAIContinentManager")
{
    static Made<EEAIContinentManager> sManager;
    void (__fastcall *make)(void *);
    t.Function(make);
    while (t.Case(300)) {
        memset((void *)(EEAIContinentManager *)sManager, 0xcd, sizeof(EEAIContinentManager));
        make(sManager);
        t.Put(sManager->mAreasByID.size());
        t.Put(sManager->mAreasByID.begin() == sManager->mAreasByID.end());
        t.Put(sManager->mChangedTiles.size());
        t.Put(sManager->mChangedTiles.begin() == sManager->mChangedTiles.end());
        for (U32 *vector = (U32 *)&sManager->mUnknown1c; vector < (U32 *)&sManager->mSectorRegions; vector += 4)
            t.Put(vector + 1, 12);
        t.Put(&sManager->mSectorRegions.mSize, sizeof(EEAIContinentManager) - 0xe0 - 3);
    }
}

DIFFTEST(CanGetTo, "EEAIContinentManager::FUN_004256be")
{
    bool (EEAIContinentManager::*can)(EEComplexUnit *, S32, S32) const;
    t.Function(can);
    SetUp(t);
    Watch(t, "EEComplexUnit::FUN_005ecb38", ":r");
    Watch(t, "EEAIContinentManager::FUN_00425f9f", "ti:r");
    while (t.Case(100000)) {
        MakeContinents(t);
        EEComplexUnit *unit = sThings[0];
        unit->mTileX = t.OneIn(9) ? t.Random(-1, kSize) : t.Random(0, kSize - 1);
        unit->mTileY = t.OneIn(9) ? t.Random(-1, kSize) : t.Random(0, kSize - 1);
        unit->mClass->mTerrain = (unsigned char)t.Random(0, 15);
        U2DPoint<S32> to = t.OneIn(9) ? RandomTile(t, -1, kSize) : RandomTile(t, 0, kSize - 1);
        t.Put((DAT_00917bc8.*can)(unit, to.GetX(), to.GetY()));
    }
    PutBack();
}

DIFFTEST(ChokePointsOf, "EEAIContinentManager::FUN_00425834")
{
    void (EEAIContinentManager::*get)(std::vector<EEAIChokePoint *> &, U16, bool) const;
    EEAIChokePoint *chokePoints[6];
    std::vector<EEAIChokePoint *> found;
    t.Function(get);
    SetUp(t);
    U32 *all = (U32 *)&DAT_00917bc8.mChokePoints;
    while (t.Case(50000)) {
        MakeContinents(t);
        U32 count = t.Random(0, 6);
        for (S32 i = 0; i < 6; i++)
            chokePoints[i] = t.OneIn(4) ? NULL : (EEAIChokePoint *)(i + 1);        // only their pointers are read
        all[1] = count != 0 ? (U32)chokePoints : 0;
        all[2] = all[3] = count != 0 ? (U32)(chokePoints + count) : 0;
        for (S32 j = 1; j < kContinents; j++) {
            sContinents[j]->mChokePoints.clear();
            for (U32 k = 0; k < count; k++)
                if (t.OneIn(2))
                    sContinents[j]->mChokePoints.push_back(t.Random(0, count - 1));
        }
        (DAT_00917bc8.*get)(found, (U16)t.Random(0, kContinents - 1), RandomBool(t));
        t.Put(found.size());
        for (U32 n = 0; n < found.size(); n++)
            t.Put((U32)found[n]);
        if (found.size() > 20)
            found.clear();
    }
    all[1] = 0;
    PutBack();
}

static U2DPoint<S32> *__fastcall SomeTileOf(EEAIContinent *continent, int, U2DPoint<S32> *result, const U2DPoint<S32> &tile)
{
    sTest->Put((U32)continent->mNumber);
    sTest->Put(&tile, 8);
    *result = RandomTile(*sTest, 0, kSize - 1);
    return result;
}

DIFFTEST(NearestLand, "EEAIContinentManager::FUN_004258f9")
{
    U2DPoint<S32> (EEAIContinentManager::*find)(const U2DPoint<S32> &) const;
    t.Function(find);
    SetUp(t);
    sContinentVirtuals.Copy("EEAIContinent::vftable", 14);
    sContinentVirtuals.Set(5, (void *)SomeTileOf);
    for (S32 i = 1; i < kContinents; i++)
        sContinentVirtuals.Give(sContinents[i]);
    while (t.Case(60000)) {
        MakeContinents(t);
        for (S32 j = 1; j < kContinents; j++)
            if (t.OneIn(2))
                sContinents[j]->mKind = kContinentLand;
        U2DPoint<S32> tile = t.OneIn(9) ? RandomTile(t, -1, kSize) : RandomTile(t, 0, kSize - 1);
        U2DPoint<S32> result = (DAT_00917bc8.*find)(tile);
        t.Put(&result, 8);
    }
    PutBack();
}

DIFFTEST(AnyContinent, "EEAIContinentManager::FUN_00426168")
{
    EEAIContinent *(EEAIContinentManager::*find)(unsigned char, URandom &);
    t.Function(find);
    SetUp(t);
    Replace(t, "FUN_0063323f", (void *)AnyNumber);
    while (t.Case(50000)) {
        MakeContinents(t);
        t.Put(NumberOf((DAT_00917bc8.*find)((unsigned char)t.Random(0, 4), sPhysics->mRandom)));
    }
    PutBack();
}

DIFFTEST(BesideContinent, "EEAIContinentManager::FUN_004262ff")
{
    bool (EEAIContinentManager::*find)(S32, S32, Tiles &, U16) const;
    Tiles tiles;
    t.Function(find);
    SetUp(t);
    while (t.Case(50000)) {
        MakeContinents(t);
        U2DPoint<S32> tile = RandomTile(t, -1, kSize);
        t.Put((DAT_00917bc8.*find)(tile.GetX(), tile.GetY(), tiles, (U16)t.Random(0, kContinents - 1)));
        PutTiles(t, tiles);
    }
    PutBack();
}

DIFFTEST(ShoreInReach, "EEAIContinent::FUN_00421946")
{
    void (EEAIContinent::*find)(std::vector<U16> &, Tiles &);
    Tiles tiles;
    t.Function(find);
    SetUp(t);
    Replace(t, "EEAIContinentManager::FUN_00425f16", (void *)AreaAt);
    Replace(t, "EEAIContinentManager::FUN_00425f9f", (void *)ShipsAt);
    Replace(t, "EEAIContinentManager::FUN_0042c4c2", (void *)ContinentAt);
    while (t.Case(30000)) {
        std::vector<U16> areas;
        MakeContinents(t);
        EEAIContinent *continent = sContinents[1];
        continent->mShore.clear();
        S32 i;
        for (i = t.Random(0, 6); i > 0; i--)
            continent->mShore.push_back(RandomTile(t, 0, kSize - 1));
        for (i = t.Random(0, 3); i > 0; i--)
            areas.push_back((U16)(t.OneIn(8) ? 0 : t.Random(1, 5)));
        (continent->*find)(areas, tiles);
        PutTiles(t, tiles);
    }
    PutBack();
}

DIFFTEST(SortsShore, "EEAIContinent::FUN_0042217c")
{
    void (EEAIContinent::*sort)(bool);
    t.Function(sort);
    EEAIContinent *continent = new EEAIContinent;
    while (t.Case(5000)) {
        continent->mShore.clear();
        for (S32 i = t.OneIn(3) ? t.Random(0, 200) : t.Random(0, 20); i > 0; i--)
            continent->mShore.push_back(RandomTile(t, 0, t.OneIn(2) ? 3 : 20));
        (continent->*sort)(RandomBool(t));
        PutTiles(t, continent->mShore);
    }
}

DIFFTEST(RegionsOfArea, "EEAIArea::FUN_004112a0")
{
    static Made<EEInfluenceTable> sTable;
    void (EEAIArea::*find)(EEInfluenceTable *);
    t.Function(find);
    EEAIContinent *area = new EEAIContinent;
    while (t.Case(20000)) {
        sTable->mTilesPerRegion = t.Random(1, 9);
        area->mHull.mBounds.SetTopLeft(RandomTile(t, -20, 200));
        area->mHull.mBounds.SetBottomRight(RandomTile(t, -20, 200));
        (area->*find)(t.OneIn(20) ? NULL : (EEInfluenceTable *)sTable);
        t.Put(&area->mRegions, sizeof(area->mRegions));
    }
}

DIFFTEST(EdgeOfHull, "EEAIArea::FUN_004115eb")
{
    void (EEAIArea::*find)(Tiles &);
    t.Function(find);
    EEAIContinent *area = new EEAIContinent;
    while (t.Case(5000)) {
        Tiles corners;
        Tiles tiles;
        // a box with its corners cut, counterclockwise
        S32 cut = t.Random(1, 4);
        S32 right = t.Random(9, 30);
        S32 top = t.Random(9, 30);
        corners.push_back(U2DPoint<S32>(cut, 0));
        corners.push_back(U2DPoint<S32>(right - cut, 0));
        corners.push_back(U2DPoint<S32>(right, t.Random(1, 4)));
        corners.push_back(U2DPoint<S32>(right, top - cut));
        corners.push_back(U2DPoint<S32>(right - t.Random(1, 4), top));
        corners.push_back(U2DPoint<S32>(0, top - cut));
        area->mHull.SetPoints(corners, true);
        if (t.OneIn(3))
            tiles.push_back(corners[0]);
        (area->*find)(tiles);
        PutTiles(t, tiles);
    }
}

DIFFTEST(KindOfForest, "EEAIForest::FUN_0042ca9d")
{
    void (EEAIForest::*find)();
    t.Function(find);
    EEAIForest *forest = new EEAIForest;
    while (t.Case(5000)) {
        forest->mTreeKind = t.Random(-1, 4);
        for (S32 i = 0; i < 3; i++)
            forest->mTreeCounts[i] = t.Random(-1, 3);
        (forest->*find)();
        t.Put(forest->mTreeKind);
    }
}

static U2DPoint<S32> sPoints[4];

static U2DPoint<S32> *__fastcall PointOf(void *, int, U2DPoint<S32> *result, S32 index)
{
    *result = sPoints[index];
    return result;
}

// lle's, which both sides call: the containers' pools would count as what a side does to the heap
static void ReplacePoints()
{
    U2DPoint<S32> (U2DSparseArrayPointContainer::*get)(S32) const = &U2DSparseArrayPointContainer::operator[];
    unsigned char *code = *(unsigned char **)&get;
    if (code[0] == 0xff && code[1] == 0x25)     // through the table of imports
        code = **(unsigned char ***)(code + 2);
    WriteJump(code, (void *)PointOf);
}

DIFFTEST(GateLetsThrough, "EEAIPathSubSector::FUN_0042e9de")
{
    static Made<EEUnitAction> sActions[kThings];
    static Virtuals sGate;
    bool (EEAIPathSubSector::*open)(U32);
    t.Function(open);
    sTest = &t;
    sGate.Copy("EEUCGate::vftable", 60);
    Watch(t, "EEUCGate::FUN_00414bea", "u:b");
    EEAIPathSubSector *subSector = new EEAIPathSubSector;
    ReplacePoints();
    while (t.Case(50000)) {
        S32 i;
        MakeWorld(t);
        subSector->mTiles.mSize = t.Random(0, 4);
        for (i = 0; i < 4; i++)
            sPoints[i] = t.OneIn(9) ? RandomTile(t, -1, kSize) : RandomTile(t, 0, 2);
        for (i = 0; i < kThings; i++) {
            RTSTile *tile = sTilePointers[t.Random(0, 2) * kSize + t.Random(0, 2)];
            sNodes[i].mUnit = t.OneIn(8) ? NULL : (EEComplexUnit *)sThings[i];
            sNodes[i].mNext = tile->mFirstUnit;
            tile->mFirstUnit = &sNodes[i];
            sGate.Give((EEUnitClass *)sClasses[i]);
            sClasses[i]->mClassType = t.OneIn(2) ? kClassGate : 6;
            sThings[i]->mComplexUnit = sThings[i];
            sThings[i]->mUnknown33c = t.OneIn(3);
            sActions[i]->mState = t.OneIn(3) ? 0 : kStateClosed;
            sThings[i]->mAction = t.OneIn(6) ? NULL : (EEUnitAction *)sActions[i];
        }
        t.Put((subSector->*open)(t.Random(0, 2)));
    }
}
