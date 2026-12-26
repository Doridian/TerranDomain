// A whole map, made by this side's constructor on tables of terrains that are made
// up here, with hills and seas. Terrains' textures aren't loaded.
#ifndef TESTS_EE_WHOLEMAP_H
#define TESTS_EE_WHOLEMAP_H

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
            terrain->mColor = GEColor((i % 5) / 4.0f, (i % 7) / 6.0f, (i % 3) / 2.0f);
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

#endif
