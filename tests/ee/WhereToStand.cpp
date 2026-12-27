// Where a unit goes to be near another or to fire at it: the tiles and points
// around, their order, and which are taken. What they ask is answered here.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#include "../../src/ee/EEActiveGroup.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/UnitFunctions.h"

typedef std::vector<U2DPoint<S32> > Tiles;

static const S32 kLands = 4;
static Virtuals sUnitTable;
static Virtuals sClassTable;
static Virtuals sGateTable;
static Made<EEGraphicObject> sGraphics[kThings];
static Made<EEActiveGroup> sGroup;
static EEAIContinent *sLands[kLands];
static U16 sLandOf[kSize * kSize];
static bool sConnected[kLands * kLands];

// a chance in ten of the other answer
static U32 Mostly(bool usual) { return sTest->OneIn(10) == usual ? 0xcdcdcd00 : 0xcdcdcd01; }

static void PutTiles(Test &t, Tiles &tiles)
{
    t.Put((U32)tiles.size());
    for (U32 i = 0; i < tiles.size(); i++)
        t.Put(&tiles[i], 8);
}

static void AddTiles(Tiles &tiles, S32 least, S32 most)
{
    for (S32 i = sTest->Random(least, most); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(sTest->Random(0, 8), sTest->Random(0, 8)));
}

static U32 __fastcall MayStand(EEUnit *there, int, EEUnit *unit)
{
    sTest->Put("may stand");
    PutThing(*sTest, there);
    PutThing(*sTest, unit);
    return Mostly(true);
}

static U32 __fastcall IsUnitGone(EEUnit *unit)
{
    sTest->Put("gone");
    PutThing(*sTest, unit);
    return Mostly(false);
}

static U32 __fastcall IsClassPassable(EEUnitClass *) { return Mostly(false); }
static U32 __fastcall IsFlat(EEUnitClass *unitClass) { return unitClass->mField_3ae ? 0xcdcdcd01 : 0xcdcdcd00; }

static void MakeTables(Test &t)
{
    sTest = &t;
    sUnitTable.Copy("EEComplexUnit::vftable", 60);
    sUnitTable.Set(18, (void *)MayStand);
    sUnitTable.Set(22, (void *)IsUnitGone);
    sClassTable.Copy("EEUnitClass::vftable", 60);
    sClassTable.Set(21, (void *)IsClassPassable);
    sClassTable.Set(23, (void *)IsFlat);
    sGateTable.Copy("EEUCGate::vftable", 60);
    for (S32 i = 1; i < kLands; i++) {
        sLands[i] = new EEAIContinent;
        sLands[i]->mNumber = i;
    }
    ((U32 *)&DAT_00917bc8.mContinents)[1] = (U32)sLands;
    ((U32 *)&DAT_00917bc8.mContinents)[2] = (U32)(sLands + kLands);
    ((U32 *)&DAT_00917bc8.mContinents)[3] = (U32)(sLands + kLands);
    DAT_00917bc8.mTileContinents = sLandOf;
    DAT_00917bc8.mUnknownfc = sConnected;
    DAT_00917bc8.mContinentCount = kLands;
    DAT_00917bc8.mWidth = kSize;
    DAT_00917bc8.mHeight = kSize;
}

// the manager's lists are only lent
static void PutBack()
{
    ((U32 *)&DAT_00917bc8.mContinents)[1] = 0;
    DAT_00917bc8.mTileContinents = NULL;
    DAT_00917bc8.mUnknownfc = NULL;
}

