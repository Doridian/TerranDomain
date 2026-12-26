// What a player remembers of units he sees no more, on a small map that is
// made up here (SmallWorld.h). Each side has a manager of its own with its pools.
#include "../difftest/Difftest.h"
#include "Replace.h"
#include "SmallWorld.h"

#include "../../src/ee/EEComplexDoppelganger.h"
#include "../../src/ee/EEDoppelganger.h"
#include "../../src/ee/EEDoppelgangerManager.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EEMiniMap.h"
#include "../../src/ee/EETechTree.h"

static Made<EEGraphicObject> sGraphic;
static Made<EETechTreeNode> sNode;
static Made<TechData_005bd8cf> sData;
static U32 sUnitVirtuals[0x40];
static U32 sClassVirtuals[0x80];
static S32 sLoads;
static bool sIsWall;                // what the units say for 005f3487
static bool sIsBuilding;            // what the classes say for their slot 0x54
static Test *sTest;

static EEGraphicObject *__fastcall GraphicOf(void *) { return sGraphic; }
static bool __fastcall IsWall(void *) { return sIsWall; }
// only a complex unit's: the functions don't ask
static bool __fastcall IsBuilding(void *unitClass)
{
    for (S32 i = 0; i < kThings; i++) {
        if (unitClass == (EEUnitClass *)sClasses[i])
            return sIsBuilding && sThings[i]->mComplexUnit != NULL;
    }
    return false;
}
static S32 __fastcall NoteLoad(void *) { sLoads++; return 0; }
static S32 __fastcall NoteUnload(void *) { sLoads--; return 0; }
static EETechTreeNode *__fastcall NodeOf(void *) { return sNode; }
static EEGraphicObject *WallGraphic(EEPlayer *, EEUnitClass *) { return sGraphic; }

static S32 IndexOf(EEUnit *unit)
{
    for (S32 i = 0; i < kThings; i++) {
        if (unit == (EEComplexUnit *)sThings[i])
            return i;
    }
    return -1;
}

static void __fastcall NoteMark(void *, int, EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport)
{
    sTest->Put(1);
    sTest->Put(IndexOf(doppelganger->mUnit));
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(isAirport);
}

static void __fastcall NoteUnmark(void *, int, EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport)
{
    sTest->Put(2);
    sTest->Put(IndexOf(doppelganger->mUnit));
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(isAirport);
}

static void PutTiles(Test &t)
{
    for (S32 i = 0; i < kSize * kSize; i++) {
        EETile *tile = sTiles[i];
        t.Put((U32)tile->mDoppelgangers.size());
        for (U32 j = 0; j < tile->mDoppelgangers.size(); j++) {
            EEDoppelganger *doppelganger = tile->mDoppelgangers[j];
            t.Put(IndexOf(doppelganger->mUnit));
            t.Put(doppelganger->mPlayer->mPlayerNumber);
            t.Put(doppelganger->mTile->mTerrainType);
            t.Put(doppelganger->Slot30());
            t.Put(doppelganger->FUN_00406aaf());
            t.Put(doppelganger->FUN_005a9c00());
            t.Put(doppelganger->FUN_00406ab8());
            t.Put(doppelganger->FUN_00406a7d());
        }
    }
    for (S32 k = 0; k < kThings; k++)
        t.Put(sThings[k]->mReferenceCount);
    t.Put(sLoads);
}

typedef void (EEDoppelgangerManager::*Remember)(RTSTile *tile, EEPlayer *player);
typedef void (EEDoppelgangerManager::*Forget)(RTSTile *tile, S32 x, S32 y, EEPlayer *player);

