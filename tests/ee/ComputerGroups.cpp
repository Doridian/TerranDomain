// The groups that a computer player's soldiers are in: whom they attack, where
// they go next, who answers a flare. The rest of the game is replaced on both
// sides, and says what it was asked.
#include "SmallWorld.h"

#include "../../src/ee/EEAIChokePoint.h"
#include "../../src/ee/EEAIFOContinentScreen.h"
#include "../../src/ee/EEAIRectangleArea.h"
#include "../../src/ee/EECPAGTask.h"
#include "../../src/ee/EECPAttackCommander.h"
#include "../../src/ee/EECPAttackGroup.h"
#include "../../src/ee/EECPAttackSubGroup.h"
#include "../../src/ee/EECPAttackSubGroupUnit.h"
#include "../../src/ee/EECPBuildManager.h"
#include "../../src/ee/EECPCivilizationManager.h"
#include "../../src/ee/EECPCombatManager.h"
#include "../../src/ee/EECPCombatStrategy.h"
#include "../../src/ee/EECPIntelligence.h"
#include "../../src/ee/EECPPlayerInteractionManager.h"
#include "../../src/ee/EECPResourceManager.h"
#include "../../src/ee/EECPUnitManager.h"
#include "../../src/ee/EECPUnitRequirement.h"
#include "../../src/ee/EECPUnitSelectionGroup.h"
#include "../../src/ee/EEComputerPlayer.h"
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EETown.h"
#include "../../src/ee/RTSRegionTable.h"
#include "../../src/ee/UnitClassRows.h"
#include "../../src/ee/UnitsInArea.h"
#include "Replace.h"
#include "Watch.h"

const S32 kGroups = 6;
const S32 kContinents = 5;
const S32 kSides = 5;               // players, 0 is nobody's and 1 the computer's

static Made<EEComputerPlayer> sComputer;
static Made<EEPlayer> sSides[kSides];
static Made<EECPIntelligencePlayerFile> sFiles[kSides];
static Made<EECPIntelligence> sIntelligence;
static Made<EECPAttackCommander> sCommander;
static Made<EECPDefenseCommander> sDefense;
static Made<EECPCombatManager> sCombat;
static Made<EECPCivilizationManager> sCivilization;
static Made<EECPAttackSubGroup> sParts[kGroups];
static Made<EEAIContinent> sContinents[kContinents];
static Virtuals sPartFunctions;
static Virtuals sPlayerFunctions;
static Virtuals sContinentFunctions;
static Virtuals sClassFunctions;
static U16 sContinentOf[kSize * kSize];
static U32 sState;                  // what the replaced functions answer by

static U32 Next(U32 count)
{
    sState = sState * 1103515245 + 12345;
    return (sState >> 16) % count;
}
static void Tell(S32 what, S32 first, S32 second)
{
    sTest->Put(what);
    sTest->Put(first);
    sTest->Put(second);
}
static S32 Number(EEUnit *unit) { return unit == NULL ? -1 : (S32)((Made<EEComplexUnit> *)unit - sThings); }
// -1 for one that was made in between
static S32 PartNumber(EECPAttackSubGroup *part)
{
    for (S32 i = 0; i < kGroups; i++)
        if (part == sParts[i])
            return i;
    return -1;
}
static S32 FileNumber(EECPIntelligencePlayerFile *file)
{
    return (S32)((Made<EECPIntelligencePlayerFile> *)file - sFiles);
}
static void PutTask(const EECPAGTask &task)
{
    Tell(Number(task.mTarget), task.mPlayer == NULL ? -1 : (S32)task.mPlayer->mPlayerNumber, task.mUnknown28);
    Tell(task.mUnknown2c, task.mUnknown30, task.mLocation.mKind);
    Tell(task.mLocation.mTile.GetX(), task.mLocation.mTile.GetY(), task.mLocation.mArea);
}
static void ReplaceBoth(Test &t, U32 address, const char *name, void *by)
{
    Replace(address, by);
    Replace(t, name, by);
}

static void No() {}
static bool __fastcall IsHelicopter(EEUnitClass *unitClass) { return unitClass->mIsInSet9; }

static U2DRectangle<S32> Rectangle(S32 left, S32 top, S32 right, S32 bottom)
{
    U2DRectangle<S32> made;

    made.SetLeft(left);
    made.SetTop(top);
    made.SetRight(right);
    made.SetBottom(bottom);
    return made;
}

// the parts of a group
static void __fastcall PartGetsUnit(EECPAttackSubGroup *part, void *, EEComplexUnit *unit)
{
    Tell(1, PartNumber(part), Number(unit));
}
static void __fastcall PartGetsTask(EECPAttackSubGroup *part, void *, const EECPAGTask &task)
{
    Tell(2, PartNumber(part), 0);
    PutTask(task);
}
static bool __fastcall PartIsAt(EECPAttackSubGroup *part, void *, U2DPoint<S32> &tile, bool a, bool b)
{
    Tell(3, PartNumber(part), a * 2 + b);
    tile = part->mUnknown178;
    return true;
}
static void __fastcall PartStartsFrom(EECPAttackSubGroup *part, void *, EECPILocation &place)
{
    place.mTile = part->mUnknown178;
}
static U16 __fastcall PartContinent(EECPAttackSubGroup *part) { return (U16)part->mUnknown194; }
static bool __fastcall PartCanGo(EECPAttackSubGroup *part, void *, const EECPILocation &place)
{
    Tell(4, PartNumber(part), place.mArea);
    return Next(3) == 0;
}
static U2DPoint<S32> *__fastcall PartIsNow(EECPAttackSubGroup *part, void *, U2DPoint<S32> *tile)
{
    *tile = part->mUnknown178;
    return tile;
}
static bool __fastcall PartCanDoTask(EECPAttackSubGroup *part, void *, U32 time)
{
    Tell(5, PartNumber(part), time);
    part->mTask.mUnknown30 = Next(3) != 0;
    return true;
}

