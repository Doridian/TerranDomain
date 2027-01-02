// What a computer player's defence does in The Art of Conquest only: it keeps a fleet in space and the fighters of its
// carriers, sets up batteries against missiles, hides its capitols, and launches the missile of its base.
#include "EECPSpaceDefense.h"

#include "Powers.h"
#include "../common/Edition.h"
#include "../ee/DbCPBehavior.h"
#include "../ee/EEAIContinentManager.h"
#include "../ee/EECPAGTask.h"
#include "../ee/EECPAttackCommander.h"
#include "../ee/EECPCivilizationManager.h"
#include "../ee/EECPCombatManager.h"
#include "../ee/EECPCombatStrategy.h"
#include "../ee/EECPDefenseCommander.h"
#include "../ee/EECPIntelligence.h"
#include "../ee/EECPUnitManager.h"
#include "../ee/EECPUnitRequirement.h"
#include "../ee/EECalamityClass.h"
#include "../ee/EECalamityManager.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEComputerPlayer.h"
#include "../ee/EEMap.h"
#include "../ee/EEPhysics.h"
#include "../ee/EETechTree.h"
#include "../ee/EETown.h"
#include "../ee/EEUGAttackUnit.h"
#include "../ee/EEUGCastCalamity.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEUnitClassUpgrade.h"
#include "../ee/EEWorld.h"
#include "../ee/RTSTile.h"
#include "../ee/UnitAIWords.h"
#include "../ee/UnitClassRows.h"
#include "../ee/UnitFunctions.h"

namespace {

const U32 kMinute = 60000;
const U32 kPlanesRow = 124;                     // of dbcpbehavior: how many planes for carriers, and in a deathmatch
const U32 kPlanesDeathmatchRow = 125;
const U32 kMostCarriers = 4;
const S32 kMostBatteries = 10;
const S32 kCloakingCalamity = 31;               // of dbcalamity
const S32 kCloakingTechnology = 1085;           // of dbtechtree
const S32 kWorthAMissile = 1500;                // hit points
const S32 kNumbered[] = {85, 80, 680};          // the carriers' planes by epoch, from the eleventh on
const S32 kOtherPlanes[] = {780, 781};

// one of a class can be trained now
bool CanMake(EEComputerPlayer *player, S32 unitClass)
{
    EETechTreeNode *node = player->GetTechTree()->FUN_004019a1(EEUnitClass::DAT_009418a0[unitClass]->GetTech());

    return node != NULL && !node->FUN_005be74a() && node->mEpoch <= player->GetTechTree()->GetCurrentEpoch()
        && node->FUN_005be746();
}

S32 CountOf(EEComputerPlayer *player, S32 unitClass)
{
    EECPUGatherSpecialUnitsCount counter(player, unitClass, 0, true, true);

    player->mCivilization->mUnits->FUN_0048f18f(counter);
    return counter.GetTotal();
}

std::vector<EEUnit *> UnitsOf(EEPlayer *player, S32 unitClass)
{
    std::vector<EEUnit *> units;

    FUN_006363cd(unitClass, player->mPlayerNumber, units);
    return units;
}

S32 ByDifficulty(EEComputerPlayer *player, S32 easy, S32 medium, S32 hard)
{
    return player->mDifficulty == kDifficultyEasy ? easy : player->mDifficulty == kDifficultyMedium ? medium : hard;
}

// how many ships it wants, at sea and in space
S32 GetShipCount(EEComputerPlayer *player)
{
    return player->FUN_00431141()
        ? ByDifficulty(player, player->mShipsDeathmatchEasy, player->mShipsDeathmatchMedium, player->mShipsDeathmatchHard)
        : ByDifficulty(player, player->mShipsEasy, player->mShipsMedium, player->mShipsHard);
}

// a unit begins with a goal of its own
void Begin(EEComplexUnit *unit, EEUnitGoal *goal, S32 state)
{
    unit->FUN_005f05bd(goal, false, 0);
    unit->EnterState(state);
    unit->mClass->FUN_0061ad41(unit);
}

}

bool EECPUGatherByClassCount::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    if (unitClass == NULL || queued == NULL || !IsOne(unitClass))
        return false;
    mQueued += queued->mCount;
    return true;
}

bool EECPUGatherByClassCount::FUN_0042dd24(EEUnit *unit)
{
    if (unit == NULL || !IsOne(unit->mClass))
        return false;
    mCount++;
    return true;
}

