// The pictures of buildings that a player is placing, on a small map that is
// made up here (SmallWorld.h). Whether a tile is free, what's under the mouse and
// how the parts of a gate lie comes from the test.
#include "../difftest/Difftest.h"
#include "Replace.h"
#define private public
#include "../../src/lle/GEViewport.h"
#include "../../src/lle/TSLocks.h"
#include "SmallWorld.h"

#include "../../src/lle/GERectangle.h"
#include "../../src/ee/EEGhostUnit.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EETechTree.h"

static GETerrainMesh::GETMPoint sPoints[kSize + 2][kSize + 2];
static GETerrainMesh::GETMPointRow sRows[kSize + 2];
static Made<EEGraphicObject> sGraphic;
static Made<EETechTree> sTechTree;
static Made<TechData_005bd8cf> sTechnology;
static EEUnitClassUpgrade *sUpgradePointers[kUnitClassCount];
static U32 sClassVirtuals[2][0x101];
static U32 sFree;                   // the tiles where something can stand, by a hash
static bool sIsBuilding;
static bool sIsOnMap;
static S32 sDirection;
static S32 sMouseX;
static S32 sMouseY;
static EEUnit *sUnderMouse;
static EEUnitClass **sClassTable;
static Test *sTest;

static bool IsFree(EEPlayer *, U32 unitClass, const GE3DPoint &, S32 x, S32 y, S32, S32) { return (sFree >> ((unitClass + x * 5 + y * 3) & 31) & 1) != 0; }
static bool IsFreeForVolcano(EEPlayer *, U32, RTSTile *tile) { return (sFree >> (tile->mTerrainType & 31) & 1) != 0; }
static bool __fastcall HasCalamity(void *, int, S32, S32 x, S32 y, U32) { return (sFree >> ((x + y * 7) & 31) & 1) != 0; }
static bool __fastcall IsBuilding(void *) { return sIsBuilding; }
static void __fastcall TileOf(void *, int, GE3DPoint &point, U32 *x, U32 *y)
{
    sTest->Put(point.GetX());
    sTest->Put(point.GetY());
    sTest->Put(point.GetZ());
    if (sFree & 1)
        ++*x;
}
static S32 __fastcall DirectionOf(void *, int, S32 x, S32 y)
{
    sTest->Put(x);
    sTest->Put(y);
    return sDirection;
}
static S32 TurnPart(GETransformation &location, S32 direction, S32 part)
{
    location.SetOrientationYPR(direction * 0.5f, 0.0f, 0.0f);
    return (direction + part) % 14;
}
static void PartTiles(const U2DPoint<S32> &middle, S32 direction, std::vector<U2DPoint<S32> > &tiles)
{
    for (S32 i = 0; i < 5; i++) {
        U2DPoint<S32> tile;
        tile.SetXY(middle.GetX() + (i - 2) * (direction & 1), middle.GetY() + (i - 2) * (direction >> 1 & 1));
        tiles.push_back(tile);
    }
}
static void WallPiece(EEGhostUnit *ghost, S32 piece, S32 steepness)
{
    ghost->mAnimation = piece;
    ghost->mFrame = steepness;
}
static S32 __fastcall Steepness(void *, int, U32 x, U32 y) { return x * 3 + y; }
static void FarmPlace(const U2DPoint<S32> &granary, S32 index, U2DPoint<S32> &place)
{
    place.SetXY(granary.GetX() + index % 3 - 1, granary.GetY() + index / 3 - 1);
}
static bool MouseTile(const GE2DPoint &, RTSTile *&tile, S32 &x, S32 &y, bool)
{
    tile = NULL;
    x = sMouseX;
    y = sMouseY;
    return sIsOnMap;
}
static bool MousePlace(const GE2DPoint &, RTSTile *&tile, GE3DPoint &location, bool)
{
    tile = NULL;
    location.SetX(sMouseX + 0.25f);
    location.SetY(sMouseY + 0.75f);
    location.SetZ(1.5f);
    return sIsOnMap;
}
static EEUnit *__fastcall UnderMouse(void *, int, const GE2DPoint &, U32)
{
    if (sUnderMouse != NULL)
        sUnderMouse->mReferenceCount++;
    return sUnderMouse;
}
static void __fastcall NoteMedia(void *, int, U32 player, U32 unitClass)
{
    sTest->Put(player);
    sTest->Put(unitClass);
}