static EECPIntelligencePlayerFile *__fastcall FileOf(EECPIntelligence *intelligence, void *, EEPlayer *player)
{
    Tell(22, intelligence == sIntelligence, player == NULL ? -1 : (S32)player->mPlayerNumber);
    return player == NULL ? NULL : (EECPIntelligencePlayerFile *)sFiles[player->mPlayerNumber];
}
static EECPIntelligencePlayerFile *__fastcall CountedFileOf(EECPIntelligence *, void *, EEComputerPlayer *,
                                                            EEPlayer *player)
{
    Tell(6, player->mPlayerNumber, 0);
    return sFiles[player->mPlayerNumber];
}
static void __fastcall Count(EECPIntelligencePlayerFile *file, void *, EEComputerPlayer *, bool isNow, bool withArmies)
{
    Tell(7, FileNumber(file), isNow * 2 + withArmies);
}
static void __fastcall TownBuildings(EECPIntelligencePlayerFile *, void *, std::vector<EEComplexUnit *> &units,
                                     U16 continent)
{
    Tell(8, continent, 0);
    units.clear();
    for (S32 i = Next(2) == 0 ? 0 : Next(kThings + 1); i > 0; i--)
        units.push_back(sThings[i - 1]);
}
static void __fastcall Places(EECPIntelligencePlayerFile *, void *, std::vector<EECPILocation> &places, S32 limit)
{
    Tell(9, limit, 0);
    for (S32 i = Next(3); i > 0; i--)
        places.push_back(EECPILocation());
}
static void FillPlaces(std::vector<EECPILocation> &places)
{
    for (S32 i = Next(5); i > 0; i--) {
        EECPILocation place;

        place.mArea = 40 + i;
        place.mTile.SetXY(i, 2 * i);
        places.push_back(place);
    }
}
static void __fastcall EnemyPlaces(EECPAttackGroup *, void *, std::vector<EECPILocation> &places) { FillPlaces(places); }
static bool __fastcall IsPlaceOnMap(EECPILocation *place)
{
    Tell(10, place->mTile.GetX(), place->mTile.GetY());
    return Next(4) != 0;
}
static bool __fastcall ScenarioTask(EECPCombatManager *, void *, EECPAGTask &task, bool isOnLand, bool isOnWater,
                                    U16 continent)
{
    Tell(11, isOnLand * 2 + isOnWater, continent);
    task.mUnknown28 = 3;
    return Next(2) != 0;
}
static bool __fastcall SeaTarget(EECPAttackGroup *, void *, EECPAttackSubGroup *, const EECPILocation &,
                                 EECPILocation &place)
{
    place.mArea = 77;
    return Next(5) == 0;
}
static U2DPoint<S32> *__fastcall AnyTile(EEAIArea *area, void *, U2DPoint<S32> *tile)
{
    tile->SetXY(area->mID, Next(9));
    return tile;
}
static void __fastcall Neighbours(EEAIContinentManager *, void *, std::vector<U16> &continents, U16 continent)
{
    Tell(21, continent, 0);
    for (S32 i = Next(4); i > 0; i--)
        continents.push_back((U16)(Next(kContinents - 1) + 1));
}
static void __fastcall MakeParts(EECPAttackGroup *, void *, const EECPUnitSelectionGroup &,
                                 std::vector<EECPAttackSubGroup *> &parts)
{
    Tell(12, 0, 0);
    for (S32 i = Next(kGroups); i > 0; i--)
        parts.push_back(sParts[i]);
}
static bool __fastcall Guards(EECPAttackGroup *group, void *, EEComplexUnit *unit)
{
    Tell(13, group->mContinent, Number(unit));
    sTest->Put((U32)group->mSubGroups.size());
    return Next(3) == 0;
}
static bool __fastcall Changes(EECPAttackGroup *group, void *, EEComplexUnit *old, EEComplexUnit *unit)
{
    Tell(14, group->mContinent, Number(old));
    sTest->Put(Number(unit));
    return false;
}
static EECPAttackGroup *__fastcall NewGroup(EECPAttackCommander *, void *, const EECPAGTask &task, S32 kind)
{
    Tell(15, kind, 0);
    PutTask(task);
    return NULL;
}
static void __fastcall Say(EECPPlayerInteractionManager *, void *, S32 message, U32 pause) { Tell(16, message, pause); }
static bool sNoEnemy;
static EEPlayer *__fastcall AnyEnemy(EECPIntelligence *, void *, EEPlayer *)
{
    return sNoEnemy ? NULL : (EEPlayer *)sSides[2];
}
static S32 __fastcall MostSoldiers(EECPCombatManager *) { return sState % 23; }

// only the number of a part's units matters here, and nobody makes any yet
static std::vector<S32> &Units(S32 part) { return (std::vector<S32> &)sParts[part]->mUnits; }

// the players, three continents and one without anything, and what the computer has
static void MakeSides(Test &t)
{
    S32 i;
    S32 j;

    MakeWorld(t);
    sState = t.Random();
    sPhysics->mRandom = URandom(t.Random(1, 1000000));
    for (i = 0; i < kThings; i++) {
        ((U32 *)(EEComplexUnit *)sThings[i])[1] = 1000;         // references
        sThings[i]->mUnitID = 5000 + i;
        sThings[i]->mTileX = t.Random(0, kSize - 1);
        sThings[i]->mTileY = t.Random(0, kSize - 1);
        sClassFunctions.Give((EEUnitClass *)sClasses[i]);
        sClasses[i]->mTerrain = 1 << t.Random(0, 2);
        sThings[i]->mComplexUnit = sThings[i];
    }
    sComputer.Clear();
    sPlayerFunctions.Give((EEComputerPlayer *)sComputer);
    sComputer->mPlayerNumber = 1;
    sComputer->mCombatManager = sCombat;
    sComputer->mCivilization = sCivilization;
    sCombat->mPlayer = sComputer;
    sCombat->mIntelligence = sIntelligence;
    sCombat->mAttackCommander = sCommander;
    sCombat->mDefenseCommander = sDefense;
    sCommander->mPlayer = sComputer;
    sCommander->mIntelligence = sIntelligence;
    EEWorld::DAT_00918300.mPlayerCount = kSides;
    for (i = 0; i < kSides; i++) {
        sSides[i].Clear();
        sPlayerFunctions.Give((EEPlayer *)sSides[i]);
        sSides[i]->mPlayerNumber = i;
        sFiles[i].Clear();
        sFiles[i]->mPlayer = i == 1 ? (EEPlayer *)sComputer : (EEPlayer *)sSides[i];
        EEWorld::DAT_00918300.mPlayers[i] = sFiles[i]->mPlayer;
    }
    DAT_00917bc8.mContinents.clear();
    for (i = 0; i < kContinents; i++) {
        sContinents[i].Clear();
        sContinentFunctions.Give((EEAIContinent *)sContinents[i]);
        sContinents[i]->mID = 100 + i;
        sContinents[i]->mNumber = (U16)i;
        sContinents[i]->mKind = (unsigned char)t.Random(1, 4);
        DAT_00917bc8.mContinents.push_back(i == 0 || t.OneIn(6) ? NULL : (EEAIContinent *)sContinents[i]);
    }
    for (i = 0; i < kSize * kSize; i++)
        sContinentOf[i] = (U16)t.Random(0, kContinents - 1);
    DAT_00917bc8.mTileContinents = sContinentOf;
    DAT_00917bc8.mWidth = kSize;
    DAT_00917bc8.mHeight = kSize;
    for (i = 0; i < kGroups; i++) {
        sParts[i].Clear();
        sPartFunctions.Give((EECPAttackSubGroup *)sParts[i]);
        sParts[i]->mKind = t.Random(0, 8);
        sParts[i]->mUnknown178.SetXY(t.Random(0, 30), t.Random(0, 30));
        sParts[i]->mUnknown194 = t.Random(1, kContinents - 1);
        sParts[i]->mUnknowne4.mArea = 60 + i;
        for (j = t.Random(0, 4); j > 0; j--)
            Units(i).push_back(0);
    }
}
static void ForgetSides()
{
    for (S32 i = 0; i < kGroups; i++)
        Units(i).clear();
    DAT_00917bc8.mContinents.clear();
}