static void PlaceUnits(Test &t)
{
    static const S32 sTypes[] = { 5, 13, 22, 26 };
    static const float sSizes[] = { 0.3f, 0.5f, 0.6f, 1.0f, 1.5f, 3.0f };
    S32 i;

    MakeWorld(t);
    sMap->mLeftEdge = t.Random(0, 4);
    sMap->mRightEdge = t.Random(10, 16);
    sMap->mPlayableHeight = t.Random(4, 8);
    for (i = 0; i < kSize * kSize; i++) {
        sLandOf[i] = t.Random(0, kLands - 1);
        sTiles[i]->mHeight = t.RandomFloat(0.0f, 2.0f);
        sTiles[i]->mFirstUnit = NULL;
    }
    for (i = 0; i < kLands * kLands; i++)
        sConnected[i] = t.OneIn(2);
    for (i = 0; i < kThings; i++) {
        EEComplexUnit *thing = sThings[i];
        EEUnitClass *unitClass = sClasses[i];
        float x = t.RandomFloat(0.0f, kSize - 0.01f);
        float y = t.RandomFloat(0.0f, kSize - 0.01f);
        GETransformation &location = const_cast<GETransformation &>(thing->GetLocation());

        location.MakeIdentity();
        location.SetPosition(x, y, t.RandomFloat(0.0f, 3.0f));
        thing->mModel.SetScale(t.RandomFloat(0.5f, 2.0f));
        sUnitTable.Give(thing);
        sClassTable.Give(unitClass);
        thing->mTileX = (S32)x;
        thing->mTileY = (S32)y;
        thing->mTile = sTiles[thing->mTileX * kSize + thing->mTileY];
        thing->mLink = thing->mComplexUnit == NULL ? NULL : (RTSUnitLink *)&sNodes[i];
        thing->mUnknown2e0 = t.Random(0, 3);
        thing->mActiveGroup = t.OneIn(2) ? NULL : (EEActiveGroup *)sGroup;
        unitClass->mClassType = sTypes[t.Random(0, 3)];
        unitClass->mTerrain = 1 << t.Random(0, 2);
        unitClass->mInnerCollisionSphere = sSizes[t.Random(0, 5)];
        unitClass->mUnknown619 = t.OneIn(5);
        unitClass->mField_37c = t.OneIn(2);
        unitClass->mField_208 = t.OneIn(2);
        unitClass->mIsInSet9 = t.OneIn(3);
        unitClass->mIndex = t.OneIn(5) ? 42 : t.OneIn(5) ? 240 : 7;
        for (S32 j = 0; j < 17; j++)
            unitClass->mCanEnter[j] = !t.OneIn(4);
        sGraphics[i].Clear();
        sGraphics[i]->mModel = t.OneIn(3) ? NULL : (GEModel *)sMade;
        sGraphics[i]->mLastAttackPoint.SetXYZ(t.RandomFloat(-1.0f, 1.0f), t.RandomFloat(-1.0f, 1.0f), 0.5f);
        sUpgrades[i]->mGraphic = sGraphics[i];
        sUpgrades[i]->mSpeed = t.OneIn(2) ? 0.0f : 1.5f;
        sUpgrades[i]->mRange = t.RandomFloat(0.0f, 9.0f);
    }
}

static void PutLocation(Test &t, GE3DPoint &location) { t.Put(&location, sizeof(location)); }

static void __cdecl Sides(S32 x, S32 y, S32 width, Tiles &tiles)
{
    sTest->Put("sides");
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(width);
    AddTiles(tiles, 0, 6);
}

static void __cdecl Corners(bool isPastWalls, S32 x, S32 y, S32 width, Tiles &tiles)
{
    sTest->Put(isPastWalls);
    Sides(x, y, width, tiles);
}

DIFFTEST(TilesAround, "FUN_0062c443")
{
    void (*around)(const GE3DPoint &, S32, S32, S32, S32, bool, Tiles &);
    t.Function(around);
    MakeTables(t);
    Replace(t, "FUN_00630c3b", (void *)Sides);
    Replace(t, "FUN_00631425", (void *)Corners);
    while (t.Case(5000)) {
        Tiles tiles;
        GE3DPoint from(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 0.0f);

        AddTiles(tiles, 0, 2);
        around(from, t.Random(0, 8), t.Random(0, 8), t.Random(1, 4), t.Random(-1, 4), t.OneIn(2), tiles);
        PutTiles(t, tiles);
    }
    PutBack();
}

static U32 __cdecl CanStand(const U2DPoint<S32> &tile, EEComplexUnit *unit)
{
    sTest->Put("stand");
    sTest->Put(&tile, 8);
    PutThing(*sTest, unit);
    return sTest->OneIn(2) ? 0xcdcdcd01 : 0xcdcdcd00;
}

