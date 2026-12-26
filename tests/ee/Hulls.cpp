// The convex hulls of whole numbers, which the path finding's areas have: lle's
// template (tests/lle/Terrain.cpp has the ones of floats).
#include "../difftest/Difftest.h"

#define private public
#define protected public
#include "../../src/lle/U2DConvexHull.h"
#undef protected
#undef private

typedef U2DConvexHull<S32> Hull;
typedef U2DPolygon<S32> TilesPolygon;
typedef U2DPoint<S32> Tile;
typedef std::vector<Tile> Tiles;

static Tile RandomTile(Test &t, S32 reach)
{
    Tile tile;
    tile.SetXY(t.Random(-reach, reach), t.Random(-reach, reach));
    return tile;
}

// The points as they are, in any order: SetPoints isn't called.
static Hull *MakeHull(Test &t, S32 least, S32 most, S32 reach)
{
    Hull *hull = new Hull;
    *(void **)hull = t.Address("U2DConvexHull<long>::vftable");
    hull->mArea = 0.0f;
    for (S32 count = t.Random(least, most); count > 0; count--)
        hull->mPoints.push_back(RandomTile(t, reach));
    return hull;
}

// near each other, or far: whole numbers cut off more of what is near
static S32 RandomReach(Test &t) { return t.OneIn(2) ? 4 : t.OneIn(2) ? 30 : 400; }

static void PutTile(Test &t, const Tile &tile)
{
    t.Put(tile.GetX());
    t.Put(tile.GetY());
}

static void PutHull(Test &t, Hull *hull)
{
    t.Put((U32)hull->mPoints.size());
    for (U32 i = 0; i < hull->mPoints.size(); i++)
        PutTile(t, hull->mPoints[i]);
    t.Put(&hull->mBounds, sizeof hull->mBounds);
    PutTile(t, hull->mCenter);
    t.Put(hull->mArea);
}

DIFFTEST(TilesHullSetPoints, "U2DConvexHull<long>::SetPoints")
{
    void (Hull::*setPoints)(const Tiles &, bool);
    t.Function(setPoints);
    while (t.Case(5000)) {
        S32 reach = RandomReach(t);
        Hull *hull = MakeHull(t, 0, 5, reach);
        Tiles tiles;
        S32 count = t.OneIn(10) ? t.Random(17, 40) : t.Random(0, 9);
        for (S32 i = 0; i < count; i++) {
            tiles.push_back(RandomTile(t, reach));
            if (t.OneIn(6))
                tiles.push_back(tiles[t.Random(0, tiles.size() - 1)]);
        }
        (hull->*setPoints)(tiles, false);
        PutHull(t, hull);
        delete hull;
    }
}

DIFFTEST(TilesHullValidate, "U2DConvexHull<long>::Validate")
{
    void (Hull::*validate)(bool);
    t.Function(validate);
    while (t.Case(5000)) {
        Hull *hull = MakeHull(t, 0, t.OneIn(10) ? 40 : 9, RandomReach(t));
        bool isValid = t.OneIn(3);
        if (isValid) {                  // each only once: a square's corners, some of them
            hull->mPoints.clear();
            for (S32 i = t.Random(0, 4); i > 0; i--) {
                Tile corner;
                corner.SetXY(i == 1 || i == 2 ? 7 : -3, i > 2 ? 9 : 2);
                hull->mPoints.push_back(corner);
            }
        }
        (hull->*validate)(isValid);
        PutHull(t, hull);
        delete hull;
    }
}

DIFFTEST(TilesHullArea, "U2DConvexHull<long>::ComputeArea")
{
    double (Hull::*compute)();
    t.Function(compute);
    while (t.Case(5000)) {
        Hull *hull = MakeHull(t, 0, 9, RandomReach(t));
        t.Put((hull->*compute)());
        t.Put(hull->mArea);
        delete hull;
    }
}

DIFFTEST(TilesHullTileRows, "U2DConvexHull<long>::GetTileRows")
{
    void (Hull::*getRows)(Hull::Rows &) const;
    t.Function(getRows);
    while (t.Case(3000)) {
        Hull *hull = MakeHull(t, 0, 8, t.OneIn(2) ? 4 : 30);
        Hull::Rows rows;
        (hull->*getRows)(rows);
        t.Put((U32)rows.size());
        for (Hull::Rows::iterator row = rows.begin(); row != rows.end(); ++row) {
            t.Put((*row).first);
            t.Put((*row).second.first);
            t.Put((*row).second.second);
        }
        delete hull;
    }
}

DIFFTEST(TilesProjectedPoint, "U2DPolygon<long>::GetProjectedPoint")
{
    Tile (TilesPolygon::*project)(const Tile &, float, const Tile &, const Tile &) const;
    t.Function(project);
    while (t.Case(5000)) {
        S32 reach = RandomReach(t);
        Hull *hull = MakeHull(t, 0, 0, reach);
        Tile point = RandomTile(t, reach);
        Tile start = t.OneIn(8) ? point : RandomTile(t, reach);
        Tile end = t.OneIn(8) ? start : t.OneIn(8) ? point : RandomTile(t, reach);
        PutTile(t, (hull->*project)(point, t.RandomFloat(-1.0f, 1.0f), start, end));
        delete hull;
    }
}

DIFFTEST(TilesClosestPoint, "U2DPolygon<long>::GetClosestPoint")
{
    Tile (TilesPolygon::*getClosest)(const Tile &) const;
    t.Function(getClosest);
    while (t.Case(5000)) {
        S32 reach = RandomReach(t);
        Hull *hull = MakeHull(t, 0, 7, reach);
        for (S32 i = 0; i < 5; i++)
            PutTile(t, (hull->*getClosest)(RandomTile(t, reach + 2)));
        delete hull;
    }
}

DIFFTEST(TilesClosestPoints, "U2DPolygon<long>::GetClosestPoints")
{
    void (TilesPolygon::*getClosest)(const TilesPolygon &, Tile &, Tile &) const;
    t.Function(getClosest);
    while (t.Case(4000)) {
        S32 reach = RandomReach(t);
        Hull *hull = MakeHull(t, 0, 6, reach);
        Hull *other = MakeHull(t, 1, 6, reach);
        Tile point = RandomTile(t, 5);
        Tile othersPoint = RandomTile(t, 5);
        (hull->*getClosest)(*other, point, othersPoint);
        PutTile(t, point);
        PutTile(t, othersPoint);
        delete hull;
        delete other;
    }
}
