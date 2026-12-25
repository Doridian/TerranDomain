// Units on a small map that is made up here: their classes, players and the
// tiles are only the fields that the functions read.
#include "TableFile.h"

#include "../../src/lle/U2DPoint.h"
#define private public
#include "../../src/ee/EEAIContinent.h"
#include "../../src/ee/EEAIContinentManager.h"
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEInfluenceTable.h"
#include "../../src/ee/EEUnit.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEUnitClassUpgrade.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EmpireEarth.h"
#include "../../src/ee/RTSPhysics.h"
#include "../../src/ee/RTSTile.h"

const S32 kSize = 9;                // tiles, both ways
const S32 kThings = 6;

// room for an object that no constructor makes
template <class T>
class Made {
public:
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }
    void Clear() { memset(mBytes, 0, sizeof(mBytes)); }

private:
    U32 mBytes[(sizeof(T) + 3) / 4];
};

static Made<EEMap> sMap;
static Made<RTSTile> sTiles[kSize * kSize];
static RTSTile *sTilePointers[kSize * kSize];
static U32 sSeen[kSize * kSize][2];
static RTSTileUnit sNodes[kThings];
static Made<EEPlayer> sPlayers[3];
static Made<EEUnitClass> sClasses[kThings];
static Made<EEUnitClassUpgrade> sUpgrades[kThings];
static Made<EEComplexUnit> sThings[kThings];
static Made<RTSPhysics> sPhysics;

// the map with nothing on it, the players, and kThings units that stand nowhere
static void MakeWorld(Test &t)
{
    S32 i;

    sMap->mTiles = sTilePointers;
    sMap->mSize = kSize;
    for (i = 0; i < kSize * kSize; i++) {
        sTiles[i].Clear();
        sTilePointers[i] = sTiles[i];
        sTiles[i]->mSeenBy = sSeen[i];
        sSeen[i][0] = t.OneIn(2) ? t.Random() : 0;
        sSeen[i][1] = t.OneIn(2) ? t.Random() : 0;
        sTiles[i]->mUnitCount = t.Random(0, 2);
    }
    for (i = 0; i < 3; i++) {
        sPlayers[i].Clear();
        sPlayers[i]->mPlayerNumber = i;
        sPlayers[i]->mUnknown465 = t.OneIn(5);
        for (S32 j = 0; j < 3; j++)
            sPlayers[i]->mIsEnemy[j] = t.Random(0, 1);
        EEWorld::DAT_00918300.mPlayers[i] = sPlayers[i];
    }
    EEWorld::DAT_00918300.mMap = sMap;
    EEWorld::DAT_00918300.mPlayerCount = 3;
    EEWorld::DAT_00918300.mOwnPlayer = 1;
    sPhysics->mTime = t.Random(0, 100000);
    gPhysicsThread = sPhysics;
    for (i = 0; i < kThings; i++) {
        static const S32 sTypes[] = { 0, 1, 4, 6, 22, 25 };
        sClasses[i].Clear();
        sClasses[i]->mClassType = sTypes[t.Random(0, 5)];
        sClasses[i]->mIndex = t.OneIn(3) ? 42 : 7;
        sClasses[i]->mField_194 = t.Random(0, 3);
        sClasses[i]->mField_3ae = t.OneIn(3);
        sClasses[i]->mIsProjectile = t.OneIn(5);
        sClasses[i]->mSpeed = t.OneIn(2) ? 1.5f : 0.0f;
        sUpgrades[i].Clear();
        sUpgrades[i]->mCarryAmount = t.Random(-1, 3);
        sUpgrades[i]->mHitPoints = t.Random(1, 2);
        sThings[i].Clear();
        EEComplexUnit *thing = sThings[i];
        thing->mClass = sClasses[i];
        thing->mUpgrade = sUpgrades[i];
        thing->mPlayer = sPlayers[t.Random(0, 2)];
        thing->mComplexUnit = t.OneIn(4) ? NULL : thing;
        thing->mTile = sTiles[t.Random(0, kSize * kSize - 1)];
        thing->mHitPoints = t.Random(0, 2);
        thing->mResource = t.Random(0, 8);
        thing->mResourceAmount = t.Random(-1, 2);
        thing->mUnknown340 = RandomBool(t);
        thing->mUnknown346 = RandomBool(t);
    }
}

DIFFTEST(UnitCanGather, "EEUnit::FUN_00616255")
{
    bool (EEUnit::*can)(EEUnit *, U32, U32, bool, bool);
    t.Function(can);
    while (t.Case(20000)) {
        MakeWorld(t);
        EEUnit *unit = sThings[0];
        EEComplexUnit *from = sThings[1];
        from->mComplexUnit = from;
        if (t.OneIn(8))
            EEWorld::DAT_00918300.mMap = NULL;
        U32 x = t.Random(-1, kSize);
        U32 y = t.Random(-1, kSize);
        bool isKnown = RandomBool(t);
        t.Put((unit->*can)(from, x, y, isKnown, RandomBool(t)));
    }
}

DIFFTEST(UnitTileOnLand, "EEUnit::FUN_00616a49")
{
    void (EEUnit::*find)(U2DPoint<S32> &, bool, S32);
    static U16 sContinentOf[kSize * kSize];
    static Made<EEAIContinent> sContinents[4];
    EEAIContinent *continents[4];
    char *manager = (char *)&DAT_00917bc8;      // the fields that its own code reads
    t.Function(find);
    while (t.Case(20000)) {
        S32 i;
        MakeWorld(t);
        for (i = 0; i < 4; i++) {
            continents[i] = sContinents[i];
            sContinents[i]->mIsWater = i == 1 || t.OneIn(4);
        }
        for (i = 0; i < kSize * kSize; i++)
            sContinentOf[i] = t.OneIn(3) ? t.Random(0, 3) : 1;
        *(U16 **)(manager + 0xf4) = sContinentOf;
        *(EEAIContinent ***)(manager + 0x40) = continents;
        DAT_00917bc8.mWidth = kSize;
        DAT_00917bc8.mHeight = kSize;
        EEUnit *unit = sThings[0];
        unit->mTileX = t.Random(-1, kSize);
        unit->mTileY = t.Random(-1, kSize);
        U2DPoint<S32> tile;
        (unit->*find)(tile, RandomBool(t), t.Random(0, 3));
        t.Put(tile.GetX());
        t.Put(tile.GetY());
    }
}

