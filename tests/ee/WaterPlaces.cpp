// Where a ship comes out of a building, and the tiles in a sector around a place.
// The manager's areas are answered here.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#include "../../src/ee/UnitFunctions.h"

typedef std::vector<U2DPoint<S32> > Tiles;

static U32 sWater;
static U32 sUsual;                                      // of ten: how often a place is good

static void PutTiles(Test &t, const Tiles &tiles)
{
    t.Put((U32)tiles.size());
    for (U32 i = 0; i < tiles.size(); i++)
        t.Put(&tiles[i], 8);
}

static U32 __fastcall WaterAt(void *, int, const U2DPoint<S32> &tile, S32 which)
{
    sTest->Put(&tile, 8);
    sTest->Put(which);
    return 0xcdcd0000 | (sTest->Random(0, 9) < sUsual ? sWater : 3);
}

static U32 __fastcall WaterOf(void *) { return 0xcdcd0000 | sWater; }

static U32 __fastcall IsConnected(void *, int, const Tiles &tiles)
{
    PutTiles(*sTest, tiles);
    return 0xcdcdcd00 | (sTest->Random(0, 9) < sUsual);
}

static U32 __fastcall IsApart(void *, int, const Tiles &tiles)
{
    PutTiles(*sTest, tiles);
    return 0xcdcdcd00 | (sTest->Random(0, 9) >= sUsual);
}

static void __fastcall ToMiddle(EEComplexUnit *unit, int, float &x, float &y)
{
    PutThing(*sTest, unit);
    sTest->Put(x);
    sTest->Put(y);
    x += 0.5f * unit->mClass->mField_194;
    y += 0.5f * unit->mClass->mField_194;
}

DIFFTEST(SectorTiles, "FUN_00635463")
{
    void (*sector)(const GE3DPoint &, float, float, float, S32, Tiles &);

    t.Function(sector);
    while (t.Case(20000)) {
        GE3DPoint center(t.RandomFloat(-1.0f, 20.0f), t.RandomFloat(-1.0f, 20.0f), t.RandomFloat(0.0f, 3.0f));
        float from = t.RandomFloat(-7.0f, 7.0f);
        Tiles tiles;

        if (t.OneIn(3))
            tiles.push_back(U2DPoint<S32>(t.Random(0, 9), t.Random(0, 9)));
        sector(center, t.RandomFloat(0.0f, 8.0f), from, from + t.RandomFloat(0.0f, 3.0f), t.Random(-1, 9), tiles);
        PutTiles(t, tiles);
    }
}

static void PlaceShips(Test &t)
{
    static const S32 sFamilies[] = { 18, 17, 0 };
    static const S32 sIndexes[] = { 65, 36, 7, 7, 7, 7 };

    MakeWorld(t);
    for (S32 i = 0; i < kThings; i++) {
        EEComplexUnit *thing = sThings[i];
        EEUnitClass *unitClass = sClasses[i];
        GETransformation &location = const_cast<GETransformation &>(thing->GetLocation());

        thing->mUnitID = i + 1;
        thing->mTileX = i == 0 ? t.Random(3, 5) : t.Random(0, kSize - 1);
        thing->mTileY = i == 0 ? t.Random(3, 5) : t.Random(0, kSize - 1);
        thing->mHitPoints = t.Random(-1, 2);
        location.MakeIdentity();
        location.SetPosition(thing->mTileX + 0.5f, thing->mTileY + 0.5f, 1.0f);
        unitClass->mClassType = 1;
        unitClass->mTerrain = t.Random(0, 7);
        unitClass->mField_249 = t.OneIn(3);
        unitClass->mFamily = sFamilies[t.Random(0, 2)];
        unitClass->mIndex = sIndexes[t.Random(0, 5)];
        unitClass->mField_194 = i == 0 ? t.Random(1, 2) : 1;
        if (i == 0 || !t.OneIn(5)) {
            RTSTile *tile = sTilePointers[thing->mTileY * kSize + thing->mTileX];
            sNodes[i].mUnit = thing;
            sNodes[i].mNext = tile->mFirstUnit;
            tile->mFirstUnit = &sNodes[i];
        }
    }
    sThings[0]->mComplexUnit = sThings[0];
    sThings[0]->mUnknown224 = t.OneIn(5) ? 6.2f : t.RandomFloat(0.0f, 7.0f);
}

DIFFTEST(SectorUnits, "FUN_00636125")
{
    S32 (*sector)(const GE3DPoint &, float, float, float, S32, std::vector<EEComplexUnit *> &);

    t.Function(sector);
    while (t.Case(20000)) {
        PlaceShips(t);
        GE3DPoint center(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 0.0f);
        float from = t.RandomFloat(-7.0f, 7.0f);
        std::vector<EEComplexUnit *> units;

        t.Put(sector(center, t.RandomFloat(0.0f, 8.0f), from, from + t.RandomFloat(0.0f, 6.0f), t.Random(0, 9), units));
        for (U32 i = 0; i < units.size(); i++)
            PutThing(t, units[i]);
    }
}

DIFFTEST(ShipPlace, "FUN_0062d91e")
{
    static const float sSizes[] = { 0.5f, 1.0f, 2.0f, 2.5f, 3.0f, 3.5f, 5.0f };
    bool (*place)(const GE3DPoint &, EEUnitClass *, EEUnit *, bool, GETransformation &);

    t.Function(place);
    sTest = &t;
    Replace(t, "EEAIContinentManager::FUN_00425f9f", (void *)WaterAt);
    Replace(t, "EEAIContinentManager::FUN_0042566f", (void *)IsConnected);
    Replace(t, "EEAIContinentManager::FUN_00425601", (void *)IsApart);
    Replace(t, "EEComplexUnit::FUN_005ecb38", (void *)WaterOf);
    Replace(t, "EEComplexUnit::FUN_005ec443", (void *)ToMiddle);
    while (t.Case(20000)) {
        PlaceShips(t);
        GE3DPoint from(t.RandomFloat(-20.0f, 20.0f), t.RandomFloat(-20.0f, 20.0f), t.RandomFloat(0.0f, 3.0f));
        GETransformation location;

        sWater = t.OneIn(10) ? 0 : t.Random(1, 2);
        sUsual = t.Random(3, 10);
        location.MakeIdentity();
        location.SetPosition(1.0f, 2.0f, t.RandomFloat(-1.0f, 1.0f));
        sClasses[1]->mOuterCollisionSphere = sSizes[t.Random(0, 6)];
        sClasses[1]->mInnerCollisionSphere = sSizes[t.Random(0, 6)];
        t.Put(place(from, sClasses[1], sThings[0], t.OneIn(2), location));
        t.Put(&location, sizeof(location));
        t.Put(sThings[0]->mUnknown224);
    }
}
