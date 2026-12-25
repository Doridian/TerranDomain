// EEUnit, on a small map.
#include "SmallWorld.h"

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