bool EECPUGatherByClassCount::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    if (unitClass == NULL || units == NULL || !IsOne(unitClass))
        return false;
    mCount += units->size();
    return true;
}

bool EECPUGatherSpaceUnitsCount::IsOne(const EEUnitClass *unitClass) const
{
    return (unitClass->mTerrain & kUnitInSpace) && !unitClass->FUN_00404b37() && !unitClass->GetIsCitizen()
        && unitClass->mClassType != kClassSpaceCarrier;
}

bool EECPUGatherCarrierFightersCount::IsOne(const EEUnitClass *unitClass) const
{
    for (S32 plane : kNumbered)
        if (unitClass->mIndex == plane)
            return true;
    for (S32 plane : kOtherPlanes)
        if (unitClass->mIndex == plane)
            return true;
    return false;
}

bool EEAIFOUnitsToKillForSpaceMaintenance::FUN_0042cf5e(EEComplexUnit *unit)
{
    return unit->mHitPoints > 0 && unit->mUnknown347 && !(unit->mClass->mTerrain & kUnitInSpace)
        && unit->mClass->FUN_00605692() > 0 && unit->mUnknown2d8 != 0 && mCitizens > 0;
}

EEAIFOAMBToKill::EEAIFOAMBToKill(S32 count)
{
    mPopulation = count;
    mCitizens = 0;
    mTransports = 0;
}

bool EEAIFOAMBToKill::FUN_0042cf5e(EEComplexUnit *unit)
{
    return unit->mHitPoints > 0 && unit->mClass->mIndex == kAntiMissileBattery && unit->mUnknown1d8 == NULL;
}

// The most where there are others and nothing to guard
S32 EEAIFOAMBToKill::FUN_0042cfb5(EEComplexUnit *unit)
{
    std::vector<EEComplexUnit *> near;
    S32 score = 0;

    FUN_00635f39(unit->GetLocation(), 4.0f, near);
    for (EEComplexUnit *other : near) {
        const S32 row = other->mClass->mIndex;

        if (other == unit)
            continue;
        if (row == kAntiMissileBattery)
            score++;
        else if (row == kCapitol || row == kTownCenter || row == kSettlement)
            score--;
    }
    return score;
}

void EECPDefenseCommander::KeepCarrierPlanes()                                  // in aoc:0047b502
{
    const S32 epoch = mPlayer->GetTechTree()->GetCurrentEpoch();

    if (epoch < 10)
        return;

    EECPUGatherCarrierFightersCount counter;
    const DbCPBehaviorRow &row = DAT_008cfa80[mPlayer->FUN_00431141() ? kPlanesDeathmatchRow : kPlanesRow];

    mPlayer->mCivilization->mUnits->FUN_0048f18f(counter);

    const S32 more = ByDifficulty(mPlayer, row.a, row.b, (S32)row.c) - counter.GetTotal();

    if (more > 0)
        mPlayer->mCivilization->mUnits->FUN_0048fb70(kNumbered[epoch == 10 ? 0 : epoch == 11 ? 1 : 2], more, 0, 0);
}

void EECPDefenseCommander::KeepSpaceShips(U32 time)                             // aoc:0047b923
{
    if (mConquest48 >= time)
        return;
    mConquest48 = time + mPlayer->mShipMinutes * kMinute;
    if (!EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetIsSpaceMap())
        return;

    EECPUGatherSpaceUnitsCount counter;

    mPlayer->mCivilization->mUnits->FUN_0048f18f(counter);

    const S32 more = GetShipCount(mPlayer) - counter.GetTotal();

    if (more > 0) {
        const S32 room = mPlayer->mCombatManager->FUN_0047049e();
        EECPCombatStrategy strategy;
        EECPAGTask task;
        EECPUnitRequirement requirement;
        std::vector<U32> units;

        if (room < more) {
            EEAIFOUnitsToKillForSpaceMaintenance scoring(mPlayer);

            scoring.mPopulation = more - room;
            mPlayer->FUN_00430d40(&scoring, false);
        }
        task.mPlayer = mPlayer->GetCombatManager()->mIntelligence->FUN_0047d99a(mPlayer);
        strategy.FUN_00473ca7();
        strategy.mUsesFavorites = true;
        strategy.mKind = kStrategyDeathmatchDefense;
        strategy.mSpaceShare = 100.0f;
        strategy.mSize = more;
        strategy.mLeft = more;
        requirement.Clear();
        requirement.mKind = kUnitsCounter;
        strategy.mRequirements.push_back(requirement);
        mAttackCommander->FUN_0045106c(task, strategy, units);
    }

    // as many carriers as docks
    const U32 carriers = CountOf(mPlayer, kSpaceCarrier);

    if (carriers < UnitsOf(mPlayer, kSpaceDock).size() && carriers < kMostCarriers)
        mPlayer->mCivilization->mUnits->FUN_0048fb70(kSpaceCarrier, 1, 0, 0);
}