static U32 __cdecl IsFree(EEComplexUnit *unit, EEUnitClass *unitClass, S32 x, S32 y, S32 size, S32 toX, S32 toY, bool isMiddle,
                          GE3DPoint *location)
{
    sTest->Put("free");
    PutThing(*sTest, unit);
    sTest->Put(unitClass == NULL);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(size);
    sTest->Put(toX);
    sTest->Put(toY);
    sTest->Put(isMiddle);
    location->SetXYZ(toX + 0.25f, toY + 0.75f, 1.0f);
    return sTest->OneIn(2) ? 0xcdcdcd01 : 0xcdcdcd00;
}

static EEAIContinent *__fastcall LandOf(EEUnitClass *unitClass, int, EEUnit *unit, EEUnit *other)
{
    sTest->Put(unitClass->mIndex);
    PutThing(*sTest, unit);
    PutThing(*sTest, other);
    return sTest->OneIn(4) ? NULL : sLands[sTest->Random(1, kLands - 1)];
}

DIFFTEST(FirstFreeTile, "FUN_0062c697")
{
    bool (*first)(Tiles &, EEComplexUnit *, EEUnit *, bool, GE3DPoint &);
    t.Function(first);
    MakeTables(t);
    Replace(t, "FUN_0062c7c8", (void *)CanStand);
    Replace(t, "FUN_0062bfca", (void *)IsFree);
    Replace(t, "EEUnitClass::FUN_00620b3a", (void *)LandOf);
    Watch(t, "FUN_00637d65", "_iiiippp:b");
    while (t.Case(10000)) {
        Tiles tiles;
        GE3DPoint location(0.0f, 0.0f, 0.0f);

        PlaceUnits(t);
        AddTiles(tiles, 0, 8);
        t.Put(first(tiles, sThings[0], sThings[t.Random(0, kThings - 1)], t.OneIn(2), location));
        PutLocation(t, location);
    }
    PutBack();
}

static S32 __fastcall Depth(EEAIContinentManager *, int, S32 x, S32 y)
{
    sTest->Put(x);
    sTest->Put(y);
    return sTest->Random(-1, 1);
}

DIFFTEST(TileToStandOn, "FUN_0062c7c8")
{
    bool (*canStand)(const U2DPoint<S32> &, EEComplexUnit *);
    t.Function(canStand);
    MakeTables(t);
    Replace(t, "EEAIContinentManager::FUN_00425632", (void *)Depth);
    while (t.Case(20000)) {
        U2DPoint<S32> tile(t.Random(-1, 9), t.Random(-1, 9));
        S32 count = t.Random(0, 3);

        PlaceUnits(t);
        if (tile.GetX() >= 0 && tile.GetY() >= 0 && tile.GetX() < kSize && tile.GetY() < kSize) {
            for (S32 i = 0; i < count; i++) {
                sNodes[i].mUnit = sThings[i + 1];
                sNodes[i].mNext = i + 1 < count ? &sNodes[i + 1] : NULL;
            }
            sTiles[tile.GetX() * kSize + tile.GetY()]->mFirstUnit = count > 0 ? &sNodes[0] : NULL;
        }
        t.Put(canStand(tile, sThings[0]));
    }
    PutBack();
}

static void __cdecl SquareAround(const GE3DPoint &from, S32 x, S32 y, S32 size, S32 distance, bool isPastWalls, Tiles &tiles)
{
    sTest->Put("around");
    sTest->Put(&from, sizeof(from));
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(size);
    sTest->Put(distance);
    sTest->Put(isPastWalls);
    tiles.clear();
    AddTiles(tiles, 0, 6);
}

static U32 __cdecl FirstFree(Tiles &tiles, EEComplexUnit *unit, EEUnit *other, bool isBlockedOk, GE3DPoint &location)
{
    sTest->Put("first free");
    PutTiles(*sTest, tiles);
    PutThing(*sTest, unit);
    PutThing(*sTest, other);
    sTest->Put(isBlockedOk);
    if (sTest->OneIn(3))
        return 0xcdcdcd00;
    location.SetXYZ(1.0f, 2.0f, 3.0f);
    return 0xcdcdcd01;
}

