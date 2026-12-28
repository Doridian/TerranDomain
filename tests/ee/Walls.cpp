// Which parts of walls stand on tiles, and which of them get a post.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#include "../../src/ee/EEDoppelgangerManager.h"
#include "../../src/ee/EETechTree.h"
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
    Replace(t, "RTSMap::FUN_00517c10", (void *)HowSteep);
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

// ---- a wall from one point to another ----

static void __cdecl TilesOfLine(const GE2DPoint &from, const GE2DPoint &to, std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put(&from, 8);
    sTest->Put(&to, 8);
    tiles.push_back(U2DPoint<S32>(1, 2));
}

static S32 __cdecl WithOthers(std::vector<U2DPoint<S32> > &tiles, RTSPlayer *player, EEUnitClass *unitClass,
                              std::vector<U2DPoint<S32> > &walls)
{
    sTest->Put((U32)tiles.size());
    sTest->Put(player->mPlayerNumber);
    sTest->Put(unitClass->mIndex);
    for (S32 i = sTest->Random(0, 5); i > 0; i--)
        walls.push_back(U2DPoint<S32>(sTest->Random(0, 9), sTest->Random(0, 9)));
    return 0;
}

static void __cdecl SomePieces(std::vector<U2DPoint<S32> > &tiles, std::vector<S32> &pieces, EEMap *map)
{
    sTest->Put(map == (EEMap *)sMap);
    for (U32 i = 0; i < tiles.size(); i++)
        pieces.push_back(sTest->Random(0, 12));
}

static EEUnit *__fastcall MakePart(EEUnitClass *unitClass, int, S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    EEComplexUnit *part = sThings[sTest->Random(0, kThings - 1)];
    sTest->Put(unitClass->mIndex);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(player);
    sTest->Put(isPreloading);
    PutThing(*sTest, after);
    return part;
}

static EETechTreeNode *__fastcall TechnologyOf(EETechTree *, int, S32 id)
{
    sTest->Put(id);
    return NULL;
}

static void __cdecl PutPosts(std::vector<EEComplexUnit *> &walls, std::vector<U2DPoint<S32> > &tiles, EEPlayer *player, EEMap *map)
{
    U32 i;
    sTest->Put((U32)walls.size());
    for (i = 0; i < walls.size(); i++)
        PutThing(*sTest, walls[i]);
    for (i = 0; i < tiles.size(); i++)
        sTest->Put(&tiles[i], 8);
    sTest->Put(player->mPlayerNumber);
    sTest->Put(map == (EEMap *)sMap);
}

DIFFTEST(WallBuilt, "FUN_00629ddb")
{
    void (*build)(GE2DPoint, GE2DPoint, EEUnitClass *, EEPlayer *, bool, bool, std::vector<EEUnit *> &);
    static Virtuals sClassTable;
    static Virtuals sPlayerTable;
    t.Function(build);
    sTest = &t;
    sClassTable.Copy("EEUnitClass::vftable", 60);
    sClassTable.Set(12, (void *)MakePart);
    sPlayerTable.Copy("EEPlayer::vftable", 60);
    sPlayerTable.Set(21, Watch("can pay", "iiibip:b"));
    sPlayerTable.Set(45, Watch("pays", "pif:v"));
    Replace(t, "FUN_006357bf", (void *)TilesOfLine);
    Replace(t, "FUN_00631d51", (void *)WithOthers);
    Replace(t, "FUN_00636cdc", (void *)SomePieces);
    Replace(t, "RTSMap::FUN_00517c10", Watch("steep", "ii:r"));
    Watch(t, "FUN_00638d2a", "_piiibb:b");
    Watch(t, "FUN_00638628", "_uii:v");
    Watch(t, "FUN_006364f6", "_tpi:u");
    Replace(t, "EEUnit::FUN_00616f30", Watch("points", "@i:v"));
    Watch(t, "EEComplexUnit::FUN_005eff65", "@bbb:v");
    Watch(t, "EEDoppelgangerManager::FUN_0040e70f", "u:v");
    Watch(t, "EEPlayer::FUN_005553f2", "u:v");
    Replace(t, "EETechTree::FUN_004019a1", (void *)TechnologyOf);
    Replace(t, "FUN_0062e73b", (void *)PutPosts);
    while (t.Case(20000)) {
        std::vector<EEUnit *> parts;
        S32 player = t.Random(0, 2);
        S32 i;

        MakeWorld(t);
        sPlayerTable.Give((EEPlayer *)sPlayers[player]);
        for (i = 0; i < kThings; i++) {
            sClassTable.Give((EEUnitClass *)sClasses[i]);
            sClasses[i]->mIsInSet9 = !t.OneIn(4);
            sClasses[i]->mUnknown61e = t.OneIn(3);
            sClasses[i]->mClassType = t.OneIn(3) ? kClassGate : kClassBuilding;
            sClasses[i]->mTech = 50 + i;
            sThings[i]->mComplexUnit = sThings[i];
            sThings[i]->mUnknown338 = t.OneIn(2);
            sThings[i]->mAnimation = t.OneIn(3) ? 11 : 9;
            sThings[i]->mPlayer = sPlayers[t.OneIn(3) ? t.Random(0, 2) : player];
            sThings[i]->mTile = sTiles[i];
            sTiles[i]->mSeenBy[player / 2] = t.Random(0, 2) << player % 2 * 16;
        }
        build(GE2DPoint(t.RandomFloat(0.0f, 9.0f), 1.0f), GE2DPoint(2.0f, t.RandomFloat(0.0f, 9.0f)), sClasses[0],
              sPlayers[player], t.OneIn(2), t.OneIn(2), parts);
        for (U32 j = 0; j < parts.size(); j++)
            PutThing(t, parts[j]);
        for (i = 0; i < kThings; i++)
            t.Put(sThings[i]->mUnknown338);
    }
}