static void ReplaceGame(Test &t)
{
    S32 i;

    sTest = &t;
    for (i = 0; i < kGroups; i++)
        sParts[i].Clear();
    sComputer.Clear();
    sIntelligence.Clear();
    sCommander.Clear();
    sDefense.Clear();
    sCombat.Clear();
    sCivilization.Clear();
    DAT_00917bc8.mContinents.clear();
    sPlayerFunctions.Fill((void *)No);
    sClassFunctions.Fill((void *)IsHelicopter);
    sContinentFunctions.Fill((void *)No);
    sPartFunctions.Fill((void *)No);
    sPartFunctions.Set(0x04 / 4, (void *)PartGetsUnit);
    sPartFunctions.Set(0x14 / 4, (void *)PartGetsTask);
    sPartFunctions.Set(0x40 / 4, (void *)PartIsAt);
    sPartFunctions.Set(0x48 / 4, (void *)PartStartsFrom);
    sPartFunctions.Set(0xb8 / 4, (void *)PartContinent);
    sPartFunctions.Set(0xc8 / 4, (void *)PartCanGo);
    sPartFunctions.Set(0xd4 / 4, (void *)PartIsNow);
    sPartFunctions.Set(0x134 / 4, (void *)PartCanDoTask);
    Replace(0x44471f, (void *)FileOf);
    Replace(0x47d90b, (void *)CountedFileOf);
    Replace(0x47cbcc, (void *)Count);
    Replace(0x47d11c, (void *)TownBuildings);
    Replace(0x47d258, (void *)Places);
    Replace(0x484eb3, (void *)Say);
    Replace(0x47d99a, (void *)AnyEnemy);
}

// a group with some of the parts
static EECPAttackGroup *MakeGroup(Test &t, Made<EECPAttackGroup> &made)
{
    EECPAttackGroup *group = made;

    group->mSubGroups.clear();
    for (S32 i = 0; i < kGroups; i++)
        if (!t.OneIn(4))
            group->mSubGroups.push_back(sParts[i]);
    group->mCommander = sCommander;
    group->mTask.mPlayer = sSides[2];
    group->mTask.mUnknown28 = t.Random(0, 13);
    group->mTask.mLocation.mTile.SetXY(t.Random(-3, kSize + 2), t.Random(-3, kSize + 2));
    group->mTask.mLocation.mArea = 9;
    group->mContinent = t.OneIn(2) ? 0 : (U16)t.Random(1, kContinents - 1);
    return group;
}

DIFFTEST(ComputerNearGroup, "EECPAttackGroup::FUN_00453cf1")
{
    bool (EECPAttackGroup::*take)(EECPPersonnelRequest *, EEComplexUnit *);
    static Made<EECPAttackGroup> sGroup;

    t.Function(take);
    ReplaceGame(t);
    sGroup.Clear();
    while (t.Case(20000)) {
        MakeSides(t);
        EECPAttackGroup *group = MakeGroup(t, sGroup);

        for (S32 i = 0; i < kGroups; i++) {
            sParts[i]->mKind = t.Random(0, 2);
            sParts[i]->mUnknown178.SetXY(t.Random(0, 3) * 9, t.Random(0, 3) * 6);
        }
        t.Put((group->*take)(NULL, sThings[0]));
        ForgetSides();
    }
    ((EECPAttackGroup *)sGroup)->mSubGroups.clear();
}

DIFFTEST(ComputerShipsTask, "EECPAttackGroup::FUN_0045462a")
{
    void (EECPAttackGroup::*choose)(EECPAttackSubGroup *);
    static Made<EECPAttackGroup> sGroup;

    t.Function(choose);
    ReplaceGame(t);
    ReplaceBoth(t, 0x470160, "EECPCombatManager::FUN_00470160", (void *)ScenarioTask);
    ReplaceBoth(t, 0x456069, "EECPAttackGroup::FUN_00456069", (void *)SeaTarget);
    ReplaceBoth(t, 0x4115b4, "EEAIArea::FUN_004115b4", (void *)AnyTile);
    ReplaceBoth(t, 0x425541, "EEAIContinentManager::FUN_00425541", (void *)Neighbours);
    sGroup.Clear();
    while (t.Case(40000)) {
        MakeSides(t);
        EECPAttackGroup *group = MakeGroup(t, sGroup);

        sCombat->mDefenseTasks.resize(t.OneIn(2) ? 0 : t.Random(1, 12));
        (group->*choose)(sParts[t.Random(0, kGroups - 1)]);
        t.Put(sPhysics->mRandom.GetSeed());
        ForgetSides();
    }
    sCombat->mDefenseTasks.clear();
    ((EECPAttackGroup *)sGroup)->mSubGroups.clear();
}

DIFFTEST(ComputerGroupParts, "EECPAttackGroup::FUN_00455251")
{
    void (EECPAttackGroup::*make)(const EECPUnitSelectionGroup &);
    static Made<EECPAttackGroup> sGroup;
    static Made<EECPUnitSelectionGroup> sUnits;

    t.Function(make);
    ReplaceGame(t);
    ReplaceBoth(t, 0x454c70, "EECPAttackGroup::FUN_00454c70", (void *)MakeParts);
    sGroup.Clear();
    while (t.Case(20000)) {
        MakeSides(t);
        EECPAttackGroup *group = MakeGroup(t, sGroup);

        (group->*make)(*(EECPUnitSelectionGroup *)sUnits);
        PutTask(group->mTask);
        t.Put((U32)group->mSubGroups.size());
        for (U32 i = 0; i < group->mSubGroups.size(); i++)
            t.Put(PartNumber(group->mSubGroups[i]));
        ForgetSides();
    }
    ((EECPAttackGroup *)sGroup)->mSubGroups.clear();
}