DIFFTEST(UnitHasNeighbour, "EEUnit::FUN_0061648e")
{
    S32 (EEUnit::*look)();
    EEUnit *(*make)();
    t.Function(look);
    t.Find("EEUnit::FUN_006167ab", make);
    while (t.Case(20000)) {
        MakeWorld(t);
        EEUnit *unit = make();
        unit->mClass = sClasses[0];
        unit->mTileX = t.Random(0, kSize - 1);
        unit->mTileY = t.Random(0, kSize - 1);
        unit->mFlags = (unsigned char)t.Random(0, 63) | (t.OneIn(6) ? 0 : 0x20);
        EEWorld::DAT_00918300.mUnknownba0 = t.OneIn(10);
        for (S32 i = 1; i < kThings; i++) {
            // most of them near, and often none
            S32 x = unit->mTileX + t.Random(-3, 4);
            S32 y = unit->mTileY + t.Random(-3, 4);
            if (x < 0 || y < 0 || x >= kSize || y >= kSize || t.OneIn(2))
                continue;
            RTSTile *tile = sTiles[y * kSize + x];
            sNodes[i].mPrevious = NULL;
            sNodes[i].mUnit = sThings[i];
            sNodes[i].mNext = tile->mFirstUnit;
            tile->mFirstUnit = &sNodes[i];
        }
        t.Put((unit->*look)());
        t.Put((U32)unit->mFlags);
        EEWorld::DAT_00918300.mUnknownba0 = false;
        operator delete(unit);
    }
}

// a class's virtual functions, which only note that they were called
static Test *sTest;
static U32 sVirtuals[0x100];

#define NOTE(slot) \
    static void __fastcall Note##slot(void *, void *, EEUnit *unit) \
    { \
        sTest->Put((U32)0x##slot); \
        sTest->Put(unit->mTileX); \
        sTest->Put(unit->mTileY); \
    } \
    static struct Slot##slot { Slot##slot() { sVirtuals[0x##slot / 4] = (U32)Note##slot; } } sSlot##slot;
NOTE(80)
NOTE(84)
NOTE(90)
NOTE(94)

DIFFTEST(UnitToTile, "EEUnit::FUN_00616f9d")
{
    void (EEUnit::*move)(S32, S32, bool);
    EEUnit *(*make)();
    static Made<RTSRegionTable<EEComplexUnit *> > sRegions;
    static Made<EEInfluenceTable> sInfluence;
    static U32 sStrengths[9][4][2];
    static U32 sCells[9][4];
    t.Function(move);
    t.Find("EEUnit::FUN_006167ab", make);
    sTest = &t;
    while (t.Case(20000)) {
        S32 i;
        MakeWorld(t);
        sRegions->mTilesPerRegion = t.Random(2, 3);
        sMap->mUnitRegions = sRegions;
        sInfluence->mTilesPerRegion = 3;
        sInfluence->mWidth = 3;
        sInfluence->mHeight = 3;
        sInfluence->mRegions = (std::vector<std::pair<U32, S32> > *)sCells;
        sInfluence->mUnknown18 = 3;
        for (i = 0; i < 9; i++) {
            sCells[i][1] = (U32)sStrengths[i];
            for (S32 j = 0; j < 4; j++)
                sStrengths[i][j][1] = 2;
        }
        EEWorld::DAT_00918300.mInfluence = sInfluence;
        EEUnit *unit = make();
        unit->mClass = sClasses[0];
        *(U32 **)unit->mClass = sVirtuals;
        unit->mClass->mField_370 = t.Random(0, 2);
        unit->mClass->mTerrain = (unsigned char)t.Random(0, 3);
        unit->mUpgrade = sUpgrades[0];
        unit->mPlayer = sPlayers[1];
        unit->mTileX = t.Random(0, kSize - 1);
        unit->mTileY = t.Random(0, kSize - 1);
        unit->mFlags = 0x20;                    // the look around it takes it away again
        unit->mTile = t.OneIn(5) ? NULL : (RTSTile *)sTiles[0];
        S32 x = t.OneIn(3) ? unit->mTileX : t.Random(0, kSize);
        S32 y = t.OneIn(3) ? unit->mTileY : t.Random(0, kSize);
        EEComplexUnit *complex = sThings[1];
        // the list of units is only sorted anew if it goes to another x
        if (x == unit->mTileX && t.OneIn(2)) {
            complex->mUnknown1cc = complex;
            complex->mCollisionResolutionCount = 3.5f;
            unit->mComplexUnit = complex;
        }
        (unit->*move)(x, y, !t.OneIn(4));
        t.Put(unit->mTileX);
        t.Put(unit->mTileY);
        t.Put((U32)unit->mFlags);
        for (i = 0; i < kSize * kSize && (RTSTile *)sTiles[i] != unit->mTile; i++)
            ;
        t.Put(unit->mTile == NULL ? -1 : i);
        t.Put(complex->mUnknown24c);
        t.Put(complex->mCollisionResolutionCount);
        t.Put(sStrengths, sizeof(sStrengths));
        operator delete(unit);
    }
}
