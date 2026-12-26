// The units near a place or on some tiles, and how far two are from each other.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"

#include "../../src/ee/EEFOFindNewTarget.h"
#include "../../src/ee/RTSRegionTable.h"
#include "../../src/ee/UnitFunctions.h"
#include "../../src/lle/GERectangle.h"

static Made<RTSRegionTable<EEComplexUnit *> > sTable;
static const S32 kRegions = 9;

static S32 UnitIndex(EEComplexUnit *unit)
{
    for (S32 i = 0; i < kThings; i++)
        if ((EEComplexUnit *)sThings[i] == unit)
            return i;
    return -1;
}

static void PlaceUnits(Test &t, RTSRegion<EEComplexUnit *> *regions)
{
    MakeWorld(t);
    sTable->mRegions = regions;
    sTable->mTilesPerRegion = 3;
    sTable->mTilesInRegion = 9;
    sTable->mWidth = 3;
    sTable->mHeight = 3;
    sMap->mUnitRegions = sTable;
    for (S32 i = 0; i < kThings; i++) {
        float x = t.RandomFloat(0.0f, kSize - 0.01f);
        float y = t.RandomFloat(0.0f, kSize - 0.01f);
        GETransformation &location = const_cast<GETransformation &>(sThings[i]->GetLocation());

        location.MakeIdentity();
        location.SetPosition(x, y, 1.0f);
        location.SetElement(0, 1, t.RandomFloat(-1.0f, 1.0f));
        location.SetElement(1, 1, t.RandomFloat(-1.0f, 1.0f));
        sThings[i]->mUnitID = 100 - i;
        sThings[i]->mTileX = (S32)x;
        sThings[i]->mTileY = (S32)y;
        sClasses[i]->mInnerCollisionSphere = t.RandomFloat(0.1f, 3.0f);
        regions[(S32)x / 3 * 3 + (S32)y / 3].mUnits.push_back(sThings[i]);
        if (t.OneIn(3))                                         // one that is in two
            regions[t.Random(0, kRegions - 1)].mUnits.push_back(sThings[i]);
    }
}

DIFFTEST(UnitsNearPlace, "FUN_00635f39")
{
    S32 (*find)(const GE3DPoint &, float, std::vector<EEComplexUnit *> &);
    t.Function(find);
    while (t.Case(5000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        std::vector<EEComplexUnit *> units;

        PlaceUnits(t, regions);
        if (t.OneIn(2))
            units.push_back(sThings[0]);                        // is dropped
        GE3DPoint center(t.RandomFloat(-1.0f, 10.0f), t.RandomFloat(-1.0f, 10.0f), 0.0f);
        t.Put(find(center, t.RandomFloat(0.0f, 6.0f), units));
        for (U32 i = 0; i < units.size(); i++)
            t.Put(UnitIndex(units[i]));
    }
}

DIFFTEST(DistanceOfUnits, "FUN_006309d0")
{
    float (*distance)(EEComplexUnit *, EEComplexUnit *);
    t.Function(distance);
    while (t.Case(3000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];

        PlaceUnits(t, regions);
        t.Put(distance(sThings[t.Random(0, kThings - 1)], sThings[t.Random(0, kThings - 1)]));
    }
}

static Test *sTest;

class Any {};                                                   // for a constructor

static double __cdecl RangeOf(EEComplexUnit *unit, EEUnit *target, float x, float y)
{
    sTest->Put(UnitIndex(unit));
    sTest->Put(UnitIndex((EEComplexUnit *)target));
    sTest->Put(x);
    sTest->Put(y);
    return sTest->RandomFloat(0.0f, 20.0f);
}

DIFFTEST(TargetInMeleeRange, "EEFOFindNewTargetInMeleeRange::EEFOFindNewTargetInMeleeRange")
{
    void *(Any::*make)(EEComplexUnit *, EEUnit *);
    t.Find("??0EEFOFindNewTargetInMeleeRange@@QAE@PAVEEComplexUnit@@PAVEEUnit@@@Z", make);
    sTest = &t;
    Replace(t, "FUN_00633541", (void *)RangeOf);
    while (t.Case(1000)) {
        U32 test[4];

        MakeWorld(t);
        (((Any *)test)->*make)(sThings[t.Random(0, kThings - 1)], sThings[t.Random(0, kThings - 1)]);
        t.Put(UnitIndex((EEComplexUnit *)test[1]));
        t.Put(UnitIndex((EEComplexUnit *)test[2]));
        t.Put(*(float *)&test[3]);
    }
}

// Those on the tiles of an area, and those in its hull: templates over a test
// that holds the area alone.
static bool __fastcall IsOnTile(EEAIArea *area, int, const U2DPoint<S32> &tile)
{
    sTest->Put(&tile, 8);
    return area->mHull.FUN_0040dda4(tile) && (tile.GetX() * 5 + tile.GetY() * 3) % 4 < 2;
}

static void UnitsOfArea(Test &t)
{
    const S32 kAreas = 8;
    EEAIArea *areas[kAreas];
    S32 (*find)(const U2DRectangle<S32> &, std::vector<EEComplexUnit *> &, EEAIArea *const &, bool);
    t.Function(find);
    sTest = &t;
    // the tiles' pools would count as what a side does to the heap
    Replace(t, "EEAIArea::FUN_0040dd2e", (void *)IsOnTile);
    for (S32 i = 0; i < kAreas; i++) {
        std::vector<U2DPoint<S32> > corners;
        S32 left = i % 3;
        S32 top = i % 4;
        S32 right = 5 + i % 4;
        S32 bottom = 8 - i % 2;
        corners.push_back(U2DPoint<S32>(left, top));
        corners.push_back(U2DPoint<S32>(right, top));
        corners.push_back(U2DPoint<S32>(right, bottom));
        corners.push_back(U2DPoint<S32>(left, bottom));
        areas[i] = new EEAIContinent;
        areas[i]->mHull.SetPoints(corners, false);
    }
    while (t.Case(5000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        std::vector<EEComplexUnit *> units;
        U2DRectangle<S32> bounds;

        PlaceUnits(t, regions);
        if (t.OneIn(2))
            units.push_back(sThings[0]);
        bounds.SetTopLeft(U2DPoint<S32>(t.Random(-1, 4), t.Random(-1, 4)));
        bounds.SetBottomRight(U2DPoint<S32>(t.Random(4, 9), t.Random(4, 9)));
        t.Put(find(bounds, units, areas[t.Random(0, kAreas - 1)], t.OneIn(2)));
        for (U32 j = 0; j < units.size(); j++)
            t.Put(UnitIndex(units[j]));
    }
}

DIFFTEST(UnitsOnTiles,
         "?FUN_00488b73@@YAJABV?$U2DRectangle@J@@AAV?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@ABUIsOnTiles@@_N@Z")
{
    UnitsOfArea(t);
}

DIFFTEST(UnitsInHull,
         "?FUN_00488b73@@YAJABV?$U2DRectangle@J@@AAV?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@ABUIsInHull@@_N@Z")
{
    UnitsOfArea(t);
}