DIFFTEST(ComputerNextPlace, "EECPAttackGroup::FUN_00455ecf")
{
    bool (EECPAttackGroup::*choose)(EECPAttackSubGroup *, const EECPILocation &, EECPILocation &);
    static Made<EECPAttackGroup> sGroup;

    t.Function(choose);
    ReplaceGame(t);
    ReplaceBoth(t, 0x45590b, "EECPAttackGroup::FUN_0045590b", (void *)EnemyPlaces);
    ReplaceBoth(t, 0x47c537, "EECPILocation::FUN_0047c537", (void *)IsPlaceOnMap);
    sGroup.Clear();
    while (t.Case(20000)) {
        MakeSides(t);
        EECPAttackGroup *group = MakeGroup(t, sGroup);
        EECPILocation from;
        EECPILocation place;

        from.mTile.SetXY(t.Random(0, 9), t.Random(0, 9));
        place.mArea = 5;
        place.mKind = 3;
        t.Put((group->*choose)(t.OneIn(4) ? NULL : (EECPAttackSubGroup *)sParts[0], from, place));
        Tell(place.mArea, place.mKind, place.mTile.GetX());
        t.Put(place.mTile.GetY());
        ForgetSides();
    }
    ((EECPAttackGroup *)sGroup)->mSubGroups.clear();
}

// a part that's made in place of the constructors of all five kinds, which only the last lines tell apart
static EECPAttackSubGroup *MadePart(EECPAttackSubGroup *part, S32 which, EECPAttackGroup *group, S32 kind)
{
    Tell(23, which, kind);
    memset((void *)part, 0, sizeof(EECPAttackSubGroup));
    sPartFunctions.Give(part);
    part->mGroup = group;
    part->mKind = kind;
    return part;
}
#define MADE_PART(name, which)                                                                                        \
    static EECPAttackSubGroup *__fastcall name(EECPAttackSubGroup *part, void *, EECPAttackGroup *group, S32 kind)    \
    {                                                                                                                 \
        return MadePart(part, which, group, kind);                                                                    \
    }
MADE_PART(MadeLand, 0)
MADE_PART(MadeSea, 1)
MADE_PART(MadeAir, 2)
MADE_PART(MadeHelicopter, 3)
MADE_PART(MadeSubmarine, 4)

static Made<EETown> sTowns[5];
static Made<EEAIChokePoint> sChokePoints[7];
static Virtuals sAreaFunctions;
static U2DPoint<S32> *__fastcall NearestTile(EEAIArea *area, void *, U2DPoint<S32> *tile, const U2DPoint<S32> &from)
{
    Tell(25, from.GetX(), from.GetY());
    tile->SetXY((S32)area->mType, 0);
    return tile;
}
static void __fastcall ChokePoints(EEAIContinentManager *, void *, std::vector<EEAIChokePoint *> &chokePoints,
                                   U16 continent, bool isCleared)
{
    Tell(24, continent, isCleared);
    for (S32 i = Next(3) == 0 ? 0 : Next(8); i > 0; i--)
        chokePoints.push_back(sChokePoints[i - 1]);
}

DIFFTEST(ComputerNewGuard, "EECPAttackGroup::FUN_00453e10")
{
    bool (EECPAttackGroup::*take)(EEComplexUnit *);
    static Made<EECPAttackGroup> sGroup;
    static const S32 sTypes[] = { kClassLandTransport, kClassSubmergedNaval, 0 };
    static const S32 sIndices[] = { kHurricane, kAntiMatterStorm, 1 };
    S32 i;

    t.Function(take);
    ReplaceGame(t);
    ReplaceBoth(t, 0x425834, "EEAIContinentManager::FUN_00425834", (void *)ChokePoints);
    ReplaceBoth(t, 0x4115b4, "EEAIArea::FUN_004115b4", (void *)AnyTile);
    Replace(0x446ad5, (void *)MadeLand);
    Replace(0x44e774, (void *)MadeSea);
    Replace(0x4422a5, (void *)MadeAir);
    Replace(0x446535, (void *)MadeHelicopter);
    Replace(0x4506e8, (void *)MadeSubmarine);
    sContinentFunctions.Set(0x20 / 4, (void *)AnyTile);
    sAreaFunctions.Fill((void *)No);
    sAreaFunctions.Set(0x14 / 4, (void *)NearestTile);
    sAreaFunctions.Set(0x20 / 4, (void *)AnyTile);
    for (i = 0; i < 5; i++) {
        sTowns[i].Clear();
        sAreaFunctions.Give((EETown *)sTowns[i]);
        sTowns[i]->mID = 200 + i;
    }
    for (i = 0; i < 7; i++) {
        sChokePoints[i].Clear();
        sAreaFunctions.Give((EEAIChokePoint *)sChokePoints[i]);
        sChokePoints[i]->mID = 300 + i;
    }
    sGroup.Clear();
    while (t.Case(30000)) {
        MakeSides(t);
        EECPAttackGroup *group = MakeGroup(t, sGroup);
        EEComplexUnit *unit = sThings[0];
        U32 had;

        for (i = 0; i < kThings; i++) {
            sThings[i]->mPlayer = sSides[3];
            sThings[i]->mUnknown1d8 = NULL;
        }
        if (t.OneIn(3))
            unit->mUnknown1d8 = sThings[1];
        sClasses[0]->mClassType = sTypes[t.OneIn(2) ? 2 : t.Random(0, 2)];
        sClasses[0]->mIndex = sIndices[t.OneIn(2) ? 2 : t.Random(0, 2)];
        sClasses[0]->mIsInSet9 = t.OneIn(2);
        sNoEnemy = t.OneIn(4);
        for (i = 0; i < kGroups; i++) {
            sParts[i]->mKind = t.OneIn(3) ? t.Random(0, 8) : 20;
            for (S32 j = t.OneIn(2) ? t.Random(6, 11) : 0; j > 0; j--)
                Units(i).push_back(0);
        }
        // no two are worth the same on a continent, or as far away, as it's not said which one is first
        for (i = 0; i < 5; i++) {
            sTowns[i]->mArea = (U16)t.Random(0, kContinents - 1);
            sTowns[i]->mUnknown78 = t.Random(0, 9) * 10 + i;
        }
        for (i = 0; i < 7; i++)
            sChokePoints[i]->mType = t.Random(0, 9) * 10 + i;
        sComputer->mTowns.clear();
        for (i = t.OneIn(4) ? 0 : t.Random(1, 5); i > 0; i--)
            sComputer->mTowns.push_back(sTowns[i - 1]);
        had = group->mSubGroups.size();
        t.Put((group->*take)(unit));
        PutTask(group->mTask);
        t.Put((U32)group->mSubGroups.size());
        t.Put(sPhysics->mRandom.GetSeed());
        for (U32 k = had; k < group->mSubGroups.size(); k++) {
            t.Put(group->mSubGroups[k]->mKind);
            t.Put(group->mSubGroups[k]->mGroup == group);
        }
        group->mSubGroups.clear();
        sComputer->mTowns.clear();
        ForgetSides();
    }
    sNoEnemy = false;
}

