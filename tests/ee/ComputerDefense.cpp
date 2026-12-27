// The computer player's defence: its citizens attack, which group a town gets,
// and how threatened one is. The towns' hulls and the armies are real, the rest
// of the game is replaced on both sides and says what it was asked.
#include "ComputerWorld.h"

#include "../../src/ee/EECPIArmy.h"
#include "../../src/ee/EEUGLocation.h"

const S32 kArmies = 4;                  // of a player at most

static Made<EETown> sTown;
static Made<EECPIArmy> sArmies[kSides][kArmies];
static Made<EECPUnitManager> sUnitManager;

// a square, or for an army now and then a single tile
static void MakeHull(U2DConvexHull<S32> &hull, S32 x, S32 y, S32 size)
{
    std::vector<U2DPoint<S32> > corners;

    corners.push_back(U2DPoint<S32>(x, y));
    if (size > 0) {
        corners.push_back(U2DPoint<S32>(x + size, y));
        corners.push_back(U2DPoint<S32>(x + size, y + size));
        corners.push_back(U2DPoint<S32>(x, y + size));
    }
    hull.SetPoints(corners, true);
}

// ---- the citizens ----

static EEComplexUnit *__fastcall WhatToAttack(EECPCombatManager *combat, void *, EEPlayer *player)
{
    Tell(30, player->mPlayerNumber, combat == sCombat);
    return Next(8) == 0 ? NULL : (EEComplexUnit *)sThings[0];
}
static void __fastcall AttackIt(EECPCombatManager *combat, void *, EEComplexUnit *unit)
{
    Tell(31, Number(unit), combat == sCombat);
}
static void __fastcall GiveCitizens(EECPUnitManager *manager, void *, EECPUMGatherUnitsScreenBase &gather)
{
    EECPUGatherCitizenUnits &citizens = (EECPUGatherCitizenUnits &)gather;

    Tell(32, manager == sUnitManager, gather.mHasUnits * 4 + gather.mHasQueued * 2 + gather.mIsEach);
    sTest->Put(citizens.mPlayer == sComputer);
    if (Next(6) != 0)
        for (S32 i = 1; i < kThings; i++)
            if (Next(4) != 0)
                citizens.mUnits.push_back(sThings[i]);
}
static void __fastcall GetsOrder(EEComplexUnit *unit, void *, EEUnitGoal *goal, bool isFirst, U32 queue)
{
    EEUGLocation *order = (EEUGLocation *)goal;

    Tell(33, Number(unit), isFirst);
    sTest->Put(queue);
    sTest->Put(&order->mLocation, sizeof(order->mLocation));
    sTest->Put(order->mYaw);
    Tell(order->mIsForcedMove, order->mShouldFace, order->mIsAutoWaypoint);
    Tell(order->mGroupPathState, order->mUnknown1c, 0);
    delete goal;
}
static void __fastcall GetsState(EEComplexUnit *unit, void *, S32 state) { Tell(34, Number(unit), state); }
static void __fastcall EntersState(EEUnitClass *unitClass, void *, EEComplexUnit *unit)
{
    Tell(35, unitClass == unit->mClass, Number(unit));
}

DIFFTEST(ComputerCitizensAttack, "EECPDefenseCommander::FUN_0047562c")
{
    void (EECPDefenseCommander::*attack)(EEPlayer *);

    t.Function(attack);
    ReplaceGame(t);
    Replace(t, "EECPCombatManager::FUN_00470ff5", (void *)WhatToAttack);
    Replace(t, "EECPCombatManager::FUN_00472427", (void *)AttackIt);
    Replace(t, "EECPUnitManager::FUN_0048f18f", (void *)GiveCitizens);
    Replace(t, "EEComplexUnit::FUN_005f05bd", (void *)GetsOrder);
    Replace(t, "EEComplexUnit::FUN_005efcf0", (void *)GetsState);
    sClassFunctions.Set(0x74 / 4, (void *)EntersState);
    while (t.Case(20000)) {
        MakeSides(t);
        sDefense->mPlayer = sComputer;
        sCivilization->mUnits = sUnitManager;
        for (S32 i = 0; i < kThings; i++) {
            sUpgrades[i]->mAttack = t.Random(-1, 2) * 0.5f;
            sThings[i]->mUnknown33b = t.OneIn(5);
            if (t.OneIn(6))
                sThings[i]->mTileX = -10000;
        }
        S32 side = t.Random(0, kSides - 1);
        EEPlayer *enemy = side == 1 ? (EEPlayer *)sComputer : (EEPlayer *)sSides[side];

        sComputer->mIsEnemy[side] = !t.OneIn(4);
        sComputer->mUnknown467 = t.OneIn(6);
        enemy->mUnknown467 = t.OneIn(6);
        (((EECPDefenseCommander *)sDefense)->*attack)(enemy);
        ForgetSides();
    }
}

