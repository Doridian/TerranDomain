// The map: a whole one, made by this side's constructor on tables of terrains that
// are made up here, with hills and seas. Terrains' textures aren't loaded.
#include "../difftest/Difftest.h"
#include "Replace.h"

#include <string.h>

#include "../../src/lle/U2DPoint.h"
#define private public
#include "../../src/ee/EECliffTerrainTable.h"
#include "../../src/ee/EEMap.h"
#include "../../src/ee/EETerrainColorTable.h"
#include "../../src/ee/EETerrainTable.h"
#include "../../src/ee/EETerrainTypeTable.h"
#include "../../src/ee/EETile.h"

enum { kTerrains = 12, kFirstCliff = 5, kLastCliff = 8, kWaterTerrain = 3, kTypes = 6, kColors = 40 };

static S32 sLoads;
static void __fastcall NoteLoad(void *, int, GETerrainMesh *) { sLoads++; }
static void __fastcall NoteUnload(void *, int, GETerrainMesh *) { sLoads--; }
static void __fastcall NoTextures(void *, int, GETextureSet *) {}

// a static vector of this side's, on an array of the test's
template <class T>
static void SetVector(Test &t, const char *name, T *items, U32 count)
{
    std::vector<T> *vector;
    t.Find(name, vector);
    U32 *words = (U32 *)vector;                 // behind the allocator
    words[1] = (U32)items;
    words[2] = words[3] = (U32)(items + count);
}

// EEMap has two bases, and so its pointers to members are longer: its functions are called as RTSMap's
class MapSide {
public:
    MapSide(Test &t) : mTest(t)
    {
        static U32 room[kTerrains + kTypes + kColors + 1][0x120 / 4];
        static EETerrainTable *terrains[kTerrains];
        static EETerrainTypeTable *types[kTypes];
        static EETerrainColorTable *colors[kColors];
        static EECliffTerrainTable *cliffs[1];
        S32 *first;
        S32 i;

        memset(room, 0, sizeof(room));
        for (i = 0; i < kTerrains; i++) {
            EETerrainTable *terrain = terrains[i] = (EETerrainTable *)room[i];
            terrain->mIndex = i;
            terrain->mTexturesWide = terrain->mTexturesHigh = 1;
            terrain->mField_74 = 1;
            terrain->mField_78 = i >= kFirstCliff && i <= kLastCliff ? kTerrainCliff : i == kWaterTerrain ? 1 : i % 3 + 2;
            terrain->mField_84 = i == kWaterTerrain;
            terrain->mField_88 = i % kTypes;
            terrain->mField_a8 = 100;
            terrain->mField_ac = 5;
        }
        for (i = 0; i < kTypes; i++) {
            EETerrainTypeTable *type = types[i] = (EETerrainTypeTable *)room[kTerrains + i];
            type->mIndex = i;
            type->mField_6c = i * 6;
            type->mField_70 = i * 6 + 5;
        }
        for (i = 0; i < kColors; i++) {
            EETerrainColorTable *color = colors[i] = (EETerrainColorTable *)room[kTerrains + kTypes + i];
            float *parts = (float *)&color->mColor;
            for (S32 part = 0; part < 4; part++)
                parts[part] = (i + part) / 64.0f;
        }
        cliffs[0] = (EECliffTerrainTable *)room[kTerrains + kTypes + kColors];
        cliffs[0]->mField_6c = kFirstCliff;
        cliffs[0]->mField_70 = kLastCliff;
        SetVector(t, "EETerrainTable::DAT_008d1fd8", terrains, kTerrains);
        SetVector(t, "EETerrainTypeTable::DAT_008d1ff8", types, kTypes);
        SetVector(t, "EETerrainColorTable::DAT_008d1fa8", colors, kColors);
        SetVector(t, "EECliffTerrainTable::DAT_008d1fc0", cliffs, 1);
        t.Find("EECliffTerrainTable::DAT_008d1fe8", first);
        *first = 0;
        Replace(t, "EETerrainTable::FUN_004d579a", NoteLoad);
        Replace(t, "EETerrainTable::FUN_004d5acb", NoteUnload);
        Replace(t, "EETerrainTable::FUN_004d5a54", NoTextures);
        t.Find("??0EEMap@@QAE@JJKJ@Z", mConstruct);
        mMap = NULL;
    }

    // another map from time to time, and other heights in each case
    void Make(bool hasSteps)
    {
        S32 x;
        S32 y;
        static U32 sRoom[(sizeof(EEMap) + 3) / 4];
        if (mMap == NULL) {
            mMap = (EEMap *)sRoom;
            (mMap->*mConstruct)(8, 10, 3, 0);  // it stays, and is changed on and on
        }
        S32 kind = mTest.Random(0, 3);
        float reach = mTest.RandomFloat(0.1f, 3.0f);
        GETerrainMesh &mesh = mMap->mTerrainMesh;
        for (x = 0; x <= mMap->mSize; x++) {
            for (y = 0; y <= mMap->mSize; y++) {
                if (mesh.GetIsValidPoint(x, y)) {
                    float z = kind == 0 ? mTest.RandomFloat(-reach, reach) : kind == 1 ? mTest.RandomFloat(-0.4f, 0.4f)
                              : mTest.OneIn(3) ? mTest.RandomFloat(-reach, reach) : 0.0f;
                    if (hasSteps && mTest.OneIn(2))
                        z = mTest.Random(-2, 4) * mMap->mMaximumSlope;
                    mesh.SetZ(x, y, z);
                }
            }
        }
        for (x = 0; x <= mMap->mSize; x++) {
            for (y = 0; y <= mMap->mSize; y++) {
                if (mesh.GetIsValidPoint(x, y))
                    mesh.ComputeVertexNormal(x, y);
                if (mesh.GetIsValidTile(x, y)) {
                    mesh.SetTextureSet(x, y, mTest.Random(0, kTerrains - 1));
                    mesh.SetIsWater(x, y, mTest.OneIn(3));
                    RTSTile *tile = mMap->GetTile(x, y);
                    if (tile != NULL) {
                        tile->mHeight = mesh.GetZ(x, y);
                        tile->mTerrainType = mTest.Random(0, 10);
                    }
                }
            }
        }
        sLoads = 0;
    }

    void Put()
    {
        GETerrainMesh &mesh = mMap->mTerrainMesh;
        for (S32 x = 0; x <= mMap->mSize; x++) {
            for (S32 y = 0; y <= mMap->mSize; y++) {
                if (mesh.GetIsValidPoint(x, y)) {
                    mTest.Put(mesh.GetZ(x, y));
                    mTest.Put((U32)mesh.GetColorTableIndex(x, y));
                    mTest.Put(mesh.GetVertexNormal(x, y), sizeof(GEVector));
                }
                if (mesh.GetIsValidTile(x, y)) {
                    mTest.Put(mesh.GetTextureSetID(x, y));
                    mTest.Put((U32)mesh.GetWaterInfo(x, y));
                    RTSTile *tile = mMap->GetTile(x, y);
                    mTest.Put(tile != NULL);
                    if (tile != NULL) {
                        mTest.Put(tile->mHeight);
                        mTest.Put(tile->mTerrainType);
                    }
                }
            }
        }
        mTest.Put(mMap->mUnknown1816e4);
        mTest.Put(mMap->mUnknown1816e8);
        mTest.Put(sLoads);
    }

    Test &mTest;
    EEMap *mMap;
    void (RTSMap::*mConstruct)(S32, S32, U32, S32);
};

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