static void PutGhosts(Test &t)
{
    std::vector<EEGhostUnit *> &ghosts = EEWorld::DAT_00918300.mUnknown9c0;
    t.Put((U32)ghosts.size());
    t.Put(DAT_00941444);
    for (U32 i = 0; i < ghosts.size(); i++) {
        EEGhostUnit *ghost = ghosts[i];
        t.Put(&ghost->mLocation, sizeof(ghost->mLocation));
        t.Put(ghost->mHeights, sizeof(ghost->mHeights));
        t.Put(ghost->mTileX);
        t.Put(ghost->mTileY);
        t.Put(ghost->mFrame);
        t.Put(ghost->mAnimation);
        t.Put(ghost->mPlayer->mPlayerNumber);
        t.Put(ghost->mClass->mIndex);
        t.Put(ghost->mUnitSet);
        t.Put(ghost->mIsFree, sizeof(ghost->mIsFree));
        t.Put(ghost->mCanBeThere);
        t.Put(ghost->mIsLoaded);
    }
}

static const S32 sIndices[kThings] = { 66, 240, 42, 52, 7, 223 };

static void SetUpGhosts(Test &t)
{
    static Made<TSCriticalSection> lock;        // only the scheduler makes them
    const char *names[2] = { "EEUCBuilding::vftable", "EEUCGate::vftable" };

    sTest = &t;
    t.Find("EEUnitClass::DAT_009418a0", sClassTable);
    Replace(t, "FUN_00638d4f", IsFree);
    Replace(t, "FUN_0063932e", IsFreeForVolcano);
    Replace(t, "EEAEManager::FUN_00663cba", HasCalamity);
    Replace(t, "EEUCBuilding::FUN_00600e64", DirectionOf);
    Replace(t, "FUN_006029ef", TurnPart);
    Replace(t, "FUN_00602b38", PartTiles);
    Replace(t, "FUN_006383e9", WallPiece);
    Replace(t, "EEMap::FUN_00517c10", Steepness);
    Replace(t, "FUN_00636c0e", FarmPlace);
    Replace(t, "FUN_0066322b", MouseTile);
    Replace(t, "FUN_0066326e", MousePlace);
    Replace(t, "EEUnitPicker::FUN_0050ec37", UnderMouse);
    Replace(t, "EEDataPreLoading::FUN_004ceebe", NoteMedia);
    Replace(t, "EEDataPreLoading::FUN_004ceef4", NoteMedia);
    EEWorld::DAT_00918300.mUnknownb18 = lock;
    InitializeCriticalSection(&lock->mCriticalSection);
    for (S32 i = 0; i < 2; i++) {
        sClassVirtuals[i][0] = ((U32 *)Original(names[i]))[-1];         // what dynamic_cast needs
        sClassVirtuals[i][1 + 0x8 / 4] = (U32)TileOf;
        sClassVirtuals[i][1 + 0x54 / 4] = (U32)IsBuilding;
    }
}

static void MakeCase(Test &t)
{
    S32 i;
    S32 j;

    EEWorld::DAT_00918300.FUN_0052e1ad();
    MakeWorld(t);
    sFree = t.OneIn(3) ? 0xffffffff : t.Random() | t.Random();
    sIsBuilding = t.OneIn(2);
    sIsOnMap = !t.OneIn(4);
    sDirection = t.Random(0, 4);
    sMouseX = t.Random(-1, kSize);
    sMouseY = t.Random(-1, kSize);
    DAT_00919470.SetViewRectangle(GERectangle(GE2DPoint(0.0f, 0.0f), GE2DPoint(100.0f, 100.0f)));
    sMap->mTerrainMesh.mPointRows = sRows;
    for (i = 0; i < kSize + 2; i++) {
        sRows[i].mStart = 0;
        sRows[i].mLength = kSize + 2;
        sRows[i].mPoints = sPoints[i];
        for (j = 0; j < kSize + 2; j++)
            sPoints[i][j].mZ = t.RandomFloat(-1.0f, 4.0f);
    }
    for (i = 0; i < kSize * kSize; i++)
        sTiles[i]->mTerrainType = t.OneIn(5) ? (t.OneIn(2) ? 1 : 10) : t.Random(0, 12);
    for (i = 0; i < 14; i++)
        sGraphic->mFirstFrames[i] = i * 100 + 3;
    for (i = 0; i < 3; i++) {
        sPlayers[i]->mTechTree = sTechTree;
        // the vector's begin and ends: nobody else in the test needs its resize
        U32 *upgrades = (U32 *)&sPlayers[i]->mUpgrades;
        upgrades[1] = (U32)sUpgradePointers;
        upgrades[2] = upgrades[3] = (U32)(sUpgradePointers + kUnitClassCount);
    }
    for (i = 0; i < kThings; i++) {
        *(U32 **)(EEUnitClass *)sClasses[i] = &sClassVirtuals[0][1];
        sClasses[i]->mIndex = sIndices[i];
        sClasses[i]->mField_194 = t.Random(0, 4);
        sClasses[i]->mField_348 = t.Random(0, 9);
        sClasses[i]->mIsComplex = t.Random(0, 1);
        sClasses[i]->mMaxAngularVelocity = t.OneIn(3) ? 0.0f : 1.0f;
        sClasses[i]->mIsInSet9 = t.OneIn(2);
        sUpgrades[i]->mGraphic = sGraphic;
        sClassTable[sIndices[i]] = sClasses[i];
        for (j = 0; j < 3; j++)
            sPlayers[j]->mUpgrades[sIndices[i]] = sUpgrades[i];
        EEComplexUnit *thing = sThings[i];
        thing->mReferenceCount = 1000;
        thing->mTileX = t.Random(0, kSize - 1);
        thing->mTileY = t.Random(0, kSize - 1);
        thing->mUnknown33d = t.OneIn(2);
        thing->mUnknown270 = t.Random(1, 4);
        RTSTile *tile = sTiles[thing->mTileY * kSize + thing->mTileX];
        sNodes[i].mUnit = thing;
        sNodes[i].mPrevious = NULL;
        sNodes[i].mNext = tile->mFirstUnit;
        tile->mFirstUnit = &sNodes[i];
    }
}