DIFFTEST(PlaceToFireFrom, "FUN_0062cf6a")
{
    void (*find)(EEComplexUnit *, EEUnit *, GE3DPoint &);
    t.Function(find);
    MakeTables(t);
    Replace(t, "FUN_0062c443", (void *)SquareAround);
    Replace(t, "FUN_0062c697", (void *)FirstFree);
    Watch(t, "FUN_00633541", "_uu:d");
    Watch(t, "FUN_0063189c", "_uu:b");
    Watch(t, "FUN_00631444", "_uu:b");
    Watch(t, "FUN_00631935", "_uuf:b");
    Watch(t, "FUN_00632cf4", "_uuL:b");
    Watch(t, "FUN_0062cd76", "_uu:v");
    while (t.Case(10000)) {
        static const S32 sTypes[] = { kClassProjectile, kClassBomb, 5 };
        GE3DPoint location(0.0f, 0.0f, 0.0f);

        PlaceUnits(t);
        sClasses[0]->mField_3b0 = t.OneIn(3);
        sClasses[0]->mField_dc = t.OneIn(3) ? NULL : (EEUnitClass *)sClasses[5];
        sClasses[5]->mClassType = sTypes[t.Random(0, 2)];
        find(sThings[0], sThings[t.Random(1, kThings - 1)], location);
        PutLocation(t, location);
    }
    PutBack();
}

static S32 __cdecl UnitsNear(const GE3DPoint &location, float radius, std::vector<EEComplexUnit *> &units)
{
    // the place's height isn't set
    sTest->Put(&location, 8);
    sTest->Put(radius);
    units.clear();
    for (S32 i = sTest->Random(0, 4); i > 0; i--)
        units.push_back(sThings[sTest->Random(1, kThings - 1)]);
    return units.size();
}

static U32 __fastcall IsTaken(EEActiveGroup *, int, const GE3DPoint &location)
{
    sTest->Put("taken");
    sTest->Put(&location, 8);
    return Mostly(false);
}

DIFFTEST(PlaceBesideMoving, "FUN_0063234d")
{
    bool (*find)(EEComplexUnit *, EEUnit *, GE3DPoint &);
    t.Function(find);
    MakeTables(t);
    Replace(t, "FUN_0062c7c8", (void *)CanStand);
    Replace(t, "FUN_0063603b", (void *)UnitsNear);
    Replace(t, "EEActiveGroup::FUN_005df185", (void *)IsTaken);
    while (t.Case(20000)) {
        GE3DPoint location(0.0f, 0.0f, 0.0f);

        PlaceUnits(t);
        // close together
        for (S32 i = 1; i < kThings; i++) {
            sThings[i]->mTileX = t.Random(3, 5);
            sThings[i]->mTileY = t.Random(3, 5);
            sThings[i]->mTile = sTiles[sThings[i]->mTileX * kSize + sThings[i]->mTileY];
        }
        t.Put(find(sThings[0], sThings[t.Random(1, kThings - 1)], location));
        t.Put(&location, 8);
    }
    PutBack();
}

static void __cdecl TilesBeside(EEComplexUnit *unit, EEUnit *other, S32 distance, bool isPastWalls, bool asClass, Tiles &tiles)
{
    PutThing(*sTest, unit);
    PutThing(*sTest, other);
    sTest->Put(distance);
    sTest->Put(isPastWalls);
    sTest->Put(asClass);
    AddTiles(tiles, 0, 8);
}

static EEAIPathArea *sAreas[3];

// always the same area for a tile, as an order needs that
static EEAIPathArea *__fastcall AreaOf(EEAIContinentManager *, int, const U2DPoint<S32> &tile)
{
    S32 which = (tile.GetX() + tile.GetY()) % 4;
    return which == 3 ? NULL : sAreas[which];
}

static U16 __fastcall AreaFor(EEAIContinentManager *, int, const U2DPoint<S32> &tile, S32 which)
{
    sTest->Put(&tile, 8);
    sTest->Put(which);
    return (U16)sTest->Random(0, 1);
}