// ---- a group for a town ----

static bool sHasTown;
static EETown *__fastcall TownOf(EEPlayer *player, void *, U32 number)
{
    Tell(40, player->mPlayerNumber, number);
    return sHasTown ? (EETown *)sTown : NULL;
}
static void __fastcall ThreatsTo(EECPDefenseCommander *, void *, EEPlayer *player, S32 number,
                                 std::map<U2DPoint<S32>, EECPThreat> &threats, std::vector<EECPThreat> &)
{
    Tell(41, player->mPlayerNumber, number);
    for (S32 i = Next(4); i > 0; i--) {
        EECPThreat threat;

        threat.mTile.SetXY(Next(5), Next(5));
        threat.mAttack = Next(60);
        threat.mDefense = Next(40);
        threats.insert(std::make_pair(threat.mTile, threat));
    }
}
static void __fastcall TileOfArea(EECPILocation *place)
{
    Tell(42, place->mArea, place->mKind);
    sTest->Put(place->mPlayer);
    place->mTile.SetXY(Next(kSize + 2) - 1, Next(kSize + 2) - 1);
}
static void __fastcall TellsTask(EECPAttackSubGroup *part, void *, const EECPAGTask &task)
{
    Tell(43, PartNumber(part), part->mRole);
    PutTask(task);
}

DIFFTEST(ComputerGroupForTown, "EECPDefenseCommander::FUN_00474835")
{
    bool (EECPDefenseCommander::*choose)(std::vector<EECPAttackSubGroup *> &, EECPMilitaryAidPackage *);
    static Made<EECPMilitaryAidPackage> sPackage;
    S32 i;

    t.Function(choose);
    ReplaceGame(t);
    ReplaceBoth(t, 0x55706e, "EEPlayer::FUN_0055706e", (void *)TownOf);
    Replace(t, "EECPDefenseCommander::FUN_00475270", (void *)ThreatsTo);
    Replace(t, "EECPILocation::FUN_0047c879", (void *)TileOfArea);
    sPartFunctions.Set(0x14 / 4, (void *)TellsTask);
    sPackage.Clear();
    sTown.Clear();
    new (&sTown->mHull) U2DConvexHull<S32>;
    while (t.Case(30000)) {
        std::vector<EECPAttackSubGroup *> groups;
        EECPMilitaryAidPackage *package = sPackage;

        MakeSides(t);
        sHasTown = !t.OneIn(8);
        sTown->mID = 300;
        sTown->mPlayer = sSides[3];
        MakeHull(sTown->mHull, t.Random(0, 20), t.Random(0, 20), t.Random(1, 9));
        for (i = 0; i < kGroups; i++) {
            sParts[i]->mKind = t.OneIn(4) ? kSubGroupSea : kSubGroupLand;
            sParts[i]->mStats.mWorth = t.Random(0, 40);
            sParts[i]->mNumber = 70 + i;
            if (!t.OneIn(3))
                groups.push_back(sParts[i]);
        }
        package->mGroups.clear();
        package->mGroups.push_back(9);
        package->mPlayer = t.OneIn(8) ? NULL : (EEPlayer *)sSides[2];
        package->mTown = 12;
        t.Put((((EECPDefenseCommander *)sDefense)->*choose)(groups, package));
        t.Put((U32)groups.size());
        for (i = 0; i < (S32)package->mGroups.size(); i++)
            t.Put(package->mGroups[i]);
        for (i = 0; i < kGroups; i++)
            t.Put(sParts[i]->mRole);
        ForgetSides();
    }
    ((EECPMilitaryAidPackage *)sPackage)->mGroups.clear();
}