// virtual functions of the original's class for the test's: dynamic_cast needs what is in front of them
static U32 *TakeVirtuals(U32 (&table)[0x101], U32 original)
{
    table[0] = ((U32 *)original)[-1];
    for (S32 i = 1; i < 0x101; i++)
        table[i] = (U32)No;
    return table + 1;
}
static U32 sLandTable[0x101];
static U32 sSeaTable[0x101];
static U32 sFlyingTable[0x101];
static U32 sFloatingTable[0x101];
static U32 sCarrierTable[0x101];
static Made<EECPASGLand> sLandPart;
static std::deque<EEComplexUnit *> sAirports;

static void PutNumbers(const std::vector<U32> &numbers)
{
    sTest->Put((U32)numbers.size());
    for (U32 i = 0; i < numbers.size(); i++)
        sTest->Put(numbers[i]);
}
static void __fastcall Room(EECPASGLand *, void *, S32 &air, S32 &sea, S32 &onlyAir)
{
    air = Next(9);
    sea = Next(3) == 0 ? 0 : Next(12);
    onlyAir = Next(3) == 0 ? 0 : Next(12);
}
static void __fastcall AsksForUnits(EECPAttackSubGroup *part, void *, const std::vector<U32> &classes,
                                    const std::vector<U32> &units, U16 area, S32 kind)
{
    Tell(26, part->mKind, area * 10 + kind);
    PutNumbers(classes);
    PutNumbers(units);
}
static void __fastcall Takes(void *, void *, EECPASGLand *group) { Tell(27, group == sLandPart, 0); }
static EECPAttackSubGroup *MadeTransport(EECPAttackSubGroup *part, S32 which, EECPAttackGroup *group, S32 kind,
                                         U32 *table)
{
    Tell(28, which, kind);
    memset((void *)part, 0, sizeof(EECPASGAirTransport));
    *(U32 **)part = table;
    ((U32 *)part)[1] = 1;               // references
    *(U32 **)((char *)part + sizeof(EECPAttackSubGroup)) = sCarrierTable + 1;
    part->mGroup = group;
    part->mKind = kind;
    return part;
}
static EECPAttackSubGroup *__fastcall MadeFlying(EECPAttackSubGroup *part, void *, EECPAttackGroup *group, S32 kind)
{
    return MadeTransport(part, 0, group, kind, sFlyingTable + 1);
}
static EECPAttackSubGroup *__fastcall MadeFloating(EECPAttackSubGroup *part, void *, EECPAttackGroup *group, S32 kind)
{
    return MadeTransport(part, 1, group, kind, sFloatingTable + 1);
}
static std::deque<EEComplexUnit *> *__fastcall Airports(EECPUnitManager *, void *, U32 unitClass)
{
    Tell(29, unitClass, 0);
    sAirports.clear();
    if (Next(2) != 0)
        sAirports.push_back(sThings[0]);
    return Next(3) == 0 ? NULL : &sAirports;
}
static S32 __fastcall TransportNow(EECPCivilizationManager *) { return Next(6); }
static S32 __fastcall TransportFor(EECPCivilizationManager *, void *, bool isBySea, bool isByAir)
{
    Tell(30, isBySea, isByAir);
    return Next(6);
}
static void __fastcall ChooseUnits(EECPUnitSelector *, void *, EECPUnitSelectionGroup *units)
{
    EECPCombatStrategy *strategy = units->mStrategy;
    S32 i;

    Tell(31, units->mPlayer == sComputer, units->mEnemy == NULL ? -1 : (S32)units->mEnemy->mPlayerNumber);
    Tell(strategy->mSize, strategy->mLeft, strategy->mUsesFavorites * 10 + strategy->mKind);
    sTest->Put((U32)strategy->mRequirements.size());
    for (i = 0; i < (S32)strategy->mRequirements.size(); i++)
        Tell(strategy->mRequirements[i].mClassType, strategy->mRequirements[i].mKind,
             strategy->mRequirements[i].mUnitClass);
    // what it was given last time is still there, as in the game
    for (i = Next(3); i > 0; i--)
        units->mClasses.push_back(1 + Next(4));
    for (i = Next(4); i > 0; i--)
        units->mUnits.push_back(Next(kThings + 1));
}
static EEUnit *__fastcall UnitByNumber(void *, void *, U32 id)
{
    return id < (U32)kThings ? (EEUnit *)(EEComplexUnit *)sThings[id] : NULL;
}
static void __fastcall WatersBetween(EEAIContinentManager *, void *, U16 first, U16 second,
                                     std::vector<U16> &continents, EEAIFOContinentScreenContinentsShareAdjacentID &screen)
{
    Tell(32, first, second);
    Tell(screen.mFirst, screen.mSecond, screen.mUnknown8);
    continents.clear();
    for (S32 i = Next(3); i > 0; i--)
        continents.push_back((U16)Next(5));
}

