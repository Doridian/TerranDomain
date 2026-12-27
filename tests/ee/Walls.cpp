// Which parts of walls stand on tiles, and which of them get a post.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#include "../../src/ee/UnitFunctions.h"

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
