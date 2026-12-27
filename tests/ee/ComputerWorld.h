// A computer player, its commander, five players and the parts of a group, for
// the tests of the groups that its soldiers are in. The rest of the game is
// replaced on both sides, and says what it was asked.
#ifndef TESTS_EE_COMPUTERWORLD_H
#define TESTS_EE_COMPUTERWORLD_H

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
#include "../../src/ee/UnitFamilies.h"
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
static U16 __fastcall PartContinent(EECPAttackSubGroup *part) { return (U16)(U32)part->mSearch; }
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
        sParts[i]->mSearch = (EEAutoPathRequest *)t.Random(1, kContinents - 1);  // its continent (PartContinent)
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
    ReplaceBoth(t, 0x44471f, "EECPIntelligence::FUN_0044471f", (void *)FileOf);
    ReplaceBoth(t, 0x47d90b, "EECPIntelligence::FUN_0047d90b", (void *)CountedFileOf);
    ReplaceBoth(t, 0x47cbcc, "EECPIntelligencePlayerFile::FUN_0047cbcc", (void *)Count);
    ReplaceBoth(t, 0x47d11c, "EECPIntelligencePlayerFile::FUN_0047d11c", (void *)TownBuildings);
    ReplaceBoth(t, 0x47d258, "EECPIntelligencePlayerFile::FUN_0047d258", (void *)Places);
    Replace(t, "EECPPlayerInteractionManager::FUN_00484eb3", (void *)Say);
    ReplaceBoth(t, 0x47d99a, "EECPIntelligence::FUN_0047d99a", (void *)AnyEnemy);
}

#endif