DIFFTEST(Walls, "FUN_005f4a1c")
{
    void (*make)(std::vector<U2DPoint<S32> > &, std::vector<S32> &, S32, EEPlayer *, float);

    t.Function(make);
    SetUpGhosts(t);
    while (t.Case(1000)) {
        MakeCase(t);
        std::vector<U2DPoint<S32> > tiles;
        std::vector<S32> pieces;
        for (S32 i = t.Random(0, 6); i > 0; i--) {
            U2DPoint<S32> tile;
            tile.SetXY(t.Random(-1, kSize), t.Random(-1, kSize));
            tiles.push_back(tile);
            pieces.push_back(t.Random(0, 9));
        }
        sTechnology->mId = 1;
        sTechnology->mObject = sIndices[t.Random(0, kThings - 1)];
        for (S32 j = 0; j < kEpochCount; j++)
            sTechTree->mEpochs[j].mData = sTechnology;
        make(tiles, pieces, 1, sPlayers[t.Random(0, 2)], t.RandomFloat(-3.0f, 3.0f));
        PutGhosts(t);
    }
}

DIFFTEST(MoveBuilding, "FUN_005f4dda")
{
    void (*move)(const GE2DPoint &);
    void (*make)(U32, U32, EEPlayer *, float, bool);

    t.Function(move);
    t.Find("FUN_005f4608", make);
    SetUpGhosts(t);
    while (t.Case(1000)) {
        MakeCase(t);
        if (!t.OneIn(10))
            make(0, sIndices[t.Random(0, kThings - 1)], sPlayers[t.Random(0, 2)], t.RandomFloat(-3.0f, 3.0f), t.OneIn(3));
        for (S32 i = 0; i < 3; i++) {
            move(GE2DPoint(t.OneIn(8) ? -5.0f : 50.0f, 50.0f));
            sMouseX = t.Random(-1, kSize);
        }
        PutGhosts(t);
    }
}

DIFFTEST(MoveGate, "FUN_005f5224")
{
    void (*move)(const GE2DPoint &, S32 &);
    void (*make)(float, EEUnitClass *, EEPlayer *);

    t.Function(move);
    t.Find("FUN_005f47f4", make);
    SetUpGhosts(t);
    while (t.Case(1000)) {
        MakeCase(t);
        *(U32 **)(EEUnitClass *)sClasses[4] = &sClassVirtuals[1][1];
        make(t.RandomFloat(-3.0f, 3.0f), sClasses[4], sPlayers[t.Random(0, 2)]);
        S32 direction = t.Random(1, 4);
        for (S32 i = 0; i < 3; i++) {
            EEUnit *thing = (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
            sUnderMouse = t.OneIn(3) ? NULL : thing;
            if (t.OneIn(2)) {
                sMouseX = thing->mTileX;
                sMouseY = thing->mTileY;
            } else {
                sMouseX = t.Random(-1, kSize);
            }
            move(GE2DPoint(t.OneIn(8) ? -5.0f : 50.0f, 50.0f), direction);
            t.Put(direction);
        }
        for (S32 j = 0; j < kThings; j++)
            t.Put(sThings[j]->mReferenceCount);
        PutGhosts(t);
    }
}
