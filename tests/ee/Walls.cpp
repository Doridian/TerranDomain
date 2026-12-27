// Which parts of walls stand on tiles, and which of them get a post.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#include "../../src/ee/UnitFunctions.h"
#include "../../src/lle/GETerrainMesh.h"

static void PlaceWalls(Test &t)
{
    MakeWorld(t);
    for (S32 i = 0; i < kThings; i++) {
        EEComplexUnit *thing = sThings[i];

        thing->mTileX = t.Random(3, 6);
        thing->mTileY = t.Random(3, 6);
        thing->mTile = sTiles[thing->mTileY * kSize + thing->mTileX];
        sNodes[i].mUnit = t.OneIn(10) ? NULL : thing;
        sNodes[i].mNext = thing->mTile->mFirstUnit;
        thing->mTile->mFirstUnit = &sNodes[i];
        sClasses[i]->mIsInSet9 = !t.OneIn(4);
        sClasses[i]->mIndex = t.OneIn(4) ? 7 : 8;
        thing->mPlayer = sPlayers[t.OneIn(4) ? 1 : 2];
        const_cast<GETransformation &>(thing->GetLocation()).MakeIdentity();
        const_cast<GETransformation &>(thing->GetLocation()).SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), 0.0f, 0.0f);
    }
}

DIFFTEST(WallParts, "FUN_00636582")
{
    S32 (*find)(std::vector<U2DPoint<S32> > &, RTSPlayer *, U32, std::vector<EEUnit *> &);
    t.Function(find);
    while (t.Case(5000)) {
        std::vector<U2DPoint<S32> > tiles;
        std::vector<EEUnit *> units;

        PlaceWalls(t);
        EEWorld::DAT_00918300.mMap = t.OneIn(10) ? NULL : (EEMap *)sMap;
        for (S32 i = t.Random(0, 9); i > 0; i--)
            tiles.push_back(U2DPoint<S32>(t.Random(-1, 9), t.Random(2, 7)));
        t.Put(find(tiles, sPlayers[2], 8, units));
        for (U32 j = 0; j < units.size(); j++)
            PutThing(t, units[j]);
    }
}

static void __fastcall Play(EEComplexUnit *unit, int, U32 animation, S32 time, bool flag)
{
    PutThing(*sTest, unit);
    sTest->Put(animation);
    sTest->Put(time);
    sTest->Put(flag);
}

static void __fastcall PutAt(EEComplexUnit *unit, int, const GETransformation &location, bool isInWorld)
{
    PutThing(*sTest, unit);
    sTest->Put(&location, sizeof(location));
    sTest->Put(isInWorld);
}

DIFFTEST(WallPosts, "FUN_0062e73b")
{
    void (*post)(std::vector<EEComplexUnit *> &, std::vector<U2DPoint<S32> > &, EEPlayer *, EEMap *);
    t.Function(post);
    sTest = &t;
    Replace(t, "EEComplexUnit::FUN_005efd6d", (void *)Play);
    Replace(t, "EEComplexUnit::FUN_005f043b", (void *)PutAt);
    while (t.Case(5000)) {
        std::vector<U2DPoint<S32> > tiles;
        std::vector<EEComplexUnit *> walls;
        S32 i;

        PlaceWalls(t);
        for (i = 0; i < kThings; i++)
            if (t.OneIn(2))
                walls.push_back(sThings[i]);
        for (i = t.Random(0, 6); i > 0; i--)
            tiles.push_back(U2DPoint<S32>(t.Random(2, 7), t.Random(2, 7)));
        post(walls, tiles, sPlayers[2], sMap);
    }
}

static U32 sSteepness[kSize * kSize];

static S32 __fastcall HowSteep(EEMap *, int, U32 x, U32 y)
{
    return sSteepness[y * kSize + x];
}

DIFFTEST(PiecesOfRow, "FUN_00636cdc")
{
    void (*choose)(std::vector<U2DPoint<S32> > &, std::vector<S32> &, EEMap *);
    t.Function(choose);
    MakeWorld(t);
    GETerrainMesh &mesh = *new (&sMap->GetTerrainMesh()) GETerrainMesh;
    mesh.CreateFlatMesh(6, 6);
    Replace(t, "EEMap::FUN_00517c10", (void *)HowSteep);
    while (t.Case(40000)) {
        std::vector<U2DPoint<S32> > tiles;
        std::vector<S32> pieces;
        float step = t.OneIn(2) ? 0.1f : 0.41f;
        S32 x, y, dx = 0, dy = 0;

        for (y = 0; y < 13; y++)
            for (x = 0; x < 13; x++)
                if (mesh.GetIsValidPoint(x, y))
                    mesh.SetZ(x, y, step * t.Random(0, 2));
        for (y = 0; y < kSize * kSize; y++) {
            sTiles[y]->mHeight = step * t.Random(0, 2);
            sSteepness[y] = t.OneIn(2) ? 2 : t.Random(0, 3);
        }
        do {
            x = t.Random(0, kSize - 1);
            y = t.Random(0, kSize - 1);
        } while (!mesh.GetIsValidTile(x, y));
        for (S32 i = t.Random(0, 9); i > 0; i--) {
            tiles.push_back(U2DPoint<S32>(x, y));
            if (t.OneIn(4) || i == 1 || dx == 0 && dy == 0) {
                dx = t.Random(-1, 1);
                dy = t.Random(-1, 1);
            }
            // the mesh has the shape of a rhombus
            if (x + dx < 0 || y + dy < 0 || x + dx >= kSize || y + dy >= kSize || !mesh.GetIsValidTile(x + dx, y + dy))
                dx = dy = 0;
            x += dx;
            y += dy;
        }
        pieces.resize(t.Random(0, 3), 7);
        choose(tiles, pieces, (EEMap *)sMap);
        t.Put((U32)pieces.size());
        for (U32 j = 0; j < pieces.size(); j++)
            t.Put(pieces[j]);
    }
}