DIFFTEST(ComputerAsksForTransports, "EECPAttackGroup::FUN_0045656e")
{
    EECPASGTransport *(EECPAttackGroup::*ask)(EECPAttackSubGroup *);
    static Made<EECPAttackGroup> sGroup;
    static Made<EECPUnitManager> sUnits;
    static Made<EETechTree> sTree;
    EEUnitClass **classes;
    S32 i;

    t.Function(ask);
    ReplaceGame(t);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    ReplaceBoth(t, 0x48f8af, "EECPUnitManager::FUN_0048f8af", (void *)Airports);
    ReplaceBoth(t, 0x46d0ef, "EECPCivilizationManager::FUN_0046d0ef", (void *)TransportNow);
    ReplaceBoth(t, 0x46d327, "EECPCivilizationManager::FUN_0046d327", (void *)TransportFor);
    ReplaceBoth(t, 0x494f0d, "EECPUnitSelector::FUN_00494f0d", (void *)ChooseUnits);
    ReplaceBoth(t, 0x53b889, "RTSWorld::FUN_0053b889", (void *)UnitByNumber);
    ReplaceBoth(t, 0x425a1c, "EEAIContinentManager::FUN_00425a1c", (void *)WatersBetween);
    Replace(0x444d19, (void *)MadeFlying);
    Replace(0x44f741, (void *)MadeFloating);
    TakeVirtuals(sLandTable, 0x826ca8)[0x1f4 / 4] = (U32)Room;
    TakeVirtuals(sSeaTable, 0x826f10);
    TakeVirtuals(sFlyingTable, 0x826818)[8 / 4] = (U32)AsksForUnits;
    TakeVirtuals(sFloatingTable, 0x8270f8)[8 / 4] = (U32)AsksForUnits;
    TakeVirtuals(sCarrierTable, 0x826a18)[0x20 / 4] = (U32)Takes;
    sGroup.Clear();
    sUnits.Clear();
    sTree.Clear();
    while (t.Case(30000)) {
        EECPAttackGroup *group;
        EECPASGTransport *transport;

        MakeSides(t);
        group = MakeGroup(t, sGroup);
        sCivilization->mUnits = sUnits;
        sComputer->mTechTree = sTree;
        sTree->mCurrentEpoch = t.Random(10, 13);
        DAT_00917bc8.mWaterTileCount = t.Random(0, 3);
        for (i = 1; i <= 4; i++) {
            classes[i] = t.OneIn(8) ? NULL : (EEUnitClass *)sClasses[i];
            sClasses[i]->mField_1b0 = t.Random(0, 5);
        }
        for (i = 0; i < kThings; i++)
            sThings[i]->mUnitID = 5000 + i;
        sLandPart.Clear();
        *(U32 **)(EECPASGLand *)sLandPart = t.OneIn(9) ? sSeaTable + 1 : sLandTable + 1;
        sLandPart->mUnknown1f8.SetXY(t.Random(0, kSize - 1), t.Random(0, kSize - 1));
        sLandPart->mEmbark.SetXY(t.Random(0, 1) * t.Random(0, kSize - 1), t.Random(0, 1) * t.Random(0, kSize - 1));
        sLandPart->mLand.SetXY(t.Random(0, 1) * t.Random(0, kSize - 1), t.Random(0, 1) * t.Random(0, kSize - 1));
        transport = (group->*ask)((EECPASGLand *)sLandPart);
        t.Put(transport != NULL);
        t.Put(sLandPart->mUnknown248);
        t.Put((U32)group->mSubGroups.size());
        if (transport != NULL) {
            EECPAttackSubGroup *last = group->mSubGroups[group->mSubGroups.size() - 1];

            t.Put(last->mKind);
            t.Put((S32)((char *)transport - (char *)last));
            t.Put(last->GetReferenceCount());
        }
        for (i = 1; i <= 4; i++)
            classes[i] = NULL;
        group->mSubGroups.clear();
        ForgetSides();
    }
}

DIFFTEST(ContinentsShareWater, "EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID::FUN_00459075")
{
    typedef EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID Screen;
    bool (Screen::*is)(U16);
    static Made<Screen> sScreen;
    static bool sConnected[kContinents * kContinents];

    t.Function(is);
    ReplaceGame(t);
    while (t.Case(20000)) {
        MakeSides(t);
        sScreen.Clear();
        sScreen->mFirst = (U16)t.Random(0, kContinents - 1);
        sScreen->mSecond = (U16)t.Random(0, kContinents - 1);
        for (S32 i = 0; i < kContinents * kContinents; i++)
            sConnected[i] = t.OneIn(2);
        DAT_00917bc8.mUnknownfc = sConnected;
        DAT_00917bc8.mContinentCount = kContinents;
        t.Put((sScreen->*is)((U16)t.Random(0, kContinents - 1)));
        DAT_00917bc8.mUnknownfc = NULL;
        ForgetSides();
    }
}

// one of the constructors of what a group knows of a unit, by its address, with a unit or without
template <S32 kAddress>
struct MadeUnit {
    static void *__fastcall With(void *made, void *, EEComplexUnit *unit, EECPAttackSubGroup *group)
    {
        Tell(33, kAddress, Number(unit));
        sTest->Put(PartNumber(group));
        return made;
    }
    static void *__fastcall Without(void *made, void *, EECPAttackSubGroup *group)
    {
        Tell(34, kAddress, PartNumber(group));
        return made;
    }
};
#define MADE_UNIT(with, without) \
    Replace(with, (void *)MadeUnit<with>::With); \
    Replace(without, (void *)MadeUnit<without>::Without)

DIFFTEST(ComputerUnitOfGroup, "FUN_00455442")
{
    EECPAttackSubGroupUnit *(*make)(EEComplexUnit *, EECPAttackSubGroup *, S32);

    t.Function(make);
    ReplaceGame(t);
    MADE_UNIT(0x461551, 0x461673);
    MADE_UNIT(0x406abc, 0x406afb);
    MADE_UNIT(0x406da8, 0x406de7);
    MADE_UNIT(0x406e11, 0x406e50);
    MADE_UNIT(0x40de61, 0x40dea0);
    MADE_UNIT(0x40ddec, 0x40de2b);
    MADE_UNIT(0x409a41, 0x409a80);
    MADE_UNIT(0x4071b1, 0x4071f0);
    MADE_UNIT(0x40bb62, 0x40bbb5);
    MADE_UNIT(0x406ffb, 0x40703a);
    MADE_UNIT(0x408a8c, 0x408acb);
    MADE_UNIT(0x406f92, 0x406fd1);
    while (t.Case(500)) {
        MakeSides(t);
        void *made = make(t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[1], sParts[2], t.Random(-1, 13));

        t.Put(made != NULL);
        operator delete(made);
        ForgetSides();
    }
}

DIFFTEST(ComputerGuardsContinent, "EECPAttackCommander::FUN_00450e07")
{
    bool (EECPAttackCommander::*guard)(EEComplexUnit *);
    static Made<EECPAttackGroup> sGroups[4];
    S32 i;

    t.Function(guard);
    ReplaceGame(t);
    ReplaceBoth(t, 0x453e10, "EECPAttackGroup::FUN_00453e10", (void *)Guards);
    for (i = 0; i < 4; i++)
        sGroups[i].Clear();
    while (t.Case(20000)) {
        EECPAttackCommander *commander = sCommander;

        MakeSides(t);
        sComputer->mUnknown467 = t.OneIn(9);
        sCombat->mNextGroup = t.Random(1, 50);
        commander->mGroups.clear();
        for (i = t.Random(0, 4); i > 0; i--) {
            EECPAttackGroup *group = MakeGroup(t, sGroups[i - 1]);

            if (t.OneIn(3))
                group->mSubGroups.clear();
            commander->mGroups.push_back(group);
        }
        if (t.OneIn(3))
            sThings[0]->mUnknown1d8 = sThings[1];
        t.Put((commander->*guard)(sThings[0]));
        t.Put((U32)commander->mGroups.size());
        for (i = 0; i < (S32)commander->mGroups.size(); i++)
            t.Put(commander->mGroups[i]->mContinent);
        t.Put(sCombat->mNextGroup);
        // the new one is the last
        if (commander->mGroups.size() > 0) {
            EECPAttackGroup *last = commander->mGroups[commander->mGroups.size() - 1];

            for (i = 0; i < 4 && last != (EECPAttackGroup *)sGroups[i]; i++)
                ;
            if (i == 4) {
                t.Put(last->mNumber);
                delete last;
            }
        }
        ForgetSides();
    }
    sCommander->mGroups.clear();
    for (i = 0; i < 4; i++)
        ((EECPAttackGroup *)sGroups[i])->mSubGroups.clear();
}

