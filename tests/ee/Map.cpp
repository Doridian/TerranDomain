// The map: a whole one (WholeMap.h).
#include "../difftest/Difftest.h"
#include "WholeMap.h"

// a part of the map, often over its edge
static void RandomPart(Test &t, EEMap *map, S32 &low, S32 &high)
{
    low = t.Random(-1, map->mSize - 1);
    high = t.Random(low, low + 6);
}

DIFFTEST(TileTerrain, "EETile::FUN_0051a04e")
{
    void (EETile::*set)(U32, const U2DPoint<S32> &, RTSMap *);
    t.Function(set);
    MapSide side(t);
    while (t.Case(300)) {
        side.Make(t.OneIn(2));
        for (S32 i = 0; i < 20; i++) {
            U2DPoint<S32> at(t.Random(0, side.mMap->mSize), t.Random(0, side.mMap->mSize));
            EETile *tile = (EETile *)side.mMap->GetTile(at.GetX(), at.GetY());
            if (tile != NULL) {
                tile->mHeight = t.RandomFloat(-0.6f, 0.2f);
                (tile->*set)(t.Random(0, 10), at, side.mMap);
            }
        }
        side.Put();
    }
}

DIFFTEST(MapSteepness, "RTSMap::FUN_00517c10")
{
    S32 (RTSMap::*steepness)(U32, U32);
    t.Function(steepness);
    MapSide side(t);
    while (t.Case(200)) {
        side.Make(t.OneIn(2));
        for (S32 x = 0; x <= side.mMap->mSize; x++)
            for (S32 y = 0; y <= side.mMap->mSize; y++)
                t.Put((side.mMap->*steepness)(x, y));
    }
}

DIFFTEST(MapColorsBack, "RTSMap::FUN_00518435")
{
    void (RTSMap::*restore)();
    t.Function(restore);
    MapSide side(t);
    static RTSColoredRectangle rectangles[4];
    while (t.Case(200)) {
        side.Make(false);
        std::vector<RTSColoredRectangle> &list = side.mMap->mColoredRectangles;
        U32 *words = (U32 *)&list;
        U32 before[4];
        S32 count = t.Random(0, 4);
        memcpy(before, words, sizeof(before));
        for (S32 i = 0; i < count; i++) {
            RandomPart(t, side.mMap, rectangles[i].mLeft, rectangles[i].mRight);
            RandomPart(t, side.mMap, rectangles[i].mBottom, rectangles[i].mTop);
            rectangles[i].mColors = new unsigned char[64];
            for (S32 j = 0; j < 64; j++)
                rectangles[i].mColors[j] = (unsigned char)t.Random(0, kColors - 1);
        }
        words[1] = (U32)rectangles;
        words[2] = (U32)(rectangles + count);
        words[3] = (U32)(rectangles + 4);
        (side.mMap->*restore)();
        t.Put(words[2] - words[1]);
        memcpy(words, before, sizeof(before));
        for (S32 k = 0; k < 4; k++)
            rectangles[k].mColors = NULL;       // it deleted them
        side.Put();
    }
}

DIFFTEST(MapSetHeight, "RTSMap::FUN_00518cb8")
{
    void (RTSMap::*set)(S32 &, S32 &, S32 &, S32 &, float, float, float, float, bool);
    t.Function(set);
    MapSide side(t);
    while (t.Case(200)) {
        S32 left;
        S32 right;
        S32 bottom;
        S32 top;
        side.Make(t.OneIn(2));
        if (t.OneIn(2)) {
            left = right = t.Random(0, side.mMap->mSize);
            bottom = top = t.Random(0, side.mMap->mSize);
        } else {
            RandomPart(t, side.mMap, left, right);
            RandomPart(t, side.mMap, bottom, top);
        }
        float limit = t.OneIn(2) ? side.mMap->mMaximumSlope : t.RandomFloat(0.1f, 2.0f);
        (side.mMap->*set)(left, right, top, bottom, t.RandomFloat(-2.0f, 2.0f), limit, t.RandomFloat(0.1f, 1.0f),
                          t.RandomFloat(0.1f, 1.0f), !t.OneIn(3));
        t.Put(left);
        t.Put(right);
        t.Put(bottom);
        t.Put(top);
        side.Put();
    }
}