DIFFTEST(PlaceBeside, "FUN_0063286b")
{
    bool (*find)(EEComplexUnit *, EEUnit *, GE3DPoint &);
    t.Function(find);
    MakeTables(t);
    for (S32 i = 0; i < 3; i++) {
        sAreas[i] = new EEAIPathArea;
        sAreas[i]->mID = i;
    }
    Replace(t, "FUN_0062c315", (void *)TilesBeside);
    Replace(t, "FUN_0062c697", (void *)FirstFree);
    Watch(t, "FUN_0063234d", "_uuL:b");
    Replace(t, "EEAIContinentManager::FUN_00425f16", (void *)AreaOf);
    Replace(t, "EEAIContinentManager::FUN_00425f9f", (void *)AreaFor);
    while (t.Case(10000)) {
        GE3DPoint location(0.0f, 0.0f, 0.0f);

        PlaceUnits(t);
        S32 target = t.Random(1, kThings - 1);
        if (t.OneIn(8))
            sThings[target]->mUpgrade = NULL;
        t.Put(find(sThings[0], sThings[target], location));
        PutLocation(t, location);
    }
    PutBack();
}

static void __cdecl WallTiles(Tiles &from, EEPlayer *player, EEUnitClass *unitClass, Tiles &walls)
{
    PutTiles(*sTest, from);
    sTest->Put(player->mPlayerNumber);
    sTest->Put(unitClass->mIndex);
    AddTiles(walls, 2, 6);
}

DIFFTEST(OwnSideOfWall, "FUN_00632a8b")
{
    void (*keep)(EEComplexUnit *, EEComplexUnit *, Tiles &);
    t.Function(keep);
    MakeTables(t);
    Replace(t, "FUN_00631d51", (void *)WallTiles);
    while (t.Case(10000)) {
        Tiles tiles;
        S32 count = t.Random(3, 5);

        PlaceUnits(t);
        for (S32 i = 0; i < count; i++) {
            EEComplexUnit *part = sThings[i + 1];
            part->mUnknown1cc = i == 0 ? NULL : (EEComplexUnit *)sThings[i];
            part->mUnknown1d0 = i == count - 1 ? NULL : (EEComplexUnit *)sThings[i + 2];
        }
        EEComplexUnit *wall = sThings[t.Random(1, count)];
        if (t.OneIn(2)) {
            wall->mClass->mClassType = kClassGate;
            sGateTable.Give(wall->mClass);
        }
        AddTiles(tiles, 0, 10);
        keep(sThings[0], wall, tiles);
        PutTiles(t, tiles);
    }
    PutBack();
}

static S32 __cdecl UnitsOn(S32 x, S32 y, std::vector<EEUnit *> &units)
{
    sTest->Put(x);
    sTest->Put(y);
    units.clear();
    for (S32 i = sTest->Random(0, 4); i > 0; i--)
        units.push_back(sThings[sTest->Random(0, kThings - 1)]);
    return units.size();
}

static void __cdecl Points(float diameter, S32 size, S32 x, S32 y, bool isMiddle, float &firstX, float &firstY, float &stepX,
                           float &stepY, S32 &count)
{
    sTest->Put(diameter);
    sTest->Put(size);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(isMiddle);
    firstX = sTest->RandomFloat(0.0f, 1.0f);
    firstY = sTest->RandomFloat(0.0f, 1.0f);
    stepX = sTest->OneIn(3) ? 0.0f : sTest->RandomFloat(-0.6f, 0.6f);
    stepY = sTest->OneIn(3) ? 0.0f : sTest->RandomFloat(-0.6f, 0.6f);
    count = sTest->Random(0, 6);
}

DIFFTEST(PointOnTile, "FUN_0062bfca")
{
    bool (*find)(EEComplexUnit *, EEUnitClass *, S32, S32, S32, S32, S32, bool, GE3DPoint *);
    t.Function(find);
    MakeTables(t);
    Replace(t, "FUN_00636417", (void *)UnitsOn);
    Replace(t, "FUN_0062a886", (void *)Points);
    Replace(t, "EEActiveGroup::FUN_005df185", (void *)IsTaken);
    while (t.Case(30000)) {
        GE3DPoint location(0.0f, 0.0f, 0.0f);

        PlaceUnits(t);
        for (S32 i = 0; i < kThings; i++) {
            sThings[i]->mTileX = t.Random(3, 4);
            sThings[i]->mTileY = t.Random(3, 4);
            sThings[i]->mTile = sTiles[sThings[i]->mTileX * kSize + sThings[i]->mTileY];
        }
        bool isUnit = !t.OneIn(4);
        t.Put(find(isUnit ? (EEComplexUnit *)sThings[0] : NULL, isUnit && t.OneIn(2) ? NULL : (EEUnitClass *)sClasses[t.Random(0, 5)],
                   t.Random(0, 8), t.Random(0, 8), t.Random(1, 3), t.Random(3, 4), t.Random(3, 4), t.OneIn(2), &location));
        PutLocation(t, location);
    }
    PutBack();
}

