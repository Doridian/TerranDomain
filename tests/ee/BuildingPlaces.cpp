// Where a building can be, and what it's put into there: the map's regions and
// tiles are real, what else is asked is answered here.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#include "../../src/ee/EEDoppelgangerManager.h"
#include "../../src/ee/EmpireEarth.h"
#include "../../src/ee/EESEUnit.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEUIFScenarioEditor.h"
#include "../../src/ee/EEUIManager.h"
#include "../../src/ee/EEUnitSet.h"
#include "../../src/ee/RTSRegionTable.h"
#include "../../src/ee/UnitClassRows.h"
#include "../../src/ee/UnitFunctions.h"

static const S32 kRegions = 9;
static Made<RTSRegionTable<EEComplexUnit *> > sTable;
static Virtuals sUnitTable;
static Virtuals sClassTable;
static Virtuals sGroupTable;
static Virtuals sPlayerTable;
static Made<EESelectedGroup> sSelection;
static Made<EEUIManager> sManager;
static Made<EEUIFScenarioEditor> sEditor;
static Made<EESEUnit> sPage;
static Made<EEAIContinent> sLand;
static EEUnitClass **sClassesByIndex;

static void MakePlaces(Test &t)
{
    sTest = &t;
    t.Find("EEUnitClass::DAT_009418a0", sClassesByIndex);
    sUnitTable.Copy("EEComplexUnit::vftable", 60);
    sClassTable.Copy("EEUnitClass::vftable", 60);
    sClassTable.Set(21, Watch("passable", ":b"));
    sGroupTable.Copy("EESelectedGroup::vftable", 30);
    sGroupTable.Set(6, Watch("how many", ":r"));
    gUIManager = sManager;
    *(EEUIFScenarioEditor **)((char *)(EEUIManager *)sManager + 0x130) = sEditor;
}

static void PlaceUnits(Test &t, RTSRegion<EEComplexUnit *> *regions)
{
    static const float sSizes[] = { 0.3f, 1.0f, 3.0f };
    S32 i;

    MakeWorld(t);
    sTable->mRegions = regions;
    sTable->mTilesPerRegion = 3;
    sTable->mTilesInRegion = 9;
    sTable->mWidth = 3;
    sTable->mHeight = 3;
    sMap->mUnitRegions = sTable;
    sGroupTable.Give((EESelectedGroup *)sSelection);
    for (i = 0; i < 3; i++) {
        sPlayers[i]->mSelection = sSelection;
        sPlayers[i]->mUnknown466 = t.OneIn(2);
    }
    for (i = 0; i < kThings; i++) {
        EEComplexUnit *thing = sThings[i];

        sUnitTable.Give(thing);
        sClassTable.Give((EEUnitClass *)sClasses[i]);
        sClassesByIndex[i + 1] = sClasses[i];
        thing->mComplexUnit = thing;
        thing->mTileX = t.Random(0, 8);
        thing->mTileY = t.Random(0, 8);
        thing->mTile = sTiles[thing->mTileY * kSize + thing->mTileX];
        thing->mLink = t.OneIn(8) ? NULL : (RTSUnitLink *)&sNodes[i];
        thing->mUnknown2a4 = t.Random(0, 3);
        sClasses[i]->mField_194 = t.Random(1, 4);
        sClasses[i]->mField_1ac = t.Random(0, 3);
        sClasses[i]->mField_1b0 = t.Random(0, 3);
        sClasses[i]->mField_348 = i;
        sClasses[i]->mIndex = t.OneIn(3) ? kPathPoint : 7;
        sClasses[i]->mIsComplex = t.Random(0, 1);
        sClasses[i]->mBuildOnElevation = t.OneIn(2);
        sClasses[i]->mInnerCollisionSphere = sSizes[t.Random(0, 2)];
        for (S32 j = 0; j < 17; j++)
            sClasses[i]->mCanEnter[j] = !t.OneIn(4);
    }
}

static void PutRegions(Test &t, RTSRegion<EEComplexUnit *> *regions)
{
    for (S32 i = 0; i < kRegions; i++) {
        t.Put((U32)regions[i].mUnits.size());
        for (U32 j = 0; j < regions[i].mUnits.size(); j++)
            PutThing(t, regions[i].mUnits[j]);
    }
}