DIFFTEST(MapAreas, "RTSMap::FUN_005191ec")
{
    void (RTSMap::*show)(const std::vector<U2DRectangle<S32> > &);
    t.Function(show);
    MapSide side(t);
    side.Make(false);
    while (t.Case(1000)) {
        static S32 areas[6][4];
        U32 vector[4] = { 0, (U32)areas, 0, 0 };
        U32 count = t.Random(0, 6);
        for (U32 i = 0; i < count; i++) {
            U2DRectangle<S32> &area = *(U2DRectangle<S32> *)areas[i];
            S32 left = t.Random(0, 8);
            S32 low = t.Random(0, 8);
            area.SetLeft(left);
            area.SetTop(low);
            area.SetRight(left + t.Random(0, 6));
            area.SetBottom(low + t.Random(0, 6));
        }
        vector[2] = vector[3] = (U32)areas[count];
        (side.mMap->*show)(*(std::vector<U2DRectangle<S32> > *)vector);
        U32 *edges = (U32 *)&side.mMap->mUnknown1816c0;
        t.Put(edges[2] - edges[1]);
        t.Put((void *)edges[1], edges[2] - edges[1]);
    }
}

typedef void (RTSMap::*ChangePart)(U32 left, U32 right, U32 bottom, U32 top);

static void ChangeParts(Test &t)
{
    ChangePart change;
    t.Function(change);
    MapSide side(t);
    while (t.Case(200)) {
        S32 left;
        S32 right;
        S32 bottom;
        S32 top;
        side.Make(t.OneIn(2));
        side.mMap->mDefaultTerrain = t.Random(0, 2);
        if (t.OneIn(3)) {
            left = bottom = 0;
            right = top = side.mMap->mSize;
        } else {
            RandomPart(t, side.mMap, left, right);
            RandomPart(t, side.mMap, bottom, top);
            left = left < 0 ? 0 : left;
            bottom = bottom < 0 ? 0 : bottom;
            right = right < 0 ? 0 : right;
            top = top < 0 ? 0 : top;
        }
        (side.mMap->*change)(left, right, bottom, top);
        side.Put();
    }
}

DIFFTEST(MapMakeCliffs, "EEMap::FUN_00512fb0") { ChangeParts(t); }
DIFFTEST(MapRemoveCliffs, "EEMap::FUN_0051357b") { ChangeParts(t); }

DIFFTEST(MapGround, "EEMap::FUN_0051183b")
{
    void (RTSMap::*change)(S32, S32);
    t.Function(change);
    MapSide side(t);
    while (t.Case(300)) {
        side.Make(t.OneIn(2));
        for (S32 i = 0; i < 10; i++) {
            S32 x = t.Random(0, side.mMap->mSize);
            S32 y = t.Random(0, side.mMap->mSize);
            if (side.mMap->mTerrainMesh.GetIsValidPoint(x, y))
                (side.mMap->*change)(x, y);
        }
        side.Put();
    }
}

// the constructor calls it, and only once: the sets are added to those there are
DIFFTEST(MapTextures, "EEMap::FUN_0051371f")
{
    void (RTSMap::*give)();
    t.Function(give);
    MapSide side(t);
    while (t.Case(5)) {
        side.mMap = NULL;
        side.Make(false);
        GETerrainMesh &mesh = side.mMap->mTerrainMesh;
        t.Put((U32)mesh.mTextureSets.size());
        t.Put((U32)mesh.mColorSets.size());
        for (U32 i = 0; i < mesh.mColorSets.size(); i++) {
            t.Put((U32)mesh.mColorSets[i].size());
            t.Put(&mesh.mColorSets[i][0], mesh.mColorSets[i].size() * 4);
        }
        t.Put(mesh.mColorTable, sizeof(mesh.mColorTable));
        t.Put(mesh.GetGlobalWaterSetID());
        t.Put(mesh.mInverseWaterDepth);
    }
}