// ---- how threatened a town is ----

static bool __fastcall IsPerson(EEPlayer *player) { return player->mUnknown467; }
static EECPIntelligencePlayerFile *__fastcall FileOrNone(EECPIntelligence *intelligence, void *, EEPlayer *player)
{
    Tell(50, player->mPlayerNumber, intelligence == sIntelligence);
    return player->mPlayerNumber == sState % 9 ? NULL : (EECPIntelligencePlayerFile *)sFiles[player->mPlayerNumber];
}

DIFFTEST(ComputerTownThreats, "EECPDefenseCommander::FUN_004759ce")
{
    typedef std::map<U2DPoint<S32>, EECPThreat> Threats;
    float (EECPDefenseCommander::*weigh)(EETown *, U32 &, Threats &, bool);
    S32 i;
    S32 j;

    t.Function(weigh);
    ReplaceGame(t);
    ReplaceBoth(t, 0x44471f, "EECPIntelligence::FUN_0044471f", (void *)FileOrNone);
    sPlayerFunctions.Set(0x74 / 4, (void *)IsPerson);
    sTown.Clear();
    new (&sTown->mHull) U2DConvexHull<S32>;
    for (i = 0; i < kSides; i++)
        for (j = 0; j < kArmies; j++) {
            sArmies[i][j].Clear();
            new (&sArmies[i][j]->mHull) U2DConvexHull<S32>;
        }
    while (t.Case(30000)) {
        Threats threats;
        U32 enemy = 77;

        MakeSides(t);
        sDefense->mPlayer = sComputer;
        sComputer->mDifficulty = t.Random(0, 4);

        S32 side = t.Random(1, kSides - 1);
        EEPlayer *owner = (EEPlayer *)EEWorld::DAT_00918300.mPlayers[side];

        owner->mUnknown467 = t.OneIn(2);
        for (i = 0; i < kSides; i++)
            owner->mIsEnemy[i] = !t.OneIn(4);
        sTown->mPlayer = owner;
        MakeHull(sTown->mHull, 60, 60, t.Random(1, 12));
        S32 reach = t.OneIn(2) ? 60 : 16;

        for (i = 0; i < kSides; i++) {
            EECPIntelligencePlayerFile *file = sFiles[i];

            file->mAirPower = t.OneIn(3) ? 0 : t.Random(0, 90);
            file->mLandPower = t.OneIn(3) ? 0 : t.Random(0, 90);
            file->mNavalPower = t.OneIn(3) ? 0 : t.Random(0, 90);
            for (j = t.Random(0, kArmies); j > 0; j--) {
                EECPIArmy *army = sArmies[i][j - 1];

                army->mPower = t.OneIn(5) ? 0 : t.Random(1, 60);
                MakeHull(army->mHull, 64 + t.Random(-reach, reach), 64 + t.Random(-reach, reach), t.Random(0, 3));
                file->mArmies.push_back(army);
            }
        }
        if (t.OneIn(4)) {               // there's one already
            EECPThreat old;

            old.mTile.SetXY(60, 60);
            old.mAttack = 5;
            old.mDefense = 6;
            threats.insert(std::make_pair(old.mTile, old));
        }
        t.Put((((EECPDefenseCommander *)sDefense)->*weigh)(sTown, enemy, threats, !t.OneIn(3)));
        t.Put(enemy);
        t.Put((U32)threats.size());
        for (Threats::iterator at = threats.begin(); at != threats.end(); ++at) {
            t.Put(&(*at).first, sizeof((*at).first));
            t.Put(&(*at).second, sizeof((*at).second));
        }
        for (i = 0; i < kSides; i++)
            sFiles[i]->mArmies.clear();
        ForgetSides();
    }
}