void EECPDefenseCommander::KeepBatteries(U32 time)                              // aoc:0047bc5b
{
    EECPUnitManager *manager = mPlayer->mCivilization->mUnits;

    if (mConquest4c >= time)
        return;
    mConquest4c = time + mPlayer->mShipMinutes * (kMinute / 2);
    if (CanMake(mPlayer, kAntiMissileBattery)) {
        const S32 towns = UnitsOf(mPlayer, kTownCenter).size() + UnitsOf(mPlayer, kSettlement).size()
            + UnitsOf(mPlayer, kCapitol).size();
        const S32 batteries = CountOf(mPlayer, kAntiMissileBattery);

        if (batteries > kMostBatteries) {
            EEAIFOAMBToKill scoring(batteries - kMostBatteries);

            mPlayer->FUN_00430d40(&scoring, false);
        } else if (batteries == 0 || (batteries < towns && batteries + 1 < kMostBatteries)) {
            manager->FUN_0048fb70(kAntiMissileBattery, 1, 0, 0);
        }
    }
    if (HasPower(mPlayer, kPowerCloaking))
        CloakCapitols();
    if (HasPower(mPlayer, kPowerMissileBase) && CanMake(mPlayer, kBaseMissile) && CountOf(mPlayer, kBaseMissile) == 0)
        manager->FUN_0048fb70(kBaseMissile, 1, 0, 0);
}

// Those of threatened towns
void EECPDefenseCommander::CloakCapitols()
{
    EECalamityClass *cloaking = NULL;

    EECalamityManager::Instance()->FindCalamityClass(kCloakingCalamity, cloaking);
    if (cloaking == NULL)
        return;
    for (EEUnit *one : UnitsOf(mPlayer, kCapitol)) {
        EEComplexUnit *capitol = one->mComplexUnit;
        U2DPoint<S32> nearest;
        U32 enemy = 0;

        if (capitol == NULL || capitol->mHitPoints <= 0 || capitol->mPower < cloaking->FUN_004a8a22())
            continue;

        EETown *town = mPlayer->FUN_0055691a(capitol->GetTilePoint(), nearest);

        if (town == NULL || FUN_0047a686(town, enemy) <= 0.5f)
            continue;

        GE3DPoint location(0.0f, 0.0f, 0.0f);

        if (cloaking->FUN_004a8952(capitol, location, capitol->mTileX, capitol->mTileY, true, NULL) == 0)
            Begin(capitol, new EEUGCastCalamity(capitol, NULL, capitol->mTileX, capitol->mTileY, kCloakingTechnology, true),
                  kStateCalamityPreCast);
    }
}

// At a wonder, or else, by chance, at anything of an enemy's that's strong and that it sees
void EECPCombatManager::LaunchMissile(EEPlayer *enemy, EEComplexUnit *wonder)   // in aoc:0047219a
{
    static const float kChances[] = {0.2f, 0.4f, 0.6f};

    if (wonder == NULL && (enemy == NULL || gPhysicsThread->mRandom.Generate() > kChances[mPlayer->mDifficulty]))
        return;

    std::vector<EEUnit *> missiles = UnitsOf(mPlayer, kBaseMissile);
    EEComplexUnit *base = missiles.empty() || missiles[0]->mComplexUnit == NULL ? NULL : missiles[0]->mComplexUnit->mUnknown1d8;
    EEUnit *target = wonder;

    if (base == NULL)
        return;
    if (target == NULL) {
        std::vector<EEUnit *> targets;

        for (EEUnit *unit = (EEUnit *)enemy->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            if (unit->mComplexUnit != NULL && unit->mHitPoints > 0 && unit->mUpgrade->GetHitPoints() >= kWorthAMissile
                && unit->mTile != NULL && unit->mTile->FUN_0044e46e(mPlayer))
                targets.push_back(unit);
        if (targets.empty())
            return;
        target = targets[gPhysicsThread->FUN_005531c2(0, targets.size() - 1)];
    }
    Begin(base, new EEUGAttackUnit(base, target, true), kStateInitialAttackState);
}
