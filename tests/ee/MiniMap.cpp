// The small map: its scale, a pixel of the ground, where the camera is, and
// units that move on it. The map is WholeMap.h's.
#include "../difftest/Difftest.h"

#include "WholeMap.h"

#define private public
#define protected public
#include "../../src/lle/GEViewport.h"
#include "../../src/lle/UList.h"
#include "../../src/ee/EEColorTable.h"
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEMiniMap.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EEUnit.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EmpireEarth.h"

static U16 sPixels[kMiniMapWorldSize * kMiniMapWorldSize];

static void __fastcall Nothing(void *) {}
static void *__fastcall GetPixels(void *) { return sPixels; }
static U32 __fastcall GetRow(void *) { return kMiniMapWorldSize * 2; }
static void Shown(EEMiniMap *) {}

// a small map without its textures: its surface only has pixels
class MiniMapSide {
public:
    MiniMapSide()
    {
        static U32 room[(sizeof(EEMiniMap) + 3) / 4];
        static void *functions[0x40];
        static void **surface = functions;
        memset(room, 0, sizeof(room));      // the other side's marks
        memset(sPixels, 0, sizeof(sPixels));
        for (S32 i = 0; i < 0x40; i++)
            functions[i] = Nothing;
        functions[0x40 / 4] = GetPixels;
        functions[0x2c / 4] = GetRow;
        mMiniMap = (EEMiniMap *)room;
        mMiniMap->mWorldSurface = (GESurface *)&surface;
        mMiniMap->mWorldPixels = sPixels;
        mMiniMap->mWorldPixelsPerRow = kMiniMapWorldSize;
        Replace(0x0065ec44, Shown);
    }

    void PutScale(Test &t)
    {
        t.Put(&mMiniMap->mTileToTerrain, sizeof(GETransformation) * 4);
        t.Put(mMiniMap->mPointsWide);
        t.Put(mMiniMap->mPointsHigh);
    }

    EEMiniMap *mMiniMap;
};

DIFFTEST(MiniMapScale, "EEMiniMap::FUN_00514536")
{
    void (EEMiniMap::*show)(EEMap *);
    t.Function(show);
    MiniMapSide side;
    static U32 room[(sizeof(EEMap) + 3) / 4];
    EEMap *map = (EEMap *)room;
    while (t.Case(20000)) {
        map->mPlayableWidth = t.Random(4, t.OneIn(3) ? 40 : 400);
        map->mPlayableHeight = t.OneIn(3) ? map->mPlayableWidth : t.Random(4, 400);
        map->mSize = map->mPlayableWidth + map->mPlayableHeight;
        (side.mMiniMap->*show)(map);
        t.Put(side.mMiniMap->mMap == map);
        side.PutScale(t);
    }
}

DIFFTEST(MiniMapGround, "EEMiniMap::FUN_00514c21")
{
    void (EEMiniMap::*color)(S32, S32, GEColor &);
    void (EEMiniMap::*show)(EEMap *);
    GEVector *light;
    t.Function(color);
    t.Find("EEMiniMap::FUN_00514536", show);
    t.Find("EEMiniMap::DAT_00913020", light);
    MapSide world(t);
    MiniMapSide side;
    while (t.Case(60)) {
        *light = GEVector(t.RandomFloat(-0.3f, 0.3f), t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.3f, 1.0f));    // the constructor's work
        world.Make(t.OneIn(2));
        GETerrainMesh &mesh = world.mMap->mTerrainMesh;
        for (S32 i = 0; i <= world.mMap->mSize; i++)
            for (S32 j = 0; j <= world.mMap->mSize; j++)
                if (mesh.GetIsValidPoint(i, j))
                    mesh.SetColorFromColorTableIndex(i, j, (unsigned char)t.Random(0, kColors - 1));
        EEWorld::DAT_00918300.mMap = world.mMap;
        (side.mMiniMap->*show)(world.mMap);
        // with more points to a pixel, as on a larger map
        if (t.OneIn(2)) {
            float scale = t.RandomFloat(0.02f, 0.5f);
            side.mMiniMap->mTileToTerrain.Scale(scale, scale, 1.0f);
            side.mMiniMap->mTileToTerrain.MakeInverse(side.mMiniMap->mTerrainToTile);
            side.mMiniMap->mPointsWide = t.Random(1, 12);
            side.mMiniMap->mPointsHigh = t.Random(1, 12);
        }
        for (S32 k = 0; k < 400; k++) {
            GEColor result(9.0f, 9.0f, 9.0f);
            (side.mMiniMap->*color)(t.Random(-2, 130), t.Random(-2, 130), result);
            t.Put(&result, sizeof(result));
        }
    }
}