// Which of two comes first, by the unit that the order holds
struct AnyOrder {
    EEComplexUnit *mUnit;
};

template <class Point, class Before>
static void CompareOrders(Test &t, Before before, const Point &)
{
    MakeTables(t);
    while (t.Case(5000)) {
        PlaceUnits(t);
        AnyOrder order;
        Point a(t.Random(0, 8), t.Random(0, 8));
        Point b(t.Random(0, 8), t.Random(0, 8));

        order.mUnit = sThings[0];
        t.Put((order.*before)(a, b));
        t.Put((order.*before)(a, a));
    }
    PutBack();
}

DIFFTEST(OrderTilesByUnit, "TileNearUnit::operator()")
{
    bool (AnyOrder::*before)(const U2DPoint<S32> &, const U2DPoint<S32> &) const;
    t.Function(before);
    CompareOrders(t, before, U2DPoint<S32>(0, 0));
}

DIFFTEST(OrderPlacesByUnit, "PlaceNearUnit::operator()")
{
    bool (AnyOrder::*before)(const GE2DPoint &, const GE2DPoint &) const;
    t.Function(before);
    CompareOrders(t, before, GE2DPoint(0.0f, 0.0f));
}

DIFFTEST(OrderTilesByTile, "TileNearTile::operator()")
{
    bool (AnyOrder::*before)(const U2DPoint<S32> &, const U2DPoint<S32> &) const;
    t.Function(before);
    while (t.Case(5000)) {
        U2DPoint<S32> tile(t.Random(0, 8), t.Random(0, 8));
        U2DPoint<S32> a(t.Random(0, 8), t.Random(0, 8));
        U2DPoint<S32> b(t.Random(0, 8), t.Random(0, 8));

        t.Put((((AnyOrder *)&tile)->*before)(a, b));
        t.Put((((AnyOrder *)&tile)->*before)(a, a));
    }
}

DIFFTEST(TilesOnMap, "FUN_00635aed")
{
    void (*clean)(Tiles &);
    t.Function(clean);
    MakeTables(t);
    while (t.Case(10000)) {
        Tiles tiles;

        PlaceUnits(t);
        for (S32 i = t.Random(0, 9); i > 0; i--)
            tiles.push_back(U2DPoint<S32>(t.Random(-2, 10), t.Random(-2, 10)));
        clean(tiles);
        PutTiles(t, tiles);
    }
    PutBack();
}

DIFFTEST(TilesSoFar, "FUN_00635b6e")
{
    void (*around)(S32, S32, S32, S32, bool, Tiles &);
    t.Function(around);
    MakeTables(t);
    while (t.Case(10000)) {
        Tiles tiles;

        PlaceUnits(t);
        AddTiles(tiles, 0, 2);
        around(t.Random(0, 8), t.Random(0, 8), t.Random(1, 3), t.Random(-1, 3), t.OneIn(2), tiles);
        PutTiles(t, tiles);
    }
    PutBack();
}

static void __cdecl SquareSoFar(S32 x, S32 y, S32 size, S32 distance, bool isPastWalls, Tiles &tiles)
{
    SquareAround(GE3DPoint(0.0f, 0.0f, 0.0f), x, y, size, distance, isPastWalls, tiles);
}

static double __cdecl NearestOf(EEUnit *unit, S32 x, S32 y, S32 *nearestX, S32 *nearestY)
{
    PutThing(*sTest, unit);
    sTest->Put(x);
    sTest->Put(y);
    *nearestX = sTest->Random(0, 8);
    *nearestY = sTest->Random(0, 8);
    return 1.0;
}