static void Run(Test &t, Remember remember, Forget forget)
{
    static Made<EEDoppelgangerManager> manager;
    void (EEDoppelgangerManager::*construct)();
    static U32 miniMap[4];

    sTest = &t;
    t.Find("EEDoppelgangerManager::EEDoppelgangerManager", construct);
    Replace(t, "EEGraphicObject::FUN_004d29bc", NoteLoad);
    Replace(t, "EEGraphicObject::FUN_004d343b", NoteUnload);
    Replace(t, "EEUnit::FUN_0040dce7", NodeOf);
    Replace(t, "FUN_0062c5c3", WallGraphic);
    Replace(t, "EEMiniMap::FUN_00513eea", NoteMark);
    Replace(t, "EEMiniMap::FUN_00514305", NoteUnmark);
    DAT_009428a8 = (EEMiniMap *)miniMap;
    sUnitVirtuals[0x54 / 4] = (U32)GraphicOf;
    sUnitVirtuals[0x58 / 4] = (U32)IsWall;
    sClassVirtuals[0x54 / 4] = (U32)IsBuilding;
    sNode->mData = sData;
    while (t.Case(4000)) {
        MakeWorld(t);
        manager.Clear();
        (manager->*construct)();
        sLoads = 0;
        sIsWall = t.OneIn(3);
        sIsBuilding = !t.OneIn(3);
        sData->mKind = t.OneIn(6) ? 4 : 3;
        S32 i;
        for (i = 0; i < kSize * kSize; i++)         // seen by up to two units of each player, but seldom
            sSeen[i][0] = t.OneIn(12) ? t.Random(0, 3) << 16 | t.Random(0, 3) : t.Random(0, 1) * 0x10001;
        for (i = 0; i < kThings; i++) {
            EEComplexUnit *thing = sThings[i];
            *(U32 **)thing = sUnitVirtuals;
            *(U32 **)(EEUnitClass *)sClasses[i] = sClassVirtuals;
            sClasses[i]->mIndex = thing->mComplexUnit != NULL && t.OneIn(4) ? 66 : t.OneIn(6) ? (t.OneIn(2) ? 223 : 260) : 7;
            sClasses[i]->mField_194 = t.Random(0, 2);
            sClasses[i]->mField_e8 = t.OneIn(8) ? 0.0f : 1.0f;
            sClasses[i]->mFamily = t.OneIn(4) ? 18 : 3;
            sClasses[i]->mIsInSet8a = t.OneIn(8);
            sUpgrades[i]->mGraphic = sGraphic;
            thing->mReferenceCount = 1000;
            thing->mTileX = t.Random(0, kSize - 1);
            thing->mTileY = t.Random(0, kSize - 1);
            thing->mTile = sTiles[thing->mTileY * kSize + thing->mTileX];
            thing->mUnknown26c = t.Random(0, 3);
            // a unit that isn't complex would need the mesh of the terrain
            if (thing->mComplexUnit == NULL)
                sClasses[i]->mField_194 = t.Random(0, 1);
            RTSTileUnit *node = &sNodes[i];
            node->mUnit = thing;
            node->mPrevious = NULL;
            node->mNext = thing->mTile->mFirstUnit;
            thing->mTile->mFirstUnit = node;
        }
        if (sThings[0]->mComplexUnit != NULL && sThings[1]->mComplexUnit != NULL && t.OneIn(2)) {
            sThings[0]->mUnknown1d0 = sThings[1];
            sThings[1]->mUnknown1cc = sThings[0];
        }
        for (i = t.Random(1, 12); i > 0; i--) {
            EEUnit *at = (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
            EEPlayer *player = sPlayers[t.Random(0, 2)];
            if (t.OneIn(3))
                (manager->*forget)(at->mTile, at->mTileX, at->mTileY, player);
            else
                (manager->*remember)(t.OneIn(20) ? NULL : at->mTile, player);
        }
        PutTiles(t);
        for (i = 0; i < kSize * kSize; i++)
            sTiles[i]->mDoppelgangers.~vector();
    }
}

DIFFTEST(Remember, "EEDoppelgangerManager::FUN_0040e41e")
{
    Remember remember;
    Forget forget;

    t.Function(remember);
    t.Find("EEDoppelgangerManager::FUN_0040e85e", forget);
    Run(t, remember, forget);
}

DIFFTEST(Forget, "EEDoppelgangerManager::FUN_0040e85e")
{
    Remember remember;
    Forget forget;

    t.Function(forget);
    t.Find("EEDoppelgangerManager::FUN_0040e41e", remember);
    Run(t, remember, forget);
}