DIFFTEST(MiniMapCamera, "EEMiniMap::FUN_00515611")
{
    void (EEMiniMap::*look)();
    t.Function(look);
    MiniMapSide side;
    DAT_00919470 = GEViewport(GERectangle(0.0f, 0.0f, 1024.0f, 768.0f), GERectangle(0.0f, 0.0f, 40.0f, 30.0f), GETransformation(),
                              1.0f, 60.0f, 0.9f);
    while (t.Case(5000)) {
        GETransformation camera;
        camera.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), t.RandomFloat(-1.5f, 0.3f), 0.0f);
        camera.SetPosition(t.RandomFloat(0.0f, 200.0f), t.RandomFloat(0.0f, 200.0f), t.RandomFloat(-1.0f, 40.0f));
        DAT_00919470.SetCamera(camera);
        side.mMiniMap->mTileToTerrain = GETransformation();
        side.mMiniMap->mTileToTerrain.Rotate(-0.78539819f, 0.0f, 0.0f);
        float scale = t.RandomFloat(0.1f, 6.0f);
        side.mMiniMap->mTileToTerrain.Scale(scale, -scale, 1.0f);
        (side.mMiniMap->*look)();
        t.Put(&side.mMiniMap->mBottomLeft, sizeof(GE2DPoint) * 4);
    }
}

DIFFTEST(MiniMapUnitMoves, "EEMiniMap::FUN_00515d68")
{
    enum { kUnits = 12, kPlayers = 4 };
    const S32 kNowhere = -10000;
    void (EEMiniMap::*move)(EEUnit *, S32, S32, S32, S32);
    void (EEMiniMap::*show)(EEMap *);
    t.Function(move);
    t.Find("EEMiniMap::FUN_00514536", show);
    MapSide world(t);
    MiniMapSide side;
    static U32 units[kUnits][(sizeof(EEComplexUnit) + 3) / 4];
    static U32 classes[kUnits][(sizeof(EEUnitClass) + 3) / 4];
    static U32 players[kPlayers][(sizeof(EEPlayer) + 3) / 4];
    static U32 colors[8][(sizeof(EEColorTable) + 3) / 4];
    static EEColorTable *rows[8];
    S32 at[kUnits][2];
    S32 i;
    world.Make(false);
    for (i = 0; i < 8; i++) {
        rows[i] = (EEColorTable *)colors[i];
        rows[i]->mColor10 = GEColor(i / 8.0f, 0.5f, 1.0f - i / 8.0f);
    }
    SetVector(t, "EEColorTable::DAT_008cfa70", rows, 8);
    for (i = 0; i < kPlayers; i++) {
        EEPlayer *player = (EEPlayer *)players[i];
        player->mPlayerNumber = i;
        player->mColor = GEColor(i / 4.0f, 1.0f - i / 4.0f, 0.25f);
        EEWorld::DAT_00918300.mPlayers[i] = player;
    }
    EEWorld::DAT_00918300.mMap = world.mMap;
    EEWorld::DAT_00918300.mPlayerCount = kPlayers;
    EEWorld::DAT_00918300.mOwnPlayer = 1;
    DAT_0091986c = true;
    UMemoryPool<UListNode<EEMiniMap::MMMapUnit> > *pool;
    t.Find("?sPool@?$UList@UMMMapUnit@EEMiniMap@@@@2V?$UMemoryPool@U?$UListNode@UMMMapUnit@EEMiniMap@@@@@@A", pool);
    new (pool) UMemoryPool<UListNode<EEMiniMap::MMMapUnit> >;
    pool->SetSize(500, 40, 1);
    (side.mMiniMap->*show)(world.mMap);
    for (i = 0; i < kUnits; i++) {
        static const S32 sKinds[] = { 1, 1, 4, 6 };
        EEComplexUnit *unit = (EEComplexUnit *)units[i];
        EEUnitClass *unitClass = (EEUnitClass *)classes[i];
        unit->mClass = unitClass;
        unit->mPlayer = (EEPlayer *)players[t.Random(0, kPlayers - 1)];
        unit->mResource = t.Random(0, 8);
        unitClass->mClassType = sKinds[t.Random(0, 3)];
        unitClass->mIndex = t.OneIn(3) ? 55 : 7;
        unitClass->mField_194 = t.Random(1, 4);
        unitClass->mField_334 = t.OneIn(8) ? 68 : t.Random(0, 9);
        at[i][0] = at[i][1] = kNowhere;
    }
    while (t.Case(20000)) {
        i = t.Random(0, kUnits - 1);
        S32 x = kNowhere;
        S32 y = kNowhere;
        if (!t.OneIn(5)) {
            // often onto a neighbour, so that several share a pixel
            x = t.Random(4, 8);
            y = t.Random(4, 8);
        }
        (side.mMiniMap->*move)((EEUnit *)units[i], at[i][0], at[i][1], x, y);
        at[i][0] = x;
        at[i][1] = y;
        for (S32 column = 0; column < kMiniMapWorldSize; column++) {
            for (S32 row = 0; row < kMiniMapWorldSize; row++) {
                UListNode<EEMiniMap::MMMapUnit> *node = side.mMiniMap->mUnits[column][row].GetFirst();
                for (; node != NULL; node = node->mNext) {
                    t.Put(column * kMiniMapWorldSize + row);
                    t.Put(&node->mData, sizeof(node->mData));
                }
            }
        }
        if (t.OneIn(20))
            t.Put(sPixels, sizeof(sPixels));
    }
}