DIFFTEST(MapPlayers, "EEMap::FUN_00511694")
{
    void (RTSMap::*set)(U32);
    t.Function(set);
    MapSide side(t);
    while (t.Case(40)) {
        S32 i;
        side.Make(false);
        U32 words = side.mMap->FUN_00513ae5() * ((side.mMap->mPlayerCount + 1) / 2);
        for (i = 0; i < (S32)words; i++)
            side.mMap->mSeenBy[i] = t.Random();
        (side.mMap->*set)(t.Random(1, 15));
        t.Put(side.mMap->mPlayerCount);
        for (i = 0; i < side.mMap->mSize * side.mMap->mSize; i++) {
            RTSTile *tile = side.mMap->mTiles[i];
            if (tile != NULL) {
                for (U32 player = 0; player < side.mMap->mPlayerCount; player++)
                    t.Put(tile->FUN_0040f478(player));
            }
        }
    }
}

static Test *sLoading;
static bool sIsReadable;

static S32 __fastcall LoadsBase(void *, int, U32 major, U32 minor, void *)
{
    sLoading->Put(major);
    sLoading->Put(minor);
    return sIsReadable ? 0 : 1;
}

// a terrain's or a cliff's number, one of none at times, or an error
static S32 __fastcall ReadsNumber(void *, int, U32 *number)
{
    if (sLoading->OneIn(8))
        return 2;
    *number = sLoading->OneIn(4) ? 200 : sLoading->Random(0, 2);
    return 0;
}

DIFFTEST(MapLoad, "?Load@EEMap@@UAEJKKPAVFSFile@@@Z")
{
    S32 (RTSMap::*load)(U32, U32, void *);
    static void *virtuals[64];
    static void **file = virtuals;
    S32 *first;
    t.Function(load);
    sLoading = &t;
    MapSide side(t);
    t.Find("EETerrainTable::DAT_008d1fd0", first);
    Replace(t, "RTSMap::Load", (void *)LoadsBase);
    virtuals[0x5c / 4] = (void *)ReadsNumber;
    while (t.Case(300)) {
        side.Make(t.OneIn(2));
        GETerrainMesh &mesh = side.mMap->mTerrainMesh;
        sIsReadable = !t.OneIn(4);
        *first = t.Random(0, 2);
        bool isWithoutFirst = !sIsReadable && t.OneIn(2);
        if (isWithoutFirst)
            *first = -1;                // and nothing that needs it
        for (S32 x = 0; x < side.mMap->mSize; x++) {
            for (S32 y = 0; y < side.mMap->mSize; y++) {
                if (mesh.GetIsValidTile(x, y)) {
                    if (isWithoutFirst)
                        mesh.SetTextureSet(x, y, t.Random(0, kFirstCliff - 1));
                    else if (t.OneIn(6))
                        mesh.SetTextureSet(x, y, kTerrains + 3);        // there's no such terrain
                }
            }
        }
        side.mMap->mDefaultTerrain = t.Random(0, 2);
        side.mMap->mCliffTerrain = t.Random(0, 1);
        t.Put((side.mMap->*load)(t.OneIn(3) ? 1 : 0, t.OneIn(4) ? 0xcb + t.Random(0, 1) : t.Random(0, 300), &file));
        t.Put(side.mMap->mDefaultTerrain);
        t.Put(side.mMap->mCliffTerrain);
        t.Put(side.mMap->mUnknown181730);
        t.Put(side.mMap->mUnitRegions != NULL);
        t.Put(side.mMap->mEffectRegions != NULL);
        side.Put();
    }
}