static void __fastcall GroundAt(void *, int, const GE3DPoint &point, GE3DPoint &ground)
{
    PutLocation(*sTest, const_cast<GE3DPoint &>(point));
    ground.SetXYZ(point.GetX(), point.GetY(), 2.5f);
}

typedef bool PlaceAt(const GE3DPoint &, EEUnit *, EEUnitClass *, S32, S32, S32, S32, bool, bool, bool, bool,
                     GETransformation &, EEUnit *);
typedef bool PlaceOf(const GE3DPoint &, EEUnitClass *, S32, S32, S32, S32, bool, bool, bool, GETransformation &, EEUnit *);

static void PlaceAround(Test &t, PlaceAt *place, PlaceOf *placeOf)
{
    MakeTables(t);
    Replace(t, "FUN_0062c443", (void *)SquareAround);
    Replace(t, "FUN_00635b6e", (void *)SquareSoFar);
    Replace(t, "FUN_006310b7", (void *)NearestOf);
    Replace(t, "FUN_0062bfca", (void *)IsFree);
    Replace(t, "EEMap::FUN_004c0201", (void *)GroundAt);
    Watch(t, "FUN_00637d65", "_iiiippp:b");
    Watch(t, "EEMap::FUN_0051216a", "m:f");
    Watch(t, "EEMap::FUN_00512257", "m:f");
    while (t.Case(20000)) {
        GE3DPoint from(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 2.0f));
        GETransformation location;

        PlaceUnits(t);
        location.MakeIdentity();
        for (S32 i = 0; i < 2; i++) {
            sClasses[i]->mField_1c8 = t.OneIn(2);
            sClasses[i]->mField_1c9 = t.OneIn(2);
        }
        EEUnit *unit = sThings[0];
        EEUnit *other = t.OneIn(2) ? NULL : (EEUnit *)sThings[2];
        EEUnitClass *unitClass = t.OneIn(2) && place != NULL ? NULL : (EEUnitClass *)sClasses[1];
        S32 x = t.Random(0, 8);
        S32 y = t.Random(0, 8);
        S32 size = t.Random(1, 4);
        S32 distance = t.Random(-1, 4);
        bool isPastWalls = t.OneIn(2);
        bool isInside = t.OneIn(2);
        bool isNearest = t.OneIn(2);
        bool overWater = t.OneIn(2);
        if (place != NULL)
            t.Put(place(from, unit, unitClass, x, y, size, distance, isPastWalls, isInside, isNearest, overWater, location,
                        other));
        else
            t.Put(placeOf(from, unitClass, x, y, size, distance, isPastWalls, isNearest, overWater, location, other));
        t.Put(&location, sizeof(location));
    }
    PutBack();
}

DIFFTEST(PlaceAtSquare, "FUN_0062e201")
{
    PlaceAt *place;
    t.Function(place);
    PlaceAround(t, place, NULL);
}

DIFFTEST(PlaceAtSquareForClass, "FUN_0062e1cf")
{
    PlaceOf *place;
    t.Function(place);
    PlaceAround(t, NULL, place);
}

static void __cdecl EnemiesOf(EEComplexUnit *unit, std::vector<EEComplexUnit *> &units)
{
    PutThing(*sTest, unit);
    for (S32 i = sTest->Random(0, kThings - 1); i > 0; i--)
        units.push_back(sThings[i]);
}

DIFFTEST(PlaceToFleeTo, "FUN_00630466")
{
    bool (*flee)(EEComplexUnit *, GE2DPoint &);
    t.Function(flee);
    MakeTables(t);
    Replace(t, "FUN_0063133a", (void *)EnemiesOf);
    while (t.Case(40000)) {
        GE2DPoint location(-1.0f, -1.0f);

        PlaceUnits(t);
        sUpgrades[0]->mLineOfSight = t.OneIn(5) ? 0.0f : t.RandomFloat(0.0f, 6.0f);
        if (t.OneIn(4))
            const_cast<GETransformation &>(sThings[2]->GetLocation()) = sThings[1]->GetLocation();
        t.Put(flee(sThings[0], location));
        t.Put(&location, 8);
    }
    PutBack();
}
