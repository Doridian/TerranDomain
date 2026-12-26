// The ground of the small map: its height at the corners of the tiles, and of each tile.
#ifndef TESTS_EE_GROUND_H
#define TESTS_EE_GROUND_H

#include "SmallWorld.h"

static GETerrainMesh::GETMPoint sPoints[kSize + 1][kSize + 1];
static Made<GETerrainMesh::GETMPointRow> sPointRows[kSize + 1];

static void MakeGround(Test &t)
{
    for (S32 y = 0; y <= kSize; y++) {
        sPointRows[y]->mPoints = sPoints[y];
        sPointRows[y]->mStart = 0;
        sPointRows[y]->mLength = kSize + 1;
        for (S32 x = 0; x <= kSize; x++)
            sPoints[y][x].mZ = t.OneIn(8) ? -1.0f : t.RandomFloat(0.0f, 2.0f);
    }
    sMap->mTerrainMesh.mPointRows = (GETerrainMesh::GETMPointRow *)(void *)sPointRows;
    sMap->mTerrainMesh.mPointRowCount = kSize + 1;
    sMap->mTerrainMesh.mMinimumZ = 0.5f;
    sMap->mTerrainMesh.mMaximumZ = 1.0f;
    for (S32 i = 0; i < kSize * kSize; i++)
        sTiles[i]->mHeight = t.OneIn(8) ? -1.0f : t.RandomFloat(0.0f, 2.0f);
}

static void PutGround(Test &t)
{
    t.Put(sPoints, sizeof(sPoints));
    t.Put(sMap->mTerrainMesh.mMinimumZ);
    t.Put(sMap->mTerrainMesh.mMaximumZ);
    for (S32 i = 0; i < kSize * kSize; i++)
        t.Put(sTiles[i]->mHeight);
}

#endif