DIFFTEST(ComputerReplacedUnits, "EECPAttackCommander::FUN_004514de")
{
    void (EECPAttackCommander::*change)(std::vector<EEReplacedUnit> &);
    static Made<EECPAttackGroup> sGroups[4];
    S32 i;

    t.Function(change);
    ReplaceGame(t);
    ReplaceBoth(t, 0x4570a3, "EECPAttackGroup::FUN_004570a3", (void *)Changes);
    for (i = 0; i < 4; i++) {
        sGroups[i].Clear();
        ((EECPAttackGroup *)sGroups[i])->mContinent = (U16)i;
    }
    while (t.Case(5000)) {
        std::vector<EEReplacedUnit> units;
        EECPAttackCommander *commander = sCommander;

        MakeSides(t);
        commander->mGroups.clear();
        for (i = t.Random(0, 4); i > 0; i--)
            commander->mGroups.push_back(sGroups[i - 1]);
        for (i = t.Random(0, 4); i > 0; i--) {
            EEReplacedUnit unit;

            unit.mFrom = sThings[t.Random(0, kThings - 1)];
            unit.mTo = sThings[t.Random(0, kThings - 1)];
            units.push_back(unit);
        }
        (commander->*change)(units);
        ForgetSides();
    }
    sCommander->mGroups.clear();
}

DIFFTEST(ComputerScenarioTask, "EECPCombatManager::FUN_00470160")
{
    bool (EECPCombatManager::*choose)(EECPAGTask &, bool, bool, U16);
    EEAIRectangleArea areas[3];
    EEAIArea other;
    S32 i;

    t.Function(choose);
    ReplaceGame(t);
    ReplaceBoth(t, 0x47c537, "EECPILocation::FUN_0047c537", (void *)IsPlaceOnMap);
    ReplaceBoth(t, 0x4717f0, "EECPCombatManager::FUN_004717f0", (void *)No);
    for (i = 0; i < 3; i++)
        DAT_00917bc8.mAreasByID[100 + i] = &areas[i];
    DAT_00917bc8.mAreasByID[103] = &other;
    while (t.Case(20000)) {
        EECPAGTask task;

        MakeSides(t);
        for (i = 0; i < 3; i++) {
            S32 x = t.Random(-1, kSize);
            S32 y = t.Random(-1, kSize);

            areas[i].mRectangle = Rectangle(x, y, x + t.Random(0, 3), y + t.Random(0, 3));
            areas[i].mLandCount = t.Random(0, 2);
            areas[i].mWaterCount = t.Random(0, 2);
            areas[i].mContinent = (U16)t.Random(0, kContinents - 1);
        }
        sCombat->mDefenseTasks.clear();
        for (i = t.Random(0, 4); i > 0; i--) {
            EECPAGTask one;

            one.mUnknown28 = 200 + i;
            one.mLocation.mArea = t.OneIn(4) ? 0 : t.Random(100, 104);
            one.mLocation.mTile.SetXY(t.Random(-1, kSize), t.Random(-1, kSize));
            if (t.OneIn(3))
                one.FUN_00442246(sThings[t.Random(0, kThings - 1)]);
            sCombat->mDefenseTasks.push_back(one);
        }
        bool isOnLand = t.OneIn(2);
        bool isOnWater = t.OneIn(2);

        t.Put((sCombat->*choose)(task, isOnLand, isOnWater, (U16)t.Random(0, kContinents - 1)));
        PutTask(task);
        t.Put(sPhysics->mRandom.GetSeed());
        sCombat->mDefenseTasks.clear();
        ForgetSides();
    }
    for (i = 0; i < 4; i++)
        DAT_00917bc8.mAreasByID.erase(DAT_00917bc8.mAreasByID.find(100 + i));
}

// the parts of its groups that fit: who is on the way to a flare, and who can go to one
static void __fastcall OnTheirWay(EECPAttackCommander *, void *, std::vector<EECPAttackSubGroup *> &parts,
                                  EECPCountScreen &)
{
    Tell(17, 0, 0);
    for (S32 i = Next(4); i > 0; i--)
        parts.push_back(sParts[Next(kGroups)]);
}
static void __fastcall WhoCanGo(EECPAttackCommander *, void *, std::vector<EECPAttackSubGroup *> &parts,
                                EECPGroupScreen &screen)
{
    Tell(18, screen.mIsNearWater * 2 + screen.mWithLand, screen.mWithSea * 2 + screen.mWithAir);
    for (S32 i = Next(2) == 0 ? 0 : Next(kGroups + 1); i > 0; i--)
        parts.push_back(sParts[i - 1]);
}

DIFFTEST(ComputerAnswersFlare, "EECPCombatManager::FUN_0047111d")
{
    void (EECPCombatManager::*answer)(EEPlayer *, const U2DPoint<S32> &, bool, bool, bool, bool, bool);
    static const S32 sStates[] = { 3000, 3004, 3001, 1000 };
    S32 i;
    S32 j;

    t.Function(answer);
    ReplaceGame(t);
    ReplaceBoth(t, 0x47051f, "EECPCombatManager::FUN_0047051f", (void *)MostSoldiers);
    ReplaceBoth(t, 0x4737e7, "EECPAttackCommander::FUN_004737e7", (void *)OnTheirWay);
    ReplaceBoth(t, 0x47384b, "EECPAttackCommander::FUN_0047384b", (void *)WhoCanGo);
    ReplaceBoth(t, 0x450f36, "EECPAttackCommander::FUN_00450f36", (void *)NewGroup);
    while (t.Case(40000)) {
        U2DPoint<S32> where(t.Random(-1, kSize), t.Random(-1, kSize));

        MakeSides(t);
        sComputer->mDifficulty = t.Random(0, 3);
        EEWorld::DAT_00918300.mOwnPlayer = t.Random(2, 3);
        DAT_00917bc8.mWaterTileCount = t.OneIn(2) ? 300 : t.Random(299, 400);
        for (i = 0; i < kSize * kSize; i++)
            sTiles[i]->mTerrainType = t.Random(0, 12);
        for (i = 1; i < kContinents; i++)
            for (j = t.Random(0, 3); j > 0; j--)
                sContinents[i]->mShore.push_back(U2DPoint<S32>(t.Random(-4, 14), t.Random(-4, 14)));
        for (i = 0; i < kGroups; i++) {
            sParts[i]->mState = sStates[t.Random(0, 3)];
            sParts[i]->mUnknown1bc = 1;
            if (t.OneIn(2))
                sParts[i]->mUnknown178.SetXY(t.Random(0, 3) * 5, t.Random(0, 3) * 5);
        }
        bool canBeNew = !t.OneIn(3);
        bool isAnswering = !t.OneIn(3);
        S32 screen = t.Random(0, 7);

        (sCombat->*answer)(sSides[2], where, canBeNew, isAnswering, (screen & 1) != 0, (screen & 2) != 0,
                           (screen & 4) != 0);
        for (i = 0; i < kGroups; i++)
            t.Put(sParts[i]->mUnknown1bc);
        for (i = 1; i < kContinents; i++)
            sContinents[i]->mShore.clear();
        ForgetSides();
    }
}