DIFFTEST(IntoRegions, "FUN_006368f4")
{
    void (*enter)(EEUnit *);
    t.Function(enter);
    MakePlaces(t);
    Watch(t, "FUN_0062f363", "_iii:b");
    while (t.Case(5000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        S32 count = t.Random(1, 3);

        PlaceUnits(t, regions);
        for (S32 i = 0; i < count; i++)
            sThings[i]->mUnknown1d0 = i == count - 1 ? NULL : (EEComplexUnit *)sThings[i + 1];
        sClasses[0]->mIndex = t.Random(125, 128);
        EEWorld::DAT_00918300.mUnknownb98 = t.OneIn(4);
        enter(sThings[0]);
        PutRegions(t, regions);
    }
}

DIFFTEST(OutOfRegions, "FUN_006377b0")
{
    void (*leave)(EEUnit *);
    t.Function(leave);
    MakePlaces(t);
    while (t.Case(5000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];

        PlaceUnits(t, regions);
        for (S32 i = 0; i < kRegions; i++)
            for (S32 j = t.Random(0, 4); j > 0; j--)
                regions[i].mUnits.push_back(sThings[t.Random(0, 2)]);
        leave(sThings[0]);
        PutRegions(t, regions);
    }
}

static U32 __cdecl InTheWay(EEPlayer *player, U32 unitClass, RTSTile *tile, bool isForGood, std::vector<EEUnit *> &units)
{
    sTest->Put("in the way");
    sTest->Put(player == NULL ? 99 : player->mPlayerNumber);
    sTest->Put(unitClass);
    sTest->Put(tile->mTerrainType);
    sTest->Put(isForGood);
    sTest->Put((U32)units.size());
    if (sTest->OneIn(4))
        units.push_back(NULL);
    return sTest->OneIn(3) ? 0xcdcdcd01 : 0xcdcdcd00;
}

static U32 __fastcall LandOf(EEAIContinentManager *, int, U32 x, U32 y)
{
    sTest->Put(x);
    sTest->Put(y);
    return sTest->Random(1, 2) | 0xcdcd0000;
}

static U32 __fastcall LandOfSelection(EESelectedGroup *) { return sTest->Random(1, 2) | 0xcdcd0000; }

static EEAIContinent *__fastcall LandByNumber(EEAIContinentManager *, int, U16 number)
{
    sTest->Put(number);
    sLand->mKind = sTest->Random(1, 2);
    return sTest->OneIn(4) ? NULL : (EEAIContinent *)sLand;
}

DIFFTEST(CanBeBuilt, "FUN_00638d96")
{
    bool (*can)(EEPlayer *, EEUnit *, U32, S32, S32, bool, bool, bool &);
    t.Function(can);
    MakePlaces(t);
    Replace(t, "FUN_00629759", (void *)InTheWay);
    Replace(t, "FUN_006297c1", (void *)InTheWay);
    Replace(t, "EEAIContinentManager::FUN_00412f4c", (void *)LandOf);
    Replace(t, "EEAIContinentManager::FUN_0042c48a", (void *)LandByNumber);
    Replace(t, "EESelectedGroup::FUN_005f93f3", (void *)LandOfSelection);
    Watch(t, "RTSMap::FUN_00518610", "ii:b");
    while (t.Case(20000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        bool isOccupied = false;

        PlaceUnits(t, regions);
        t.Put(can(t.OneIn(6) ? NULL : (EEPlayer *)sPlayers[t.Random(0, 2)], t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[0],
                  t.Random(1, kThings), t.OneIn(5) ? t.Random(-1, 9) : t.Random(1, 7), t.OneIn(5) ? t.Random(-1, 9) : t.Random(1, 7),
                  t.OneIn(3), t.OneIn(2), isOccupied));
        t.Put(isOccupied);
    }
}

static RTSUnit *__fastcall UnitByID(RTSWorld *, int, U32 id)
{
    sTest->Put(id);
    return id >= (U32)kThings ? NULL : (EEComplexUnit *)sThings[id];
}

DIFFTEST(CanBePlaced, "FUN_00638fb3")
{
    bool (*can)(EEPlayer *, U32, const GE3DPoint &, S32, S32);
    t.Function(can);
    MakePlaces(t);
    Replace(t, "FUN_00629759", (void *)InTheWay);
    Replace(t, "RTSWorld::FUN_0053b889", (void *)UnitByID);
    Watch(t, "RTSMap::FUN_00518610", "ii:b");
    Watch(t, "EEUnitClass::FUN_0061e3e7", "p:b");
    Watch(t, "FUN_006391b8", "_plii:b");
    static void *sPages[20];
    sPages[EEUIFScenarioEditor::kPageUnits] = (EESEUnit *)sPage;
    ((void ***)&sEditor->mGroups)[1] = sPages;
    while (t.Case(20000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        GE3DPoint location(1.0f, 2.0f, 3.0f);

        PlaceUnits(t, regions);
        sPage->mUnitUnderMouse = t.OneIn(3) ? -1 : t.Random(0, kThings);
        if (t.OneIn(5))
            sThings[1]->mComplexUnit = NULL;
        sClassesByIndex[359] = sClasses[0];
        t.Put(can(sPlayers[t.Random(0, 2)], t.OneIn(6) ? 359 : t.Random(1, kThings), location,
                  t.OneIn(5) ? t.Random(-1, 9) : t.Random(1, 7), t.OneIn(5) ? t.Random(-1, 9) : t.Random(1, 7)));
    }
}

DIFFTEST(IsFarFromUnits, "FUN_006391b8")
{
    bool (*isFar)(EEUnitClass *, const GE3DPoint &, S32, S32);
    t.Function(isFar);
    MakePlaces(t);
    Watch(t, "EEUnitSetManager::FUN_004a7618", "ii:b");
    while (t.Case(10000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        S32 x = t.Random(0, 8);
        S32 y = t.Random(0, 8);

        PlaceUnits(t, regions);
        for (S32 i = 0; i < kThings; i++)
            regions[sThings[i]->mTileX / 3 * 3 + sThings[i]->mTileY / 3].mUnits.push_back(t.OneIn(8) ? NULL : (EEComplexUnit *)sThings[i]);
        t.Put(isFar(sClasses[0], GE3DPoint(x + 0.5f, y + 0.5f, 0.0f), x, y));
    }
}

static EEUnit *__fastcall MakeUnit(EEUnitClass *unitClass, int, S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    sTest->Put(unitClass->mField_348);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(player);
    sTest->Put(isPreloading);
    PutThing(*sTest, after);
    return (EEComplexUnit *)sThings[0];
}

static EETechTreeNode *__fastcall Technology(EETechTree *, int, S32 id)
{
    sTest->Put(id);
    return NULL;
}

static U32 __fastcall Send(void *, int, U32 *message, U32 player)
{
    sTest->Put("send");
    sTest->Put(message[4]);
    sTest->Put(player);
    return 0;
}

DIFFTEST(BuildingStarted, "FUN_0062ef8a")
{
    EEUnit *(*start)(EEPlayer *, U32, S32, S32);
    static U32 sSender[40];
    static void *sConnection[1];
    void ***connection;
    t.Function(start);
    MakePlaces(t);
    sClassTable.Set(12, (void *)MakeUnit);
    sPlayerTable.Copy("EEPlayer::vftable", 60);
    sPlayerTable.Set(45, Watch("pay", "pif:v"));
    sPlayerTable.Set(1, Watch("add", "bb:v"));
    for (S32 i = 0; i < 40; i++)
        sSender[i] = (U32)Send;
    sConnection[0] = sSender;
    t.Find("DAT_0091984c", connection);
    *connection = sConnection;
    Replace(t, "EEUnit::FUN_00616f30", Watch("points", "@i:v"));
    Watch(t, "EEDoppelgangerManager::FUN_0040e70f", "u:v");
    Watch(t, "RTSWorld::FUN_0053b8ac", ":v");
    Replace(t, "EETechTree::FUN_004019a1", (void *)Technology);
    while (t.Case(5000)) {
        static const S32 sIndices[] = { kFarm, 0x2ba, kGranary, 7 };
        RTSRegion<EEComplexUnit *> regions[kRegions];
        S32 player = t.Random(0, 2);

        PlaceUnits(t, regions);
        sPlayerTable.Give((EEPlayer *)sPlayers[player]);
        sClassesByIndex[66] = sClasses[5];
        sClasses[0]->mIndex = sIndices[t.Random(0, 3)];
        sSeen[0][0] = t.Random(0, 2) | t.Random(0, 2) << 16;
        sThings[0]->mTile = sTiles[0];
        sThings[0]->mUnitID = t.Random(1, 1000);
        sTiles[0]->mSeenBy[player / 2] = t.Random(0, 2) << player % 2 * 16;
        sThings[0]->mUnknown1d0 = sThings[1];
        sThings[1]->mUnknown1d0 = sThings[2];
        sThings[0]->mUnknown338 = t.OneIn(2);
        PutThing(t, start(sPlayers[player], t.OneIn(3) ? 66 : t.Random(1, kThings), t.Random(0, 8), t.Random(0, 8)));
        t.Put(sThings[0]->mUnknown338);
    }
}