// whom it attacks
static bool __fastcall IsTime(EEComputerPlayer *, void *, U32) { return Next(8) != 0; }
static void __fastcall SetNextTime(EEComputerPlayer *, void *, U32 time) { Tell(19, time, 0); }
static bool __fastcall IsHuman(EEPlayer *player) { return player->mUnknown465; }
static U32 __fastcall TeamOf(EEPlayer *player) { return player->mPlayerNumber / 2; }
static Made<TechData_005bd8cf> sWonderData[2];
static Made<EETechTreeNode> sWonderNodes[2];
static EETechTreeNode *__fastcall Technology(EETechTree *, void *, S32 id)
{
    return id == 0 ? NULL : (EETechTreeNode *)sWonderNodes[id - 1];
}
static void __fastcall UnitsIn(void *, void *, const U2DRectangle<S32> &tiles, std::vector<EEComplexUnit *> &units,
                               const UnitIDLess &)
{
    Tell(20, tiles.GetLeft() * 1000 + tiles.GetTop(), tiles.GetRight() * 1000 + tiles.GetBottom());
    for (S32 i = Next(kThings + 1); i > 0; i--)
        units.push_back(sThings[Next(kThings)]);
}

DIFFTEST(ComputerAttacks, "EECPCombatManager::FUN_0046f4ff")
{
    void (EECPCombatManager::*attack)(U32);
    static Made<EECPBuildManager> sBuild;
    static Made<EECPResourceManager> sResources;
    static Made<EETechTree> sTree;
    static const S32 sChances[] = { 0, 1, 60, 100 };
    S32 i;
    S32 j;

    t.Function(attack);
    ReplaceGame(t);
    ReplaceBoth(t, 0x43121e, "EEComputerPlayer::FUN_0043121e", (void *)IsTime);
    ReplaceBoth(t, 0x43dd2f, "EEComputerPlayer::FUN_0043dd2f", (void *)SetNextTime);
    ReplaceBoth(t, 0x55701a, "EEPlayer::FUN_0055701a", (void *)TeamOf);
    ReplaceBoth(t, 0x4019a1, "EETechTree::FUN_004019a1", (void *)Technology);
    ReplaceBoth(t, 0x450f36, "EECPAttackCommander::FUN_00450f36", (void *)NewGroup);
    ReplaceBoth(t, 0x469440,
                "?FUN_00469440@?$RTSRegionTable@PAVEEComplexUnit@@@@QBEXABV?$U2DRectangle@J@@AAV?$vector@"
                "PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@ABUUnitIDLess@@@Z", (void *)UnitsIn);
    sPlayerFunctions.Set(0x74 / 4, (void *)IsHuman);
    sBuild.Clear();
    sResources.Clear();
    sTree.Clear();
    for (i = 0; i < 2; i++) {
        sWonderData[i].Clear();
        sWonderNodes[i].Clear();
        sWonderNodes[i]->mData = sWonderData[i];
        sWonderData[i]->mKind = i == 0 ? kTechWonder : kTechWonder + 1;
    }
    while (t.Case(60000)) {
        MakeSides(t);
        sCivilization->mBuild = sBuild;
        sCivilization->mResources = sResources;
        sComputer->mTechTree = sTree;
        sBuild->mStart.SetXY(t.OneIn(30) ? kOffTheMap : t.Random(0, 8), t.OneIn(30) ? kOffTheMap : t.Random(0, 8));
        sCombat->mUnknown60 = t.OneIn(3);
        sComputer->mComputerVsComputerAggression = t.RandomFloat(0.0f, 100.0f);
        sComputer->mAttackEnemyChance = t.OneIn(2) ? 0 : sChances[t.Random(0, 3)];
        sComputer->mAttackClaimResourceChance = t.OneIn(2) ? 0 : sChances[t.Random(0, 3)];
        for (i = 0; i < 7; i++) {
            sResources->mNeeded[i] = t.OneIn(2) ? 0 : t.Random(0, 40);
            sFiles[1]->mGatherers[i] = t.OneIn(2);
        }
        for (i = 0; i < kSides; i++) {
            EEPlayer *player = sFiles[i]->mPlayer;
            S32 x = t.Random(0, 20);
            S32 y = t.Random(0, 20);

            sComputer->mIsEnemy[i] = !t.OneIn(4);
            sComputer->mUnknowna70[i] = t.OneIn(3) ? 0 : t.Random(0, 9);
            player->mUnknown465 = t.OneIn(2);
            player->mUnknown467 = i > 1 && t.OneIn(5);
            sFiles[i]->mBounds = Rectangle(x, y, x + t.Random(0, 9), y + t.Random(0, 9));
            sFiles[i]->mUnknown80 = t.OneIn(2) ? 0 : t.Random(0, 100);
            if (i != 1)
                for (j = 0; j < 7; j++)
                    sFiles[i]->mGatherers[j] = t.Random(0, 5);
            player->mFirstUnit = NULL;
        }
        // each player's units: one of a team that's winning always has a wonder, as the original relies on it
        for (i = 0; i < kThings; i++) {
            S32 owner = i < 4 ? i + 1 : t.Random(1, 4);
            EEPlayer *player = sFiles[owner]->mPlayer;

            sThings[i]->mPlayer = player;
            sThings[i]->mNext = player->mFirstUnit;
            player->mFirstUnit = sThings[i];
            sClasses[i]->mTech = i < 4 ? 1 : t.Random(0, 2);
            if (i >= 4 && t.OneIn(4))
                sThings[i]->mComplexUnit = NULL;
        }
        (sCombat->*attack)(1234);
        t.Put(sCombat->mUnknown60);
        t.Put(sPhysics->mRandom.GetSeed());
        ForgetSides();
    }
}
